"""Build one stable-ID SSA migration table from the existing phase catalog."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


def stable_id(entry: dict) -> str:
    origin = entry.get("origin", {})
    namespace = origin.get("namespace", "unknown")
    key = entry.get("key") or entry.get("payload_sha256")
    if not key:
        key = hashlib.sha256(json.dumps(entry, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
    return f"ssa:{namespace}:{key}"


def make_table(source: Path) -> dict:
    catalog = json.loads(source.read_text(encoding="utf-8"))
    k5_path=Path("optimization_training/banks/legacy/ssa/R7_ssa/bank.json")
    k5_records=json.loads(k5_path.read_text(encoding="utf-8")) if k5_path.exists() else []
    k5_supported=set()
    supported_ops={"input","const","add","sub","mul","and","or","xor","shl","lshr","ashr","rotl","rotr"}
    for i,record in enumerate(k5_records):
        graphs=(record.get("before",{}),record.get("after",{}))
        ops={node.get("op") for graph in graphs for node in graph.get("nodes",[])}
        if record.get("verification",{}).get("status")=="proved" and ops<=supported_ops:
            k5_supported.add(i)
    rows = []
    for e in catalog["entries"]:
        payload = e.get("payload", {})
        recipe = payload.get("recipe", {}) if isinstance(payload, dict) else {}
        proof = recipe.get("proof_contract", {}) if isinstance(recipe, dict) else {}
        guards = recipe.get("guards", []) if isinstance(recipe, dict) else []
        state = e.get("state", "unknown")
        execution = payload.get("execution", "unknown") if isinstance(payload, dict) else "unknown"
        namespace = e.get("origin", {}).get("namespace", "unknown")
        local_id = e.get("origin", {}).get("local_id", e.get("id"))
        r13_teacher_ids = {136, 155, 528, 729}
        r13_qualified = namespace == "R10/memory_r13" and local_id in r13_teacher_ids
        # XR4's eight enabled recipes have matching, recorded SMT proof results
        # and use the same scalar integer operations as the frozen E2 packet.
        # They remain experimental proposals; the native transaction adapter
        # is still required before any rewrite is committed.
        r9_qualified = (namespace == "R9/xr4" and isinstance(payload, dict)
                        and payload.get("enabled") is True and payload.get("proof") == "unsat")
        r7_cfg_recipe = payload.get("recipe", {}) if isinstance(payload, dict) else {}
        r7_cfg_proof = payload.get("proof", "") if isinstance(payload, dict) else ""
        r7_cfg_qualified = (namespace == "R7/cfg" and isinstance(r7_cfg_recipe, dict)
            and r7_cfg_recipe.get("encoding") == "literal-branch-v1"
            and r7_cfg_recipe.get("source", {}).get("kind") == "conditional_branch"
            and r7_cfg_recipe.get("source", {}).get("condition") in (0, 1)
            and r7_cfg_recipe.get("target", {}).get("kind") == "unconditional_branch"
            and r7_cfg_recipe.get("target", {}).get("target_port") == (1 if r7_cfg_recipe["source"]["condition"] == 0 else 0)
            and hashlib.sha256(r7_cfg_proof.encode()).hexdigest() == payload.get("proof_sha256")
            and "(check-sat)" in r7_cfg_proof)
        r10_recipe = payload.get("recipe", {}) if isinstance(payload, dict) else {}
        r10_gimple_ids = set(range(9))
        # 16 and 19 target llvm.bswap intrinsics, which the frozen B3 SSA
        # packet cannot encode as a transformation result.
        r10_llvm_scalar_ids = {20, 21, 22, 24, 27, 29}
        r10_scalar_qualified = (namespace == "R10/ssa"
            and local_id in r10_gimple_ids | r10_llvm_scalar_ids
            and r10_recipe.get("stage") in ("gimple", "llvm_ir")
            and r10_recipe.get("proof_contract", {}).get("status") == "proved")
        r10_cfg_qualified = (namespace == "R10/cfg" and local_id == 0
            and r10_recipe.get("stage") == "gimple"
            and r10_recipe.get("proof_contract", {}).get("status") == "proved")
        k5_qualified = namespace == "R7/ssa" and local_id in k5_supported
        rows.append({
            "transformation_id": stable_id(e),
            "source_bank": e.get("origin", {}).get("namespace", "unknown"),
            "source_local_id": e.get("origin", {}).get("local_id", e.get("id")),
            "source_catalog_id": e.get("id"),
            "catalog_state": state,
            "execution_state": execution,
            "parameters": payload,
            "parameter_schema_status": "not_extracted" if payload else "missing",
            "adapter": payload.get("adapter") if isinstance(payload, dict) else None,
            "dependencies": payload.get("dependencies") if isinstance(payload, dict) else None,
            "commit_class": payload.get("commit_class") if isinstance(payload, dict) else None,
            "legality_contract": {
                "proof_contract": proof or None,
                "guards": guards,
                "status": proof.get("status", "not_recorded") if isinstance(proof, dict) else "not_recorded",
            },
            "qualification": "qualified_experimental" if (r13_qualified or r9_qualified or r7_cfg_qualified or r10_scalar_qualified or r10_cfg_qualified or k5_qualified) else "unqualified_migration_candidate",
            "qualification_evidence": ("frozen_R13_query_match_and_expected_or_alternative_output_gate" if r13_qualified
                else "enabled_R9_scalar_recipe_with_recorded_unsat_equivalence_proof" if r9_qualified
                else "R7_literal_branch_recipe_with_hashed_unsat_bitvector_certificate" if r7_cfg_qualified
                else "R10_proved_straight_line_integer_GIMPLE_or_LLVM_scalar_snapshot" if r10_scalar_qualified
                else "R10_proved_single_branch_constant_return_CFG_snapshot" if r10_cfg_qualified
                else "SMT_proved_scalar_graph_with_frozen_E2_rotate_lowering" if k5_qualified else None),
        })
    # E14's four frozen, deterministic CFG contraction contracts are not in
    # the older cross-generation SSA catalog. Give each exact source row a
    # phase-wide stable ID and preserve its lookup payload verbatim.
    e14_path = Path("selfhost/assets/transformation_banks/native_e14/assets/cfg_bank.i64")
    if e14_path.exists():
        import numpy as np
        bank = np.fromfile(e14_path, dtype=np.int64)
        if bank.size != 16:
            raise ValueError("native E14 CFG bank must contain four four-field records")
        for i, record in enumerate(bank.reshape(4, 4)):
            payload = {"contract": "E14 predecessor/successor/phi CFG contraction",
                       "record": [int(x) for x in record],
                       "fields": ["predecessor_br_count", "predecessor_cond_count", "successor_has_phi", "native_rule_id"],
                       "legality": "existing e14_validate/e14_propose/e14_commit transaction"}
            key = hashlib.sha256(json.dumps(payload, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
            rows.append({"transformation_id": f"ssa:native_e14:{key}", "source_bank": "native_e14",
                "source_local_id": int(record[3]), "source_catalog_id": None,
                "catalog_state": "frozen_native_reference", "execution_state": "existing_e14_transaction",
                "parameters": payload, "parameter_schema_status": "explicit_record_schema",
                "adapter": "e14_step/e14_commit", "dependencies": [], "commit_class": "cfg_contraction",
                "legality_contract": {"proof_contract": None, "guards": [payload["legality"]],
                                      "status": "deterministic_runtime_validation"},
                "qualification": "qualified_experimental",
                "qualification_evidence": "frozen_E14_lookup_row_and_deterministic_legality_contract"})
    # E6 SSA has one immutable, deterministic edit program: bypass a pure bool
    # conversion feeding a conditional branch, then delete the conversion only
    # after the ordinary liveness/use transaction proves it dead.
    e6_path=Path("selfhost/assets/transformation_banks/native_e6/assets/ssa_program.i64")
    if e6_path.exists():
        import numpy as np
        program=np.fromfile(e6_path,dtype=np.int64).tolist()
        if program != [2,0,1,0,0,0,1,0]: raise ValueError("native E6 SSA program differs from audited edit contract")
        payload={"contract":"E6 SSA bool-to-input conditional branch rewrite",
            "program":program,"source":"ncc_e6_ssa_collect/ncc_e6_edit_i64/ncc_e6_ssa_dead",
            "legality":"candidate cbr->pure bool->live integer input; same block/function; event-order ranks; bool deleted only when unreferenced and unprotected"}
        key=hashlib.sha256(json.dumps(payload,sort_keys=True,separators=(",",":")).encode()).hexdigest()
        rows.append({"transformation_id":f"ssa:native_e6:{key}","source_bank":"native_e6","source_local_id":0,
            "source_catalog_id":None,"catalog_state":"frozen_native_reference","execution_state":"existing_e6_ssa_transaction",
            "parameters":payload,"parameter_schema_status":"explicit_e6_program","adapter":"rewrite_ssa_branch_conditions",
            "dependencies":["SSA event-order ranks","pure/use/liveness recomputation"],"commit_class":"ssa_operand_rewrite_and_dead_row",
            "legality_contract":{"proof_contract":None,"guards":[payload["legality"]],"status":"deterministic_native_gate"},
            "qualification":"qualified_experimental","qualification_evidence":"native_E6_collect_predicate_and_exact_edit_program"})
    ids = [r["transformation_id"] for r in rows]
    if len(set(ids)) != len(ids):
        raise ValueError("stable transformation ID collision in source catalog")
    qualified = sum(r["qualification"] == "qualified_experimental" for r in rows)
    return {"schema": "ssa-transformation-table-v1", "source_catalog": str(source),
            "source_catalog_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
            "count": len(rows), "active_for_selector": qualified,
            "entries": rows}


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source", type=Path, default=Path("optimization_training/banks/ssa/bank.json"))
    p.add_argument("--out", type=Path, default=Path("optimization_training/ssa_unified/transformation_table.json"))
    a = p.parse_args()
    table = make_table(a.source)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_text(json.dumps(table, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"table": str(a.out), "entries": table["count"],
                      "active_for_selector": table["active_for_selector"],
                      "source_catalog_sha256": table["source_catalog_sha256"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
