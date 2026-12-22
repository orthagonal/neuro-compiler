import re, subprocess
from pathlib import Path
items = {}
for label in ['candidate','baseline']:
 p=f'optimization_training/runs/xxhash_code_size_compare/{label}.obj'
 out=subprocess.check_output(['llvm-objdump','--syms',p],text=True,errors='replace')
 entries=[]
 for line in out.splitlines():
  m=re.search(r'\(sec\s+1\).*?0x([0-9a-fA-F]+)\s+(\S+)$',line)
  if m: entries.append((int(m.group(1),16),m.group(2)))
 entries=sorted(entries)
 end=0x34b7 if label=='candidate' else 9111
 sizes={name:(entries[i+1][0] if i+1<len(entries) else end)-off for i,(off,name) in enumerate(entries)}
 items[label]=sizes
print('symbols candidate',len(items['candidate']),'baseline',len(items['baseline']))
for name in sorted(set(items['candidate'])|set(items['baseline'])):
 a=items['candidate'].get(name,0);b=items['baseline'].get(name,0)
 if a!=b: print(f'{name:28s} {b:5d} -> {a:5d} ({a-b:+d})')
