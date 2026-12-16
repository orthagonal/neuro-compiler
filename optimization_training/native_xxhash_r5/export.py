"""Export the exact V7 learned FP32 classifier weights and proved table order."""
import argparse,hashlib,json,struct
from pathlib import Path
import torch

def main():
 p=argparse.ArgumentParser();p.add_argument('--checkpoint',type=Path,required=True);p.add_argument('--bank',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
 m=torch.load(a.checkpoint,map_location='cpu',weights_only=True);bank=json.loads(a.bank.read_text());assert m['cfg_id_order']==[e['candidate_id'] for e in bank]
 def digest(b):return hashlib.sha256(b).hexdigest()
 def bits(t):return [struct.unpack('<I',struct.pack('<f',float(v)))[0] for v in t.flatten()]
 l=m['locator_cfg'];s=m['selector_cfg'];assert tuple(l['weight'].shape)==(1,3) and tuple(s['weight'].shape)==(2,3)
 li=bits(l['weight'])+bits(l['bias']);si=bits(s['weight'])+bits(s['bias']);table=[]
 for i,e in enumerate(bank):
  assert e['recipe']['source']['condition']==i and e['recipe']['target']['target_port']==1-i and digest(e['proof'].encode())==e['proof_sha256']
  table += [i,1-i];(a.out/f'bank_{i}.smt2').write_text(e['proof'])
 (a.out/'bank.inc').write_text('/* Exact trained V7 FP32 bits and proof-linked bank order. */\nBANK_CONST uint32_t XR5_LOC[4]={'+','.join(hex(x)+'u' for x in li)+'};\nBANK_CONST uint32_t XR5_SEL[8]={'+','.join(hex(x)+'u' for x in si)+'};\nBANK_CONST int XR5_TABLE[4]={'+','.join(map(str,table))+'};\n')
 (a.out/'manifest.json').write_text(json.dumps({'source_checkpoint_sha256':digest(a.checkpoint.read_bytes()),'source_bank_sha256':digest(a.bank.read_bytes()),'cfg_ids':m['cfg_id_order'],'fp32_bits':{'locator':li,'selector':si},'table':table,'proof_sha256':[e['proof_sha256'] for e in bank]},indent=2)+'\n');(a.out/'cfg-bank.json').write_text(json.dumps(bank,indent=2)+'\n')
if __name__=='__main__':main()
