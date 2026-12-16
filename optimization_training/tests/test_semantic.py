import sys,pathlib,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from semantic import prove_pair,prove,parse,Unsupported
from gcc_semantic import prove_gcc
from machine_semantic import prove_mir

def ir(body,args='i32 %x',ret='i32',name='f',prefix=''):
    return (f'define {prefix}{ret} @{name}({args}) {{\n'+body.strip()+'\n}').splitlines()
def check(a,b,ca=None,cb=None):
    q,_,_,d=prove_pair(a,b,ca,cb);assert prove(d)[2]=='sat';return prove(q)[0]
def mir(*lines):return ['# Machine code for function f: IsSSA','bb.0:',*lines,'# End machine code for function f.']
def mcheck(a,b,signature,bridge=False):
    q,_,_,d=prove_mir(a,b,signature,bridge);assert prove(d)[2]=='sat';return prove(q)[0]
class SemanticTests(unittest.TestCase):
    def test_stack_forward(self):
        a=ir('%p = alloca i32, align 4\nstore i32 %x, ptr %p, align 4\n%v = load i32, ptr %p, align 4\nret i32 %v');self.assertEqual(check(a,ir('ret i32 %x')),'proved')
    def test_stack_bad(self):
        a=ir('%p = alloca i32, align 4\nstore i32 %x, ptr %p, align 4\n%v = load i32, ptr %p, align 4\nret i32 %v');self.assertEqual(check(a,ir('ret i32 1')),'disproved')
    def test_uninit(self):
        with self.assertRaises(Unsupported):check(ir('%p = alloca i32, align 4\n%v = load i32, ptr %p, align 4\nret i32 %v'),ir('ret i32 %x'))
    def test_cfg_phi(self):
        a=ir('''%q = icmp eq i32 %x, 0
br i1 %q, label %yes, label %no
yes:
br label %end
no:
br label %end
end:
%v = phi i32 [ 10, %yes ], [ 20, %no ]
ret i32 %v''');b=ir('%q = icmp eq i32 %x, 0\n%v = select i1 %q, i32 10, i32 20\nret i32 %v');self.assertEqual(check(a,b),'proved');self.assertEqual(check(a,ir('ret i32 10')),'disproved')
    def test_phi_parallel(self):
        a=ir('br label %a\na:\n%v = phi i32 [ %x, %0 ]\nret i32 %v');self.assertEqual(check(a,ir('ret i32 %x')),'proved')
    def test_loop_unknown(self):
        with self.assertRaisesRegex(Unsupported,'loop'):check(ir('br label %a\na:\nbr label %a'),ir('ret i32 %x'))
    def test_poison_flags_unknown(self):
        with self.assertRaises(Unsupported):check(ir('%v = add nsw i32 %x, 1\nret i32 %v'),ir('ret i32 %x'))
    def test_variable_shift_unknown(self):
        with self.assertRaises(Unsupported):check(ir('%v = shl i32 %x, %x\nret i32 %v'),ir('ret i32 %x'))
    def test_alias_counterexample(self):
        args='ptr %p, ptr %q';a=ir('store i32 1, ptr %p, align 1\nstore i32 2, ptr %q, align 1\n%v = load i32, ptr %p, align 1\nret i32 %v',args);b=ir('store i32 1, ptr %p, align 1\nstore i32 2, ptr %q, align 1\nret i32 1',args);self.assertEqual(check(a,b),'disproved')
    def test_external_store_forward(self):
        a=ir('store i32 9, ptr %p, align 1\n%v = load i32, ptr %p, align 1\nret i32 %v','ptr %p');b=ir('store i32 9, ptr %p, align 1\nret i32 9','ptr %p');self.assertEqual(check(a,b),'proved')
    def test_invalid_speculation(self):
        a=ir('ret i32 0','ptr %p');b=ir('%v = load i32, ptr %p, align 1\nret i32 0','ptr %p');self.assertEqual(check(a,b),'disproved')
    def test_alignment_strengthening(self):
        a=ir('%v = load i32, ptr %p, align 1\nret i32 %v','ptr %p');b=ir('%v = load i32, ptr %p, align 4\nret i32 %v','ptr %p');self.assertEqual(check(a,b),'disproved')
    def test_dropped_store(self):
        a=ir('store i32 9, ptr %p, align 1\nret i32 0','ptr %p');self.assertEqual(check(a,ir('ret i32 0','ptr %p')),'disproved')
    def test_inline(self):
        callee=parse(ir('%v = add i32 %x, 1\nret i32 %v',name='g',prefix='internal '));a=ir('%v = call i32 @g(i32 %x)\nret i32 %v');b=ir('%v = add i32 %x, 1\nret i32 %v');self.assertEqual(check(a,b,{'g':callee},{}),'proved');self.assertEqual(check(a,ir('ret i32 %x'),{'g':callee},{}),'disproved')
    def test_call_unknown(self):
        with self.assertRaises(Unsupported):check(ir('%v = call i32 @g(i32 %x)\nret i32 %v'),ir('ret i32 %x'))
    def test_escape(self):
        with self.assertRaises(Unsupported):check(ir('%p = alloca i32, align 4\nret ptr %p',ret='ptr'),ir('ret ptr null',ret='ptr'))
    def test_bswap_machine_bridge(self):
        a=ir('%v = call i32 @llvm.bswap.i32(i32 %x)\nret i32 %v');b=mir('%0:gr32 = COPY $edi','%1:gr32 = BSWAP32r %0:gr32(tied-def 0)','$eax = COPY %1:gr32','RET 0, $eax');self.assertEqual(mcheck(a,b,a,True),'proved')
    def test_register_clobber(self):
        f=ir('ret i32 %x',args='i32 %x, i32 %y');a=mir('%0:gr32 = COPY $edi','%1:gr32 = COPY $esi','$eax = ADD32rr %0:gr32, %1:gr32, implicit-def dead $eflags','RET 0, $eax');b=mir('$edi = COPY $esi','$eax = ADD32rr $edi, $esi, implicit-def dead $eflags','RET 0, $eax');self.assertEqual(mcheck(a,b,f),'disproved')
    def test_schedule_independent(self):
        f=ir('ret i32 %x',args='i32 %x, i32 %y');a=mir('%0:gr32 = COPY $edi','%1:gr32 = COPY $esi','$eax = ADD32rr %0:gr32, %1:gr32, implicit-def dead $eflags','RET 0, $eax');b=mir('%1:gr32 = COPY $esi','%0:gr32 = COPY $edi','$eax = ADD32rr %0:gr32, %1:gr32, implicit-def dead $eflags','RET 0, $eax');self.assertEqual(mcheck(a,b,f),'proved')
    def test_machine_memory(self):
        a=ir('%v = load i32, ptr %p, align 1\nret i32 %v','ptr %p');b=mir('%0:gr64 = COPY $rdi','$eax = MOV32rm %0:gr64, 1, $noreg, 0, $noreg','RET 0, $eax');self.assertEqual(mcheck(a,b,a,True),'proved');c=mir('%0:gr64 = COPY $rdi','$eax = MOV32rm %0:gr64, 1, $noreg, 4, $noreg','RET 0, $eax');self.assertEqual(mcheck(a,c,a,True),'disproved')
    def test_callee_saved_reject(self):
        f=ir('ret i32 %x');a=mir('$eax = COPY $edi','RET 0, $eax');b=mir('$ebx = COPY $edi','$eax = COPY $ebx','RET 0, $eax');
        with self.assertRaises(Unsupported):mcheck(a,b,f)
    def test_gcc_copy(self):
        a=['unsigned int f (unsigned int x)','{','unsigned int _1;','_1 = x_2(D) + 3;','return _1;','}'];b=['unsigned int f (unsigned int x)','{','unsigned int _1;','_1 = x_2(D) + 3;','goto <bb 2>;','<bb 2> :','return _1;','}'];q,_,_,d=prove_gcc(a,b,{'unsigned int':32});self.assertEqual(prove(q)[0],'proved');b[-4]='_1 = x_2(D) + 4;' # remove jump, retain label
        q,_,_,_=prove_gcc(a,b,{'unsigned int':32});self.assertEqual(prove(q)[0],'disproved')
if __name__=='__main__':unittest.main()
