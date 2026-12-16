import unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from cfg_trace_verify import verify,Unsupported

def f(body):return ['unsigned int f (unsigned int x)','{',*body,'}']
class CFGTrace(unittest.TestCase):
    def test_dead(self):
        a=f(['if (1 != 0) goto <D.1>; else goto <D.2>;','<D.1>:','return x;','<D.2>:','switch (x) <default: <D.1>>']);b=f(['<bb 2> :','return x;']);self.assertEqual(verify(a,b)['source_unreachable'],1)
    def test_changed_return(self):
        with self.assertRaises(Unsupported):verify(f(['return x;']),f(['return 0;']))
    def test_reachable_unknown(self):
        a=f(['switch (x) <default: <D.1>>','<D.1>:','return x;']);
        with self.assertRaises(Unsupported):verify(a,a)
    def test_cycle(self):
        a=f(['<D.1>:','goto <D.1>;']);
        with self.assertRaises(Unsupported):verify(a,a)
    def test_branch(self):
        a=f(['if (x != 0) goto <D.1>; else goto <D.2>;','<D.1>:','return x;','<D.2>:','return 0;']);b=f(['if (x != 0)','goto <bb 2>; [INV]','else','goto <bb 3>; [INV]','<bb 2> :','return x;','<bb 3> :','return 0;']);self.assertEqual(verify(a,b)['matched_states'],3)
    def test_swapped(self):
        a=f(['if (x != 0) goto <D.1>; else goto <D.2>;','<D.1>:','return x;','<D.2>:','return 0;']);b=f(['if (x != 0) goto <D.2>; else goto <D.1>;','<D.1>:','return x;','<D.2>:','return 0;']);
        with self.assertRaises(Unsupported):verify(a,b)
    def test_changed_callee(self):
        with self.assertRaises(Unsupported):verify(f(['x = g (x);','return x;']),f(['x = h (x);','return x;']))
