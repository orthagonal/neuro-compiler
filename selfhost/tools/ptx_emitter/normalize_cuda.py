"""Restricted CUDA source adaptation, not a CUDA C++ compiler. All actual bodies go through native AST/SSA."""
import argparse,re
from pathlib import Path
TYPES={'int':'i32','unsigned':'u32','unsigned int':'u32','long long':'i64','unsigned long long':'u64','float':'f32'}
PROT={}
for prefix in ['tid','ctaid','ntid','nctaid']:
    for axis in 'xyz': PROT[f'ncc_ptx_{prefix}_{axis}']='unsigned {}(void);'
for n in ['laneid','activemask']: PROT['ncc_ptx_'+n]='unsigned {}(void);'
for n,t in [('barrier','void'),('fence','void')]: PROT['ncc_ptx_'+n]=t+' {}(void);'
PROT['ncc_ptx_syncwarp']='void {}(unsigned mask);'
PROT['ncc_ptx_ballot']='unsigned {}(unsigned mask,int pred);'
for t,code in TYPES.items(): PROT['ncc_ptx_shared_'+code]=t+' *{}(unsigned count);'
for t,code in [('int','i32'),('unsigned','u32'),('float','f32')]:
    for op in ['shfl','down']: PROT[f'ncc_ptx_{op}_{code}']=t+' {}(unsigned mask,'+t+' x,unsigned lane);'
for t,code in [('int','i32'),('unsigned','u32'),('unsigned long long','u64'),('float','f32')]:
    for op in (['add'] if code=='f32' else ['add','or']): PROT[f'ncc_ptx_atomic_{op}_{code}']=t+' {}('+t+' *p,'+t+' v);'
for t,code in [('unsigned','u32'),('unsigned long long','u64')]:
    PROT['ncc_ptx_atomic_exch_'+code]=t+' {}('+t+' *p,'+t+' v);'
    PROT['ncc_ptx_atomic_cas_'+code]=t+' {}('+t+' *p,'+t+' compare,'+t+' v);'
for n,t in [('ctz64','unsigned long long'),('popc64','unsigned long long'),('popc32','unsigned')]:PROT['ncc_ptx_'+n]='unsigned {}('+t+' x);'
PROT["ncc_ptx_as_f32"]="float {}(unsigned x);"
PROT["ncc_ptx_as_u32"]="unsigned {}(float x);"
for n in ('erf', 'rsqrt', 'sqrt', 'abs', 'log2', 'exp'):
    PROT['ncc_ptx_'+n+'_f32']='float {}(float x);'
PROT['ncc_ptx_max_f32']='float {}(float x,float y);'
JOB_TYPES={'u8':'unsigned char','i64':'long long','f32':'float','u64':'unsigned long long','i32':'int','beam':'Beam'}
for code,t in JOB_TYPES.items():PROT['ncc_ptx_job_'+code]=t+' *{}(unsigned long long x);'
def normalize(text):
    # This deliberately accepts no string/char literals, directives, or C++ templates.
    text=re.sub(r'//[^\n]*|/\*.*?\*/',' ',text,flags=re.S)
    text=re.sub(r'\bextern\s+"C"\s+(?=__global__|__device__)','',text)
    if re.search(r'[\'"#]|\b(?:template|namespace|class|sizeof|asm|__asm__|__constant__|__managed__|__launch_bounds__|__restrict__|__forceinline__)\b|<<<|>>>',text):raise ValueError('unsupported CUDA syntax')
    # Names are an explicit ABI: device functions ncc_dev_*, entry functions ncc_*.
    pat=r'\b(__global__|__device__)\s+(?:static\s+)?(?:inline\s+)?(?:void|unsigned long long|long long|unsigned int|unsigned|int|float)\s+([A-Za-z_]\w*)\s*\('
    def annotation(m):
        kind,n=m.groups();d=n.startswith('ncc_dev_')
        if not n.startswith('ncc_') or d!=(kind=='__device__'):raise ValueError('entry/device naming contract: '+n)
        return re.sub(r'^__(?:global|device)__\s+','',m[0])
    text=re.sub(pat,annotation,text)
    # Only one fixed-size scalar array per declaration; no initializer or dynamic allocation.
    types='|'.join(map(re.escape,sorted(TYPES,key=len,reverse=True)))
    def shared(m):
        t,n,size=m.groups();size=int(size)
        if not 0<size<=12288:raise ValueError('invalid shared extent')
        return f'{t} *{n}=ncc_ptx_shared_{TYPES[t]}({size}u);'
    text=re.sub(r'\b__shared__\s+('+types+r')\s+([A-Za-z_]\w*)\s*\[\s*([0-9]+)\s*\]\s*;',shared,text)
    for old,new in [('threadIdx','tid'),('blockIdx','ctaid'),('blockDim','ntid'),('gridDim','nctaid')]:text=re.sub(r'\b'+old+r'\s*\.\s*([xyz])\b',lambda m:f'ncc_ptx_{new}_{m[1]}()',text)
    text=re.sub(r'\b__syncwarp\s*\(\s*\)', 'ncc_ptx_syncwarp(0xffffffffu)',text)
    for old,new in [('__syncthreads','barrier'),('__syncwarp','syncwarp'),('__threadfence','fence'),('__activemask','activemask'),('__ballot_sync','ballot')]:text=re.sub(r'\b'+old+r'\b','ncc_ptx_'+new,text)
    if re.search(r'\b(?:__\w+|atomic\w+|threadIdx|blockIdx|blockDim|gridDim)\b',text):raise ValueError('unsupported or overloaded CUDA operation; use typed ncc_ptx_* intrinsic')
    used=set(re.findall(r'\bncc_ptx_\w+\b',text));unknown=used-PROT.keys()
    if unknown:raise ValueError('unknown intrinsic: '+str(sorted(unknown)))
    beam='ncc_ptx_job_beam'
    if beam in used:
        m=re.search(r'} Beam;',text)
        if not m:raise ValueError('missing Beam declaration')
        text=text[:m.end()]+'\n'+PROT[beam].format(beam)+'\n'+text[m.end():];used.remove(beam)
    return '\n'.join(PROT[n].format(n) for n in sorted(used))+'\n'+text+'\n' 
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.unlink(missing_ok=True);a.output.write_text(normalize(a.source.read_text()))
