"""Offline teacher-retention qualification for the experimental unified SSA bank."""
from __future__ import annotations

import argparse
import json
from collections import defaultdict
from pathlib import Path

import torch

try:
    from .common_packet import SCHEMA
    from .model import SSALocator, SSASelector, packet_tensors
    from .experimental_runtime import UnifiedSSABank
    from .packet_compose import combine_function_packets
except ImportError:
    from common_packet import SCHEMA
    from model import SSALocator, SSASelector, packet_tensors
    from experimental_runtime import UnifiedSSABank
    from packet_compose import combine_function_packets


def qualify(data: Path, checkpoint: Path, table_path: Path, output: Path) -> dict:
    saved=torch.load(checkpoint,map_location="cpu",weights_only=False)
    if saved.get("schema")!=SCHEMA or saved.get("bank_order_index")!=3:
        raise ValueError("qualification requires the final R13+E14+E6+K5 unified checkpoint")
    device=torch.device("cuda" if torch.cuda.is_available() else "cpu")
    locator=SSALocator(int(saved["hidden"])).to(device); selector=SSASelector(len(saved["transform_ids"]),int(saved["hidden"])).to(device)
    locator.load_state_dict(saved["locator"]); selector.load_state_dict(saved["selector"])
    locator.eval(); selector.eval()
    unified=UnifiedSSABank(checkpoint,table_path,str(device))
    id_map={name:i+1 for i,name in enumerate(saved["transform_ids"])}
    metrics=defaultdict(lambda:{"tp":0,"fp":0,"fn":0,"selector_correct":0,"selector_total":0,
                                "proposal_exact_records":0,"proposal_records":0,"records":0})
    k5_groups=defaultdict(lambda:{"records":0,"proposal_exact_records":0,"selector_correct":0,"selector_total":0})
    examples={}
    mixed_exact=0; mixed_records=0; mixed_label_total=0; mixed_label_correct=0
    four_way_records=0; four_way_exact=0; four_way_labels=0; four_way_labels_correct=0
    with data.open(encoding="utf-8") as stream, torch.no_grad():
        for line_no,line in enumerate(stream,1):
            if not line.strip(): continue
            record=json.loads(line); packet,labels=record["packet"],record["labels"]
            if packet.get("schema")!=SCHEMA: raise ValueError(f"line {line_no}: schema mismatch")
            bank=packet["provenance"]["teacher_bank"]; row=metrics[bank]; row["records"]+=1
            if bank in ("R13","E14","E6","K5") and labels["locator_positive_sites"] and bank not in examples:
                examples[bank]=(packet,labels)
            x=packet_tensors(packet,device)
            predicted=set(torch.nonzero(torch.sigmoid(locator(x).squeeze(-1))>=0.5).flatten().tolist())
            actual=set(labels["locator_positive_sites"])
            row["tp"]+=len(predicted&actual); row["fp"]+=len(predicted-actual); row["fn"]+=len(actual-predicted)
            expected={item["site_id"]:item["transform_id"] for item in labels["selector"] if item["transform_id"]!="__ABSTAIN__"}
            proposed={p["site_id"]:p["transformation_id"] for p in unified.propose(packet)}
            row["proposal_records"]+=1; row["proposal_exact_records"]+=int(proposed==expected)
            k5_group=None
            if bank=="K5":
                group_name="four_family_composed" if packet["provenance"]["program_id"].startswith("K5-four-bank-composed-") else "standalone"
                k5_group=k5_groups[group_name]; k5_group["records"]+=1
                k5_group["proposal_exact_records"]+=int(proposed==expected)
            if packet["provenance"]["source_family"]=="R13_E14_composed_templates":
                mixed_records+=1; mixed_exact+=int(proposed==expected)
                for site,tid in expected.items():
                    mixed_label_total+=1; mixed_label_correct+=int(proposed.get(site)==tid)
            if packet["provenance"]["program_id"].startswith("K5-four-bank-composed-"):
                four_way_records+=1; four_way_exact+=int(proposed==expected)
                for site,tid in expected.items():
                    four_way_labels+=1; four_way_labels_correct+=int(proposed.get(site)==tid)
            scores=selector(x)
            for item in labels["selector"]:
                expected=0 if item["transform_id"]=="__ABSTAIN__" else id_map.get(item["transform_id"])
                if expected is None: raise ValueError(f"line {line_no}: transformation absent from checkpoint")
                row["selector_total"]+=1
                correct=int(int(scores[item["site_id"]].argmax())==expected)
                row["selector_correct"]+=correct
                if k5_group is not None:
                    k5_group["selector_total"]+=1; k5_group["selector_correct"]+=correct
    result={}
    for bank,row in metrics.items():
        precision=row["tp"]/max(row["tp"]+row["fp"],1); recall=row["tp"]/max(row["tp"]+row["fn"],1)
        result[bank]={**row,"locator_precision":precision,"locator_recall":recall,
                      "locator_f1":2*precision*recall/max(precision+recall,1e-12),
                      "selector_top1":row["selector_correct"]/max(row["selector_total"],1),
                      "exact_proposal_record_rate":row["proposal_exact_records"]/max(row["proposal_records"],1)}
    mixed_packet,mixed_sites=combine_function_packets(examples["R13"][0],examples["E14"][0])
    mixed_observed={p["site_id"]:p["transformation_id"] for p in unified.propose(mixed_packet)}
    mixed_expected={mixed_sites[0]:next(t for t in saved["transform_ids"] if t.startswith("ssa:R10/memory_r13:ecc")),
                    mixed_sites[1]:next(t for t in saved["transform_ids"] if t.startswith("ssa:native_e14:ea47"))}
    four_packet=examples["R13"][0]
    four_offsets={"R13":0}
    for bank in ("E14","E6","K5"):
        four_offsets[bank]=four_packet["extents"]["C"]
        four_packet,_=combine_function_packets(four_packet,examples[bank][0])
    four_expected={}
    for bank,offset in four_offsets.items():
        labels=examples[bank][1]
        for item in labels["selector"]:
            if item["transform_id"]!="__ABSTAIN__":
                four_expected[item["site_id"]+offset]=item["transform_id"]
    four_observed={p["site_id"]:p["transformation_id"] for p in unified.propose(four_packet)}
    report={"status":"measured_training_corpus_only","checkpoint":str(checkpoint),"table":str(table_path),"device":str(device),
        "epoch":int(saved["epoch"]),"seed":int(saved["seed"]),"hidden":int(saved["hidden"]),
        "unified_locator_networks":1,"unified_selector_networks":1,
        "transformation_ids":saved["transform_ids"],"metrics_by_teacher_bank":result,
        "k5_metrics_by_record_group":{name:{**row,
            "selector_top1":row["selector_correct"]/max(row["selector_total"],1),
            "exact_proposal_record_rate":row["proposal_exact_records"]/max(row["records"],1)}
            for name,row in k5_groups.items()},
        "single_packet_mixed_family_check":{"expected":mixed_expected,"observed":mixed_observed,
            "exact_match":mixed_observed==mixed_expected,"neural_invocations":1},
        "single_packet_all_four_bank_check":{"expected":four_expected,"observed":four_observed,
            "exact_match":four_observed==four_expected,"bank_count":4,"neural_invocations":1},
        "composed_training_family_check":{"records":mixed_records,"exact_proposal_records":mixed_exact,
            "exact_proposal_rate":mixed_exact/max(mixed_records,1),"transformation_labels":mixed_label_total,
            "correct_transformation_labels":mixed_label_correct,
            "label_accuracy":mixed_label_correct/max(mixed_label_total,1),"neural_invocations_per_record":1},
        "four_bank_composed_training_check":{"records":four_way_records,"exact_proposal_records":four_way_exact,
            "exact_proposal_rate":four_way_exact/max(four_way_records,1),"transformation_labels":four_way_labels,
            "correct_transformation_labels":four_way_labels_correct,
            "label_accuracy":four_way_labels_correct/max(four_way_labels,1),"neural_invocations_per_record":1},
        "limitation":"All source families in this translated corpus map to the training split; these metrics show teacher-label fit, not held-out optimization parity."}
    output.parent.mkdir(parents=True,exist_ok=True); output.write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    return report


def main() -> int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--data",type=Path,required=True); p.add_argument("--checkpoint",type=Path,required=True)
    p.add_argument("--table",type=Path,default=Path("optimization_training/ssa_unified/transformation_table.json"))
    p.add_argument("--out",type=Path,default=Path("runs/ssa_unified_training/offline_qualification.json"))
    a=p.parse_args(); print(json.dumps(qualify(a.data,a.checkpoint,a.table,a.out),indent=2)); return 0


if __name__=="__main__": raise SystemExit(main())
