"""Strict scalar subset. Reject unsupported constructs, never approximate them."""
import re

class Unsupported(ValueError): pass

class Graph:
    def __init__(self, bits, names):
        self.bits=bits; self.nodes=[]; self.env={}; self.consts={}
        self.inputs=[self.add('input', [], {'position':i}) for i in range(len(names))]
        self.env.update(zip(names,self.inputs)); self.output=None
    def add(self, op, operands, attrs=None):
        i=len(self.nodes); self.nodes.append(dict(id=i,op=op,type={'kind':'bitvector','bits':self.bits},operands=operands,attrs=attrs or {})); return i
    def val(self, token):
        token=token.strip()
        if token in self.env: return self.env[token]
        if re.fullmatch(r'-?\d+',token):
            n=int(token) % (1<<self.bits)
            if n not in self.consts: self.consts[n]=self.add('const',[],{'value':str(n)})
            return self.consts[n]
        raise Unsupported('unrecognized operand: '+token)
    def binary(self, op, a, b):
        a,b=self.val(a),self.val(b)
        if op in ('shl','lshr','ashr','rotl','rotr'):
            n=self.nodes[b]
            if n['op']!='const' or int(n['attrs']['value'])>=self.bits: raise Unsupported('nonconstant or out-of-range shift')
        return self.add(op,[a,b])
    def bind(self,name,value):
        if name in self.env: raise Unsupported('redefinition')
        self.env[name]=value
    def finish(self):
        if self.output is None: raise Unsupported('no return')
        return dict(encoding='scalar-bv-v1',nodes=self.nodes,inputs=self.inputs,outputs=[self.output],effects=[],blocks=[{'id':0,'nodes':list(range(len(self.nodes)))}],edges=[],constraints=[])

LLVM_BIN='add sub mul and or xor shl lshr ashr'.split()
def llvm_graph(body):
    lines=body.splitlines(); header=lines[0]
    m=re.fullmatch(r'define\s+[^@]*?\bi(32|64)\s+@[-\w.$]+\(([^()]*)\)[^{]*\{\s*',header)
    if not m: raise Unsupported('LLVM signature')
    bits=int(m[1]); names=[]
    for arg in filter(None,map(str.strip,m[2].split(','))):
        # Only attributes which do not restrict the argument value domain.
        a=re.fullmatch(r'i'+str(bits)+r'\s+(?:(?:noundef|returned)\s+)*(%[-\w.$]+)',arg)
        if not a: raise Unsupported('LLVM argument')
        names.append(a[1])
    # Return range/poison-related attributes and unconventional calling conventions rejected.
    if re.search(r'\b(range|signext|zeroext|noalias|nonnull|dereferenceable|inreg)\b',header): raise Unsupported('LLVM signature attributes')
    g=Graph(bits,names); labels=0
    for raw in lines[1:]:
        s=raw.strip()
        if not s or s.startswith(';') or s=='}' or s.startswith('#dbg_') or re.match(r'(?:tail )?call void @llvm\.dbg\.(?:value|declare|assign)\(',s): continue
        s=re.sub(r',\s*!dbg\s*!\d+','',s)
        if re.search(r',\s*!\w+',s): raise Unsupported('LLVM non-debug metadata')
        if re.fullmatch(r'[-\w.$]+:',s):
            labels+=1
            if labels>1 or len(g.nodes)>len(g.inputs) or g.output is not None: raise Unsupported('LLVM CFG')
            continue
        if g.output is not None: raise Unsupported('instruction after return')
        m=re.fullmatch(r'ret i'+str(bits)+r' (.+)',s)
        if m: g.output=g.val(m[1]); continue
        m=re.fullmatch(r'(%[-\w.$]+) = ('+'|'.join(LLVM_BIN)+r') i'+str(bits)+r' ([^,]+), ([^,]+)',s)
        if m: g.bind(m[1],g.binary(m[2],m[3],m[4])); continue
        m=re.fullmatch(r'(%[-\w.$]+) = (?:tail )?call i'+str(bits)+r' @llvm\.fsh([lr])\.i'+str(bits)+r'\(i'+str(bits)+r' ([^,]+), i'+str(bits)+r' ([^,]+), i'+str(bits)+r' ([^,)]+)\)(?: #\d+)?',s)
        if m and m[3]==m[4]: g.bind(m[1],g.binary('rotl' if m[2]=='l' else 'rotr',m[3],m[5])); continue
        raise Unsupported('LLVM instruction: '+s[:100])
    return g.finish()

GCC_OPS={'+':'add','-':'sub','*':'mul','&':'and','|':'or','^':'xor','<<':'shl','>>':'lshr','r<<':'rotl','r>>':'rotr'}
def gcc_graph(body):
    lines=body.splitlines(); header=next((s.strip() for s in lines if s.strip() and not s.startswith(';;')), '')
    m=re.fullmatch(r'unsigned int\s+[-\w.$]+\s*\(([^()]*)\)',header)
    if not m: raise Unsupported('GCC signature (unsigned int only)')
    names=[]
    for arg in filter(None,map(str.strip,m[1].split(','))):
        a=re.fullmatch(r'unsigned int (\w+)',arg)
        if not a: raise Unsupported('GCC argument')
        names.append(a[1])
    g=Graph(32,names); blocks=0; declared=set()
    for raw in lines:
        s=raw.strip()
        if not s or s.startswith((';;','# DEBUG')) or s in (header,'{','}'): continue
        m=re.fullmatch(r'unsigned int ([\w.]+);',s)
        if m: declared.add(m[1]); continue
        if re.fullmatch(r'<bb \d+>(?: \[.*\])?\s*:',s):
            blocks+=1
            if blocks>1: raise Unsupported('GCC CFG')
            continue
        if not blocks or g.output is not None: raise Unsupported('GCC control/return')
        # Default SSA definitions denote input parameters only.
        def repl(m):
            if m[1] not in names: raise Unsupported('GCC default definition')
            return m[1]
        s=re.sub(r'\b(\w+)_\d+\(D\)',repl,s)
        m=re.fullmatch(r'return (.+);',s)
        if m: g.output=g.val(m[1]); continue
        m=re.fullmatch(r'([\w.]+) = (.+);',s)
        if not m: raise Unsupported('GCC instruction: '+s[:100])
        lhs,rhs=m.groups(); base=re.sub(r'_\d+$','',lhs)
        if lhs not in declared and base not in declared and base not in names: raise Unsupported('GCC untyped SSA definition')
        p=re.fullmatch(r'(\S+) (r<<|r>>|<<|>>|[+*\-&|^]) (\S+)',rhs)
        g.bind(lhs,g.binary(GCC_OPS[p[2]],p[1],p[3]) if p else g.val(rhs))
    if blocks!=1: raise Unsupported('GCC no block')
    return g.finish()
