import copy,pathlib,tempfile,unittest
import sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from mine import llvm_defs,gcc_defs,expand,graph_pair,operand,binary,counterexample,candidates
from match import match,scan
from extract import digest
from verify import verify
class TestMiner(unittest.TestCase):
    def test_extract_and_match(self):
        a=['%a = shl i32 %x, 3','%b = and i32 %a, -8','ret i32 %b'];b=['%a = shl i32 %x, 3','ret i32 %a']
        ar=llvm_defs(a);br=llvm_defs(b);x=expand(ar['return'][1],ar,2,5);y=expand(br['return'][1],br,1,5)
        g,h,ports=graph_pair(x,y);self.assertEqual(ports,['%x']);self.assertFalse(counterexample(x,y))
        with tempfile.TemporaryDirectory() as d:
            proof=verify(g,h,pathlib.Path(d));self.assertEqual(proof['status'],'proved');row={'before':g,'after':h,'candidate_id':digest({'contract':'pure-total-bv-v1','before':g,'after':h}),'verification':proof};self.assertEqual(len(list(scan(g,[row]))),1);self.assertEqual(len(list(scan(h,[row]))),0)
            bad=copy.deepcopy(row);bad['candidate_id']='fake';self.assertRaises(ValueError,lambda:list(scan(g,[bad])))
    def test_rejections(self):
        self.assertEqual(llvm_defs(['%a = add nsw i32 %x, 1','%b = shl i32 %x, 32','%c = and i32 poison, 1']),{})
        self.assertEqual(gcc_defs(['int f(int x)','{','<bb 2> :','x_2 = x_1(D) + 1;','}'],{'unsigned int':32}),{})
        a=binary('add',32,operand(32,'%x'),operand(32,'1'));b=operand(32,'%x');self.assertTrue(counterexample(a,b))
        self.assertRaises(ValueError,graph_pair,a,operand(32,'%y'))
    def test_dedup_variable_names(self):
        a,b=operand(32,'%a'),operand(32,'%b');z=operand(32,'0')
        self.assertEqual(graph_pair(binary('add',32,a,z),a)[:2],graph_pair(binary('add',32,b,z),b)[:2])
    def test_literal_generalization(self):
        from generalize import abstract,eligible
        a=operand(32,'%x');c=operand(32,'123');x=binary('and',32,binary('and',32,a,c),c);y=binary('and',32,a,c);g,h,_=graph_pair(x,y)
        self.assertEqual(eligible(g,h),[123]);u,v=abstract(g,[123]),abstract(h,[123]);self.assertEqual(len(u['inputs']),2)
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(verify(u,v,pathlib.Path(d))['status'],'proved')
            z=operand(32,'0');g,h,_=graph_pair(binary('add',32,a,z),a);self.assertEqual(verify(abstract(g,[0]),abstract(h,[0]),pathlib.Path(d))['status'],'disproved')
    def test_zero_one_not_ports(self):
        a=operand(32,'%x');z=operand(32,'0');g,h,_=graph_pair(binary('add',32,a,z),a)
        self.assertTrue(any(n['op']=='const' and n['attrs']['value']=='0' for n in g['nodes']))
        from generalize import abstract
        a=operand(32,'%x');b=operand(32,'1');g,h,_=graph_pair(binary('add',32,a,b),a)
        self.assertTrue(any(n['op']=='const' and n['attrs']['value']=='1' for n in abstract(g,[])['nodes']))
    def test_phase_structural(self):
        from phase_candidates import normalize_pair,direct_calls
        a,b=normalize_pair(['16B %4:gr32 = COPY $eax'],['%4:gr32 = COPY $eax'],'mir');self.assertEqual(a,b)
        a,b=normalize_pair(['%4:gr32 = COPY $eax'],['%4:gr32 = COPY $edx'],'mir');self.assertNotEqual(a,b)
        self.assertEqual(direct_calls(['%1 = call i32 @foo(i32 %0)'],'llvm_ir')['foo'],1)
    def test_gcc(self):
        a=['unsigned int f (unsigned int x)','{','unsigned int _1;','<bb 2> :','_1 = x_1(D) & 255;','return _1;','}'];r=gcc_defs(a,{'unsigned int':32});self.assertIn('_1',r);self.assertIn('return',r)
if __name__=='__main__':unittest.main()
