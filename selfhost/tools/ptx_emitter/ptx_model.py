"""Bounded instruction model with independently scheduled CUDA lanes. Not an assembler or GPU."""
import re,struct,random
from bisect import bisect_right
def f32(x): return struct.unpack('<f',struct.pack('<f',x))[0]
def integer(x,t):
    w=int(t[1:]); x=int(x)&((1<<w)-1)
    return x-(1<<w) if t[0]=='s' and x>>(w-1) else x

class BaseMemory:
    def __init__(self):self.data={};self.next=0x100000000
    def add(self,b):
        p=self.next;self.next+=((len(b)+4095)//4096+1)*4096;self.data[p]=bytearray(b);return p
    def locate(self,p,n):
        for base,b in self.data.items():
            if 0<=p-base<=len(b)-n:return b,p-base
        raise ValueError('out of bounds memory '+hex(p))
    def read(self,p,n):b,i=self.locate(p,n);return bytes(b[i:i+n])
    def write(self,p,v):b,i=self.locate(p,len(v));b[i:i+len(v)]=v


class Memory(BaseMemory):
    def __init__(self):super().__init__();self.bases=[]
    def add(self,b):
        p=super().add(b);self.bases.append(p);return p
    def locate(self,p,n):
        i=bisect_right(self.bases,p)-1
        if i>=0:
            base=self.bases[i];b=self.data[base]
            if 0<=p-base<=len(b)-n:return b,p-base
        raise ValueError('out of bounds memory '+hex(p))

def parse(text):
    funcs={};current=None;depth=0;constants={}
    for raw in text.splitlines():
        line=raw.strip()
        if line.startswith('.const '):
            m=re.fullmatch(r'\.const \.align (\d+) \.b8 (\w+)\[(\d+)\] = \{(.*)\};',line);assert m,line;constants[m[2]]=bytes(map(int,m[4].split(', ')));assert len(constants[m[2]])==int(m[3]);continue
        if line.startswith(('.visible .entry ','.func ')):
            name=re.search(r'(\w+)\($',line)[1];current={'args':[],'ops':[],'labels':{},'regs':set(),'floatregs':set(),'shared':{},'local':{},'constants':constants};funcs[name]=current;continue
        if current is None:continue
        if depth==0 and line.startswith('.param '):current['args'].append(re.search(r'arg\d+',line)[0]);continue
        if line=='{':depth+=1;continue
        if line=='}':
            depth-=1
            if depth==0:current=None
            continue
        if not depth or not line:continue
        if line.startswith('.reg '):
            r=line.rstrip(';').split()[-1];current['regs'].add(r)
            if '.f32 ' in line:current['floatregs'].add(r)
            continue
        if line.startswith(('.shared ','.local ')):
            m=re.fullmatch(r'\.(shared|local) \.align (\d+) \.b8 (\w+)\[(\d+)\];',line);assert m,line;current[m[1]][m[3]]=int(m[4]);continue
        if line.startswith('.param '):continue
        if line.endswith(':'):current['labels'][line[:-1]]=len(current['ops']);continue
        assert line.endswith(';'),line;current['ops'].append(line[:-1])
    return funcs

def bits(x):return struct.unpack('<I',struct.pack('<f',x))[0]
def fl(x):return struct.unpack('<f',struct.pack('<I',x&0xffffffff))[0]
def run(funcs,name,args,mem,block=0,nt=32,seed=1,quantum=1):
    rng=random.Random(seed);fn=funcs[name];shared={k:mem.add(bytes([0xcd])*n) for k,n in fn['shared'].items()};steps=[0];constant_addrs={k:mem.add(v) for k,v in fn['constants'].items()}
    def thread(n,params,lane,level=0):
        assert level<16;f=funcs[n];regs={};par=dict(zip(f['args'],params));assert len(params)==len(f['args']);pc=0;local={k:mem.add(bytes([0xca])*v) for k,v in f['local'].items()}
        special={'%tid.x':lane,'%ntid.x':nt,'%ctaid.x':block,'%nctaid.x':1,'%laneid':lane%32,'%tid.y':0,'%tid.z':0,'%ctaid.y':0,'%ctaid.z':0,'%ntid.y':1,'%ntid.z':1}
        def val(v):
            if v in constant_addrs:return constant_addrs[v]
            if v.startswith('%'):return special[v] if v in special else regs[v]
            if v.startswith('0f'):return fl(int(v[2:],16))
            return int(v,0)
        def put(r,v,t):
            assert r in f['regs'],r
            regs[r]=f32(v) if t=='f32' else bool(v) if t=='pred' else integer(v,t)
        while pc<len(f['ops']):
            line=f['ops'][pc];site=(n,pc);pc+=1;steps[0]+=1;assert steps[0]<50000000
            if line.startswith('@%p '):
                if not val('%p'):yield None;continue
                line=line[4:]
            code,_,oper=line.partition(' ');a=oper.split(', ') if oper else [];parts=code.split('.');op=parts[0];t=parts[-1]
            if op=='ret':return par.get('retval')
            if op=='bra':pc=f['labels'][a[0]]
            elif code.startswith('ld.param.'):put(a[0],par[a[1][1:-1]],t)
            elif code.startswith('st.param.'):par[a[0][1:-1]]=val(a[1])
            elif op=='call':
                m=re.fullmatch(r'(?:\((\w+)\), )?(\w+), \((.*?)\)',oper);assert m,oper
                result=yield from thread(m[2],[par[q] for q in m[3].split(', ') if q],lane,level+1)
                if m[1]:par[m[1]]=result
            elif code=='cvta.shared.u64':put(a[0],shared[a[1]],t)
            elif code=='cvta.local.u64':put(a[0],local[a[1]],t)
            elif code.startswith('cvta.to.global.'):put(a[0],val(a[1]),t)
            elif op in ('ld','st','atom'):
                w=int(t[1:])//8
                def load(addr):
                    b=mem.read(addr,w);return struct.unpack('<f',b)[0] if t=='f32' else int.from_bytes(b,'little')
                def store(addr,v):mem.write(addr,struct.pack('<f',v) if t=='f32' else (int(v)&((1<<(w*8))-1)).to_bytes(w,'little'))
                if op=='ld':put(a[0],load(val(a[1][1:-1])),t)
                elif op=='st':store(val(a[0][1:-1]),val(a[1]))
                else:
                    addr=val(a[1][1:-1]);old=load(addr);v=val(a[2]);new=old+v if parts[1]=='add' else old|v if parts[1]=='or' else v if parts[1]=='exch' else val(a[3]) if old==v else old
                    store(addr,new);put(a[0],old,t)
            elif op=='mov':
                v=val(a[1]);v=bits(v) if t=='b32' and isinstance(v,float) else v
                # Register declaration determines bitcast destination, including first writes.
                if t=='b32' and a[0] in f.get('floatregs',set()):regs[a[0]]=fl(v)
                else:put(a[0],v,t)
            elif op=='cvt':dst,src=parts[-2:];v=val(a[1]);put(a[0],v if src=='f32' else integer(v,src),dst)
            elif op=='setp':
                x,y=val(a[1]),val(a[2]);x,y=(x,y) if t=='f32' else (integer(x,t),integer(y,t));put(a[0],{'eq':x==y,'ne':x!=y,'neu':x!=y,'lt':x<y,'le':x<=y,'gt':x>y,'ge':x>=y}[parts[1]],'pred')
            elif op=='selp':put(a[0],val(a[1] if val(a[3]) else a[2]),t)
            elif code=='bar.sync':yield ('block',site,0,None,None)
            elif code=='bar.warp.sync':yield ('warp',site,val(a[0]),None,None)
            elif op=='membar':pass
            elif op=='activemask':put(a[0],(1<<min(32,nt-lane//32*32))-1,t) # converged cases only
            elif op=='vote':put(a[0],(yield ('vote',site,val(a[2]),val(a[1]),None)),t)
            elif op=='shfl':
                src=val(a[2]);src=src if parts[2]=='idx' else lane%32+src;src=src if src<32 else lane%32
                put(a[0],(yield ('shuffle',site,val(a[4]),val(a[1]),src)),t)
            elif op in ('popc','brev','clz','not','neg'):
                v=val(a[1]);w=int(t[1:]);u=int(v)&((1<<w)-1) if t!='f32' else v
                z={'popc':lambda:bin(u).count('1'),'brev':lambda:int(f'{u:0{w}b}'[::-1],2),'clz':lambda:w-u.bit_length(),'not':lambda:~u,'neg':lambda:-v}[op]();put(a[0],z,'u32' if op in ('popc','clz') else t)
            else:
                x,y=val(a[1]),val(a[2]);x,y=(x,y) if t=='f32' else (integer(x,t),integer(y,t))
                if op=='add':z=x+y
                elif op=='sub':z=x-y
                elif op=='mul':z=x*y
                elif op=='and':z=x&y
                elif op=='or':z=x|y
                elif op=='xor':z=x^y
                elif op=='shl':z=x<<y
                elif op=='shr':z=x>>y
                elif op in ('div','rem'):
                    q=x/y if t=='f32' else abs(x)//abs(y)*(-1 if (x<0)!=(y<0) else 1);z=q if op=='div' else x-q*y
                else:raise ValueError(line)
                put(a[0],z,t)
            yield None
        raise ValueError('missing ret')
    live={i:thread(name,args,i) for i in range(nt)};waiting={};ready=dict.fromkeys(live,None)
    while live:
        if ready:
            i=rng.choice(list(ready));v=ready.pop(i)
            try:
                event=live[i].send(v)
                for _ in range(quantum-1):
                    if event is not None:break
                    event=live[i].send(None)
            except StopIteration:del live[i];continue
            if event is None:ready[i]=None
            else:waiting[i]=event
            continue
        released=False
        for i,event in list(waiting.items()):
            kind,site,mask,_,_=event;base=i//32*32
            group=list(range(nt)) if kind=='block' else [base+j for j in range(32) if mask>>j&1]
            assert i in group
            if not all(j in waiting and waiting[j][:3]==event[:3] for j in group):continue
            values={j:waiting[j][3] for j in group};returns={j:None for j in group}
            if kind=='shuffle':returns={j:values[base+waiting[j][4]] for j in group}
            if kind=='vote':returns={j:sum(1<<(q-base) for q in group if values[q]) for j in group}
            for j in group:del waiting[j];ready[j]=returns[j]
            released=True;break
        if not released:raise ValueError('collective deadlock or invalid participation: '+str(waiting))
    return steps[0]
