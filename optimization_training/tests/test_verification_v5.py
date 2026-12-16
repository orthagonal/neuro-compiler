import sys,pathlib,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from semantic import Unsupported,prove
from loop_semantic import induction,bounded
from machine_semantic import prove_mir_cfg
from test_semantic import ir

def loop(step='add i32 %v, 1',bound='3',arg='i32 %x'):
    return ir(f'''br label %h
h:
%i = phi i32 [ 0, %0 ], [ %next, %b ]
%v = phi i32 [ %x, %0 ], [ %update, %b ]
%q = icmp ult i32 %i, {bound}
br i1 %q, label %b, label %e
b:
%update = {step}
%next = add i32 %i, 1
br label %h
e:
ret i32 %v''',arg)

def machine(*lines):return ['# Machine code for function f: TracksLiveness',*lines,'# End machine code for function f.']
def branch(reg='$edi',no='$eax = MOV32ri 20',yes='$eax = MOV32ri 10'):
    return machine('bb.0:',f'TEST32rr {reg}, {reg}, implicit-def $eflags','JCC_1 %bb.2, 4, implicit $eflags','JMP_1 %bb.1','bb.1:',no,'JMP_1 %bb.3','bb.2:',yes,'bb.3:','RET 0, $eax')
def mcheck(a,b,signature=None,target='x86_64-linux-gnu',bridge=False):
    q,_,_,d,_=prove_mir_cfg(a,b,signature or ir('ret i32 %x'),bridge,target);assert prove(d)[2]=='sat';return prove(q)[0]
class V5(unittest.TestCase):
    def test_induction_unbounded(self):
        a=loop(bound='%n',arg='i32 %x, i32 %n');b=loop('sub i32 %v, -1',bound='%n',arg='i32 %x, i32 %n');q,d=induction(a,b);self.assertEqual(prove(q)[0],'proved');self.assertEqual(prove(d)[2],'sat')
    def test_induction_wrong_update(self):
        self.assertEqual(prove(induction(loop(),loop('add i32 %v, 2'))[0])[0],'disproved')
    def test_induction_wrong_guard(self):
        self.assertEqual(prove(induction(loop(),loop(bound='4'))[0])[0],'disproved')
    def test_finite_unroll(self):
        q,d,cut=bounded(loop(),ir('%r = add i32 %x, 3\nret i32 %r'));self.assertEqual(prove(cut)[0],'proved');self.assertEqual(prove(q)[0],'proved');self.assertEqual(prove(d)[2],'sat')
    def test_finite_wrong(self):
        q,d,cut=bounded(loop(),ir('%r = add i32 %x, 4\nret i32 %r'));self.assertEqual(prove(cut)[0],'proved');self.assertEqual(prove(q)[0],'disproved')
    def test_cutoff_reachable(self):
        a=loop(bound='%n',arg='i32 %x, i32 %n');self.assertEqual(prove(bounded(a,a)[2])[0],'disproved')
    def test_induction_nondominating(self):
        a=loop().copy();a[a.index('ret i32 %v')]='ret i32 %update'
        with self.assertRaises(Unsupported):induction(a,a)
    def test_cfg_equivalent(self):
        a=branch();b=machine('bb.0:','CMP32ri $edi, 0, implicit-def $eflags','JCC_1 %bb.2, 5, implicit $eflags','bb.1:','$eax = MOV32ri 10','JMP_1 %bb.3','bb.2:','$eax = MOV32ri 20','bb.3:','RET 0, $eax');self.assertEqual(mcheck(a,b),'proved')
    def test_cfg_wrong_branch(self):self.assertEqual(mcheck(branch(),branch(yes='$eax = MOV32ri 11')),'disproved')
    def test_cfg_phi(self):
        a=machine('bb.0:','TEST32rr $edi, $edi, implicit-def $eflags','JCC_1 %bb.2, 4, implicit $eflags','bb.1:','%1:gr32 = MOV32ri 20','JMP_1 %bb.3','bb.2:','%2:gr32 = MOV32ri 10','bb.3:','%3:gr32 = PHI %1:gr32, %bb.1, %2:gr32, %bb.2','$eax = COPY %3:gr32','RET 0, $eax');self.assertEqual(mcheck(a,branch()),'proved')
    def test_wrong_clobber(self):
        a=branch();b=branch(no='$eax = COPY $edi');self.assertEqual(mcheck(a,b),'disproved')
    def test_unknown_flags(self):
        a=machine('bb.0:','JCC_1 %bb.2, 4, implicit $eflags','bb.1:','$eax = MOV32ri 20','RET 0, $eax','bb.2:','$eax = MOV32ri 10','RET 0, $eax')
        with self.assertRaises(Unsupported):mcheck(a,branch())
    def test_cycle_unknown(self):
        with self.assertRaises(Unsupported):mcheck(machine('bb.0:','JMP_1 %bb.0'),branch())
    def test_spill_cross_block(self):
        a=machine('Frame Objects:','fi#0: size=4, align=4, spill slot','bb.0:','MOV32mr fi#0, 1, $noreg, 0, $noreg, $edi','JMP_1 %bb.1','bb.1:','$eax = MOV32rm fi#0, 1, $noreg, 0, $noreg','RET 0, $eax');b=machine('bb.0:','$eax = COPY $edi','RET 0, $eax');self.assertEqual(mcheck(a,b),'proved')
    def test_spill_bounds(self):
        a=machine('Frame Objects:','fi#0: size=4, align=4','bb.0:','MOV32mr fi#0, 1, $noreg, 1, $noreg, $edi','$eax = COPY $edi','RET 0, $eax');
        with self.assertRaises(Unsupported):mcheck(a,a)
    def test_spill_uninitialized(self):
        a=machine('Frame Objects:','fi#0: size=4, align=4','bb.0:','$eax = MOV32rm fi#0, 1, $noreg, 0, $noreg','RET 0, $eax')
        with self.assertRaises(Unsupported):mcheck(a,a)
    def test_spill_alias_bad(self):
        a=machine('Frame Objects:','fi#0: size=4, align=4','bb.0:','MOV32mr fi#0, 1, $noreg, 0, $noreg, $edi','MOV32mr fi#0, 1, $noreg, 0, $noreg, $esi','$eax = MOV32rm fi#0, 1, $noreg, 0, $noreg','RET 0, $eax');b=machine('bb.0:','$eax = COPY $edi','RET 0, $eax');self.assertEqual(mcheck(a,b,ir('ret i32 %x','i32 %x, i32 %y')),'disproved')
    def test_win64(self):
        a=machine('bb.0:','$eax = COPY $ecx','RET 0, $eax');self.assertEqual(mcheck(a,a,ir('ret i32 %x'),'x86_64-pc-windows-msvc',True),'proved')
    def test_win64_nonvolatile(self):
        a=machine('bb.0:','$esi = COPY $ecx','$eax = COPY $esi','RET 0, $eax')
        with self.assertRaises(Unsupported):mcheck(a,a,target='x86_64-pc-windows-msvc')
    def test_vector_copy_coalescing(self):
        a=machine('bb.0:','%0:vr128 = MOVUPSrm $rsi, 1, $noreg, 0, $noreg','MOVUPSmr $rdi, 1, $noreg, 0, $noreg, %0:vr128','RET 0');b=machine('bb.0:','$xmm0 = MOVUPSrm $rsi, 1, $noreg, 0, $noreg','MOVUPSmr $rdi, 1, $noreg, 0, $noreg, $xmm0','RET 0');f=ir('ret void','ptr %p, ptr %q','void');self.assertEqual(mcheck(a,b,f),'proved')
    def test_vector_wrong_offset(self):
        a=machine('bb.0:','$xmm0 = MOVUPSrm $rsi, 1, $noreg, 0, $noreg','MOVUPSmr $rdi, 1, $noreg, 0, $noreg, $xmm0','RET 0');b=[s.replace('MOVUPSmr $rdi, 1, $noreg, 0,','MOVUPSmr $rdi, 1, $noreg, 16,') for s in a];self.assertEqual(mcheck(a,b,ir('ret void','ptr %p, ptr %q','void')),'disproved')
    def test_scheduling_alias(self):
        a=machine('bb.0:','%0:gr32 = MOV32rm $rdi, 1, $noreg, 0, $noreg','MOV32mr $rsi, 1, $noreg, 0, $noreg, $edx','$eax = COPY %0:gr32','RET 0, $eax');b=a.copy();b[2],b[3]=b[3],b[2];self.assertEqual(mcheck(a,b,ir('ret i32 0','ptr %p, ptr %q, i32 %v')),'disproved')
    def test_rtl_copy(self):
        from rtl_semantic import prove_rtl
        a=['(note 1 0 2 2 [bb 2] NOTE_INSN_BASIC_BLOCK)','(insn 2 1 3 2 (set (reg:SI 98) (reg:SI 5 di)) (nil))','(insn 3 2 4 2 (set (reg:SI 0 ax) (reg:SI 98)) (nil))','(insn 4 3 0 2 (use (reg:SI 0 ax)) (nil))'];b=[a[0],'(insn 3 1 4 2 (set (reg:SI 0 ax) (reg:SI 5 di)) (nil))',a[3]];q,ac,bc,d=prove_rtl(a,b,ir('ret i32 %x'),'x86_64-linux-gnu');self.assertEqual((ac,bc,prove(q)[0],prove(d)[2]),(2,1,'proved','sat'));b[1]=b[1].replace('(reg:SI 5 di)','(const_int 1)');self.assertEqual(prove(prove_rtl(a,b,ir('ret i32 %x'),'x86_64-linux-gnu')[0])[0],'disproved')
    def test_rtl_effect_rejected(self):
        from rtl_semantic import prove_rtl
        a=['(note 1 0 2 2 [bb 2] NOTE_INSN_BASIC_BLOCK)','(insn 2 1 0 2 (parallel [(set (reg:SI 0 ax) (const_int 1)) (clobber (reg:CC 17 flags))]) (nil))'];
        with self.assertRaises(Unsupported):prove_rtl(a,a,ir('ret i32 %x'),'x86_64-linux-gnu')
if __name__=='__main__':unittest.main()
