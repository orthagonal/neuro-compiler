"""Install ISEL orchestration with explicit baseline diagnostics."""
from pathlib import Path
import argparse, re, shutil, json

def stop(message):
    raise SystemExit(message+" No files changed.")

p=argparse.ArgumentParser()
p.add_argument("--root",type=Path,required=True)
a=p.parse_args()
root=a.root.resolve()/"selfhost"
base=root/"compiler/middleend/adapters_r9"
entry=base/"pipeline_e15.c"
flow=base/"pipeline_stages/mir_optimization.inc"
dest=base/"pipeline_stages/isel_phase_bank.inc"
payload=(Path(__file__).resolve().parent/"selfhost/compiler/middleend/adapters_r9/pipeline_stages/isel_phase_bank.inc").read_bytes()
for path in (entry,flow):
    if not path.is_file(): stop("Missing "+str(path))
e=entry.read_text(encoding="utf-8-sig")
f=flow.read_text(encoding="utf-8-sig")
inc='#include "pipeline_stages/isel_phase_bank.inc"'
call='run_isel_phase_bank(rt,s,r,asset,win64,schedule,headers,operands,total,O);'
if inc in e and call in f and dest.exists() and dest.read_bytes()==payload:
    print("Already applied.")
    raise SystemExit(0)
if inc in e or call in f or (dest.exists() and dest.read_bytes()!=payload):
    stop("Partial or conflicting ISEL installation. Inspect "+str(dest)+".")
# Stage diagnostics is included at file scope before the allocator functions.
anchor='#include "pipeline_stages/stage_diagnostics.inc"'
if e.count(anchor)!=1:
    stop("Cannot locate the file-scope stage_diagnostics include in "+str(entry)+". Includes found: "+", ".join(re.findall(r'#include[^\n]*pipeline_stages/[^\n]*',e)))
start=re.search(r'(?m)^[ \t]*if\s*\([^\n]*->address[^\n]*rewrite_address_modes\s*\(',f)
end=re.compile(r'capture_mir_stage\s*\(\s*rt\s*,\s*"post_g3c"\s*,\s*headers\s*,\s*operands\s*,\s*total\s*,\s*O\s*\)\s*;')
ends=list(end.finditer(f))
if not start or len(ends)!=1 or ends[0].start()<start.start():
    stop(f"Cannot identify ISEL block in {flow} (address={bool(start)}, captures={len(ends)}).")
old=f[start.start():ends[0].end()].strip()
expected='''if(asset&&asset->recovery&&asset->recovery->address&&!r->error&&(win64||(schedule&&schedule->region_guard&&schedule->identity_guard)))r->error=rewrite_address_modes(rt,
    s,r,asset->recovery->address,schedule?schedule->region_guard:NULL);
capture_mir_stage(rt,"post_g4b16c",headers,operands,total,O);
if(asset&&asset->recovery&&asset->recovery->g3c&&!r->error&&(win64||(schedule&&schedule->region_guard&&schedule->identity_guard)))r->error=rewrite_instruction_selection(rt,
    s,r,asset->recovery->g3c,schedule?schedule->region_guard:NULL);
capture_mir_stage(rt,"post_g3c",headers,operands,total,O);'''
compact=lambda s: re.sub(r'\s+','',s)
if compact(old)!=compact(expected):
    stop("ISEL statements differ in "+str(flow)+". Review this block:\n"+old)
new_e=e.replace(anchor,anchor+"\n"+inc)
new_f=f[:start.start()]+call+f[ends[0].end():]
changes={entry:new_e.encode(),flow:new_f.encode()}
inventory=root/"tools/phase_banks/families.json"
if inventory.exists():
    data=json.loads(inventory.read_text(encoding="utf-8-sig"))
    changed=False
    for family in data:
        for site in family["sites"]:
            if site["symbol"] in ("rewrite_address_modes","rewrite_instruction_selection") and site["file"].endswith("pipeline_stages/mir_optimization.inc"):
                site["file"]="compiler/middleend/adapters_r9/pipeline_stages/isel_phase_bank.inc"
                changed=True
    if changed: changes[inventory]=(json.dumps(data,indent=2)+"\n").encode()
for path in changes:
    if path.with_name(path.name+".isel-bank-backup").exists():
        stop("Backup already exists: "+str(path))
for path in changes: shutil.copy2(path,path.with_name(path.name+".isel-bank-backup"))
dest.write_bytes(payload)
for path,data in changes.items(): path.write_bytes(data)
print("Applied ISEL phase entry point. Rebuild and qualify on Windows.")
