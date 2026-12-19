"""Assemble a single live PTX module by alpha-renaming private symbols only.
Identical immutable constants are interned across groups. Entry-point names and parameter ABI remain unchanged.
"""
import re,json,hashlib,argparse
from pathlib import Path
U=Path(__file__).resolve().parent / "vendor_v060"
GROUPS=('live','records','search','neural','fused','history','neural_local','chunk4','chunk8','chunk16')
HEADER='.version 7.0\n.target sm_75\n.address_size 64\n'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def entries(text):return re.findall(r'(?m)^\.visible \.entry (\w+)\(',text)
def devices(text):return re.findall(r'(?m)^\.func (?:\([^\n]*?\) )?(\w+)\(',text)
def remove_entry(text,name):
    m=re.search(r'(?m)^\.visible \.entry '+re.escape(name)+r'\(',text);assert m
    start=text.index('{',m.end());i=start+1;depth=1
    while depth:
        depth+=(text[i]=='{')-(text[i]=='}');i+=1
    return text[:m.start()]+text[i:]
CONST=re.compile(r'^\.const \.align (\d+) \.b8 (\w+)\[(\d+)\] = \{([^\n]+)\};\n',re.M)
def intern_constants(text):
    unique={};aliases={};sizes=[]
    def intern(m):
        align,name,count,data=m.groups();vals=bytes(map(int,data.split(', ')))
        if len(vals)!=int(count):raise ValueError('invalid constant initializer '+name)
        key=(int(align),len(vals),vals);sizes.append(len(vals))
        if key in unique:aliases[name]=unique[key];return ''
        unique[key]=name;return m[0]
    fixed=CONST.sub(intern,text)
    for old,new in aliases.items():
        pat=r'(?m)^(    mov\.u64 %v\d+, )'+re.escape(old)+r'(;)$'
        fixed,k=re.subn(pat,lambda m:m[1]+new+m[2],fixed)
        if not k or re.search(r'\b'+re.escape(old)+r'\b',fixed):raise ValueError('unexpected constant reference '+old)
    declarations=re.findall(r'(?m)^\.const\b',fixed)
    if len(declarations)!=len(unique):raise ValueError('unknown constant declaration')
    total=sum(k[1] for k in unique)
    # Also account for alignment padding for actual static allocation.
    allocation=0
    for align,size,_ in unique:
        allocation=(allocation+align-1)//align*align+size
    if allocation>65536:raise ValueError('constant memory overflow')
    return fixed,dict(before=len(sizes),after=len(unique),bytes_before=sum(sizes),bytes_after=total,aligned_bytes=allocation)

def validate_module(text):
    if re.search(r'(?m)^\s*setp\.\w+\.[sub]8\b',text):raise ValueError('unsupported byte comparison reached bundler')
    required={'ncc_live_chunk4':128,'ncc_live_first_batch':128,'ncc_live_chunk':256,'ncc_live_chunk16':512}
    for name,n in required.items():
        if name in entries(text):
            pat=r'(?m)^\.visible \.entry '+re.escape(name)+r'\(\n[^)]*\n\)\n\.maxntid '+str(n)+r', 1, 1\n\.minnctapersm 1\n\{'
            if not re.search(pat,text):raise ValueError('missing required launch bounds '+name)

def bundle(out):
    parts=[];seen=set();groups={}
    for group in GROUPS:
        path=out/(group+'.ptx');t=path.read_bytes().decode("ascii");assert t.startswith(HEADER)
        for n in entries(t):
            if n in seen:
                # neural_local contains wrappers for the already-tested direct fused kernels.
                if group!='neural_local' or n not in ('ncc_live_fused','ncc_live_chart_fused'):raise ValueError('duplicate entry '+n)
                t=remove_entry(t,n)
        es=entries(t);seen.update(es);ds=devices(t);consts=re.findall(r'(?m)^\.const .*?\b(G\d+)\[',t)
        names={n:group+'_'+n for n in ds+consts};pattern=r'\b(?:'+'|'.join(map(re.escape,sorted(names,key=len,reverse=True)))+r')\b' if names else None
        body=t[len(HEADER):];body=re.sub(pattern,lambda m:names[m[0]],body) if pattern else body;parts.append(body)
        groups[group]={'entries':es,'private_symbols':len(names),'sha256':sha(path)}
    combined=out/'kernels_live_sm75.ptx';text,constant_stats=intern_constants(HEADER+'\n'.join(parts));validate_module(text);validate_module((out/'math.ptx').read_bytes().decode("ascii"));combined.write_bytes(text.encode("ascii"));assert len(devices(text))==len(set(devices(text)));assert len(entries(text))==len(set(entries(text)))
    driver=(U/'cuda_driver.c').read_text();required=sorted(set(re.findall(r'"(ncc_live_[a-zA-Z0-9_]+)"',driver)));math=sorted(set(re.findall(r'"(ncc_[a-zA-Z0-9_]+_v1)"',driver)));me=entries((out/'math.ptx').read_bytes().decode("ascii"));missing=sorted(set(required)-seen);mm=sorted(set(math)-set(me))
    assert not missing and mm==['ncc_linear_gelu_v1'],(missing,mm)
    report=dict(constants=constant_stats,scope='P26 entry inventory; private namespaced combined module with interned immutable constants',groups=groups,math_entries=me,math_required=math,math_missing=mm,live_entries=sorted(seen),live_required=required,live_missing=missing,total_entries=len(seen)+len(me),live_inventory_complete=True,strict_math_inventory_complete=True,combined_sha256=sha(combined),math_sha256=sha(out/'math.ptx'))
    (out/'inventory.json').write_text(json.dumps(report,indent=2));print('strict math',len(me),'live',len(required),'research extra',len(seen-set(required)),'total',report['total_entries'])
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);bundle(p.parse_args().out)
