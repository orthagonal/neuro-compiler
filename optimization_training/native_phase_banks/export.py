import argparse,json,hashlib
from pathlib import Path
import torch,numpy as np
p=argparse.ArgumentParser();p.add_argument('--banks',type=Path,required=True);a=p.parse_args();here=Path(__file__).parent
for phase in ('ssa','isel'):
 d=a.banks/phase; c=json.loads((d/'bank.json').read_text()); ids=c['selector_slot_to_phase_id']; out=here/'generated'/f'{phase}.inc'; maps=[]
 for i in ids:
  e=c['entries'][i];ns=e['origin']['namespace'];v=e['payload'];local=e['origin']['local_id'];m=-1
  if phase=='ssa' and ns=='R9/xr4' and v['enabled']:m=int(local)
  elif phase=='ssa' and ns=='R7/cfg':m=100+int(v['recipe']['source']['condition'])
  elif phase=='isel' and (ns=='R11/rotate' or ns=='R10/isel' and v.get('recipe',{}).get('encoding')=='native-ssa-to-observed-rotate-v1'):m=int(local)
  maps.append(m)
 with out.open('w') as f:
  f.write(f'PG_DATA int {phase}_map[{len(ids)}]={{'+','.join(map(str,maps))+'};\n')
  for name,prefix in [('locator','l'),('selector','s')]:
   ck=torch.load(d/(name+'.pt'),map_location='cpu',weights_only=True); sd=ck['state_dict']; assert (name=='locator' or ck['selector_ids']==ids)
   for k,suffix in [('0.weight','w'),('0.bias','b'),('2.weight','o'),('2.bias','ob')]:
    x=sd[k].numpy().astype(np.float32).ravel();f.write(f'PG_DATA float {phase}_{prefix}{suffix}[{len(x)}]={{\n')
    for i in range(0,len(x),16):f.write(','.join(float(v).hex()+'f' for v in x[i:i+16])+',\n')
    f.write('};\n')
  f.write(f'PG_FN int {phase}_predict(const float*x,float*z){{int i=pg::predict(x,{phase}_lw,{phase}_lb,{phase}_lo,{phase}_lob,{phase}_sw,{phase}_sb,{phase}_so,{phase}_sob,{len(ids)},z);return {phase}_map[i];}}\n')
  f.write(f'PG_FN int {phase}_phase_slot(const float*x,float*z){{return pg::predict(x,{phase}_lw,{phase}_lb,{phase}_lo,{phase}_lob,{phase}_sw,{phase}_sb,{phase}_so,{phase}_sob,{len(ids)},z);}}\n')
 print(phase,len(ids),sum(x>=0 for x in maps),hashlib.sha256(out.read_bytes()).hexdigest())
