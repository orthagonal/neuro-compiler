"""Conservative path expansion of acyclic LLVM MIR. Branches and PHIs are
translated to internal proof instructions, not optimizer rules. Frame indices
represent private, nonescaping slots before frame lowering only.
"""
import re
from semantic import need,Unsupported

def paths(lines):
    blocks={};succ={};slots={};cur=None;frame=False
    for raw in lines:
        need(not re.search(r'\b(?:volatile|atomic|seq_cst|acquire|release)\b',raw),'unsupported memory effect')
        s=raw.strip();s=re.sub(r'^\d+[A-Z]\s+','',s)
        if not s or s.startswith(('# Machine code for function','# End machine code for function','Function Live Ins:',';','liveins:')):continue
        if s=='Frame Objects:':need(cur is None,'frame after block');frame=True;continue
        if frame and (m:=re.fullmatch(r'fi#(\d+): size=(\d+), align=(\d+)(?:, spill slot)?',s)):
            k,n,a=map(int,m.groups());need(k not in slots and n in (1,2,4,8) and a>0 and a&(a-1)==0,'unsupported frame object');slots[k]=(n,a);continue
        if frame and re.fullmatch(r'fi#-\d+: size=\d+, align=\d+, fixed, at location \[SP[+-]\d+\]',s):continue
        if (m:=re.fullmatch(r'bb\.(\d+)(?:\s*\([^)]*\))?:',s)):
            cur=m[1];need(cur not in blocks,'duplicate MIR block');blocks[cur]=[];frame=False;continue
        need(cur is not None,'unsupported frame/header: '+s[:80])
        if s.startswith('successors:'):
            need(cur not in succ,'duplicate successor list');succ[cur]=set(re.findall(r'%bb\.(\d+)',s.split(';')[0]));continue
        s=re.split(r',?\s*debug-location !\d+|\s+::\s+|;',s,maxsplit=1)[0].strip();need(s and not s.startswith('__'),'reserved or empty MIR instruction');blocks[cur].append(s)
    need(blocks,'no blocks');order=list(blocks);nexts=dict(zip(order,order[1:]));out=[]
    def visit(k,prev,prefix,seen):
        need(k in blocks and k not in seen,'cyclic or missing MIR block');need(len(out)<64 and len(prefix)<2048,'MIR path budget');code=[];phi=[];tails=[]
        for s in blocks[k]:
            if (m:=re.fullmatch(r'(.+?) = PHI (.+)',s)):
                need(not code and not tails,'late PHI');a=m[2].split(', ');need(len(a)%2==0,'PHI arity');xs=[v for v,p in zip(a[::2],a[1::2]) if p==f'%bb.{prev}'];need(len(xs)==1,'PHI missing predecessor');phi.append((m[1],xs[0]));continue
            if re.match(r'(?:JCC_\d|JMP_\d|RET(?:64)?\b)',s):tails.append(s)
            else:need(not tails,'instruction after terminator');code.append(s)
        if phi:code.insert(0,'__phi '+ ';'.join(d+'='+v for d,v in phi))
        p=prefix+code;edges=[]
        if tails and re.fullmatch(r'RET(?:64)? 0(?:, .+)?',tails[0]):
            need(len(tails)==1 and not succ.get(k),'return successors');out.append(p+tails);return
        if tails and (m:=re.fullmatch(r'JCC_[124] %bb\.(\d+), (\d+), implicit (?:killed )?\$eflags',tails[0])):
            need(len(tails)<=2,'multiple branches');false=nexts.get(k)
            if len(tails)==2:
                j=re.fullmatch(r'JMP_[124] %bb\.(\d+)',tails[1]);need(j,'unsupported conditional tail');false=j[1]
            need(false is not None,'missing fallthrough');edges=[(m[1],p+[f'__guard {m[2]} 1']),(false,p+[f'__guard {m[2]} 0'])]
        elif tails:
            m=re.fullmatch(r'JMP_[124] %bb\.(\d+)',tails[0]);need(m and len(tails)==1,'unsupported terminator');edges=[(m[1],p)]
        else:
            need(k in nexts,'missing terminal instruction');edges=[(nexts[k],p)]
        if k in succ:need(set(t for t,_ in edges)==succ[k],'successor mismatch')
        for t,p in edges:visit(t,k,p,seen|{k})
    visit(order[0],None,[],set());need(out,'no return paths');return out,slots
