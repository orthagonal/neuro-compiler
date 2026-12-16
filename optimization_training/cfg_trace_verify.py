"""Conditional GIMPLE trace bisimulation, not a compiler optimization pass.
Only identical reachable statements/tests; literal branch resolution and label-only
stuttering. Assumes same declarations, target, callee bindings and hidden context.
Rejects reachable switch/PHI/unknown statement and jump-only cycles. Does not assign IDs.
"""
import re
from collections import deque
class Unsupported(ValueError): pass

def need(x,msg):
    if not x: raise Unsupported(msg)
LABEL=r'<(?:D\.\d+|bb \d+)>'
ID=r'[A-Za-z_][\w.]*'
LIT=r'[01]'
COND=r'([^;{}<>]*?(?:[<>]=?[^;{}<>]*?)?)'
# Restrict executable statements to known scalar assignment, load, direct call,
# simple comparison and return syntax. The instructions are NOT interpreted.
# Their equality is the invariant, including memory effects and possible traps.
ASSIGN=re.compile(rf'{ID} = [A-Za-z0-9_., ()*+\-/&|^~<>!=]+;')
CALL=re.compile(rf'{ID} \([A-Za-z0-9_., ()*+\-/&|^~<>!=]*\);')
TEST=re.compile(rf'(?:{ID}|\d+B?) (?:==|!=|<|>|<=|>=) (?:{ID}|\d+B?)')
DECL=re.compile(rf'(?:const |volatile )?(?:[A-Za-z_][\w ]*\s+)(?:\*\s*)?{ID};')

def parse(lines):
    need(len(lines)>2 and lines[1].strip()=='{' and lines[-1].strip()=='}','function boundary')
    header=lines[0].strip();need(re.fullmatch(r'[\w *]+\([^;{}]*\)',header),'header')
    declarations=[];code=[];labels={};started=False;i=2
    while i<len(lines)-1:
        s=lines[i].strip();i+=1
        if not s or re.fullmatch(r'// predicted .+ predictor\.',s):continue
        need(not any(c in s for c in ('"',"'",'\\')),'quoted or escaped text')
        if not started and DECL.fullmatch(s):declarations.append(s);continue
        started=True
        if (m:=re.fullmatch(r'('+LABEL+r')\s*:',s)):
            need(m[1] not in labels,'duplicate label');labels[m[1]]=len(code);continue
        # GCC's early and CFG dumps use one-line and three-line branches.
        if re.fullmatch(r'if \(.+\)',s):
            need(i+2<len(lines)-1,'truncated branch');s+=' '+lines[i].strip()+' '+lines[i+1].strip()+' '+lines[i+2].strip();i+=3
        s=re.sub(r'\s+\[INV\]', '', s)
        if (m:=re.fullmatch(r'if \((.+)\) goto ('+LABEL+r'); else goto ('+LABEL+r');',s)):
            test,a,b=m.groups();need(TEST.fullmatch(test),'unsupported test');code.append(('if',test,a,b));continue
        if (m:=re.fullmatch(r'goto ('+LABEL+r');',s)):
            code.append(('jump',m[1]));continue
        if re.fullmatch(r'return(?: '+ID+r'| -?\d+)?;',s) or s=='__builtin_unreachable ();':code.append(('end',s));continue
        if ASSIGN.fullmatch(s) or CALL.fullmatch(s):code.append(('step',s));continue
        # Preserve unknown statements as opaque rejected nodes. In particular,
        # a reachable switch/PHI/asm or computed goto never becomes a step.
        code.append(('unsupported',s))
    need(code,'empty code');return header,declarations,code,labels

def verify(before,after):
    a,b=parse(before),parse(after);need(a[:2]==b[:2],'different signature or declarations')
    reached=[set(),set()];edges=[];literal=[]
    def resolve(f,i,side):
        c,l=f[2:];seen=set()
        while True:
            need(0<=i<len(c),'invalid target/fallthrough');need(i not in seen,'jump-only cycle');seen.add(i);reached[side].add(i);s=c[i]
            if s[0]=='jump':need(s[1] in l,'unknown jump');i=l[s[1]];continue
            if s[0]=='if' and (m:=re.fullmatch(r'([01]) (==|!=) ([01])',s[1])):
                take=(m[1]==m[3])==(m[2]=='==');k=s[2] if take else s[3];need(k in l,'unknown literal target');literal.append((side,i,s[1],take));i=l[k];continue
            return i,s
    q=deque([(0,0)]);seen=set()
    while q:
        x,y=q.popleft();i,u=resolve(a,x,0);j,v=resolve(b,y,1)
        if (i,j) in seen:continue
        seen.add((i,j));need(len(seen)<10000,'pair budget');need(u[0]==v[0] and u[0]!='unsupported' and u[1]==v[1],'different or unsupported reachable statement');edges.append((i,j,u[0],u[1]))
        if u[0]=='step':q.append((i+1,j+1))
        elif u[0]=='if':
            for k in (2,3):need(u[k] in a[3] and v[k] in b[3],'unknown branch label');q.append((a[3][u[k]],b[3][v[k]]))
        else:need(u[0]=='end','unknown state')
    return dict(status='proved_conditional',method='lockstep_reachable_statement_bisimulation',guards=['same GIMPLE types, target, callee bindings, global and hidden semantic context','identical reachable statement and branch-test semantics','only literal 0/1 equality or inequality branches resolved','no reachable unsupported statement'],matched_states=len(seen),source_nodes=len(a[2]),target_nodes=len(b[2]),source_unreachable=len(a[2])-len(reached[0]),target_unreachable=len(b[2])-len(reached[1]),literal_branches=sorted(set(literal)),matched_pairs=edges)
