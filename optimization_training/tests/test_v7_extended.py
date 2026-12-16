import sys,pathlib,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
from semantic import prove_pair,prove,Unsupported
from test_semantic import ir
class V7Extended(unittest.TestCase):
    def status(self,a,b):
        q,f,_,d=prove_pair(a,b,extended=True);self.assertEqual(prove(d)[2],'sat');self.assertTrue(any(x.startswith('conditional_') for x in f));return prove(q)[0]
    def test_gep_scaled(self):
        a=ir('%q = getelementptr inbounds i32, ptr %p, i64 1\n%v = load i32, ptr %q, align 1\nret i32 %v','ptr %p')
        b=ir('%q = getelementptr inbounds i8, ptr %p, i64 4\n%v = load i32, ptr %q, align 1\nret i32 %v','ptr %p')
        self.assertEqual(self.status(a,b),'proved');self.assertEqual(self.status(a,[x.replace('i64 4','i64 5') for x in b]),'disproved')
    def test_gep_negative_index(self):
        a=ir('%q = getelementptr i8, ptr %p, i32 -1\nret ptr %q','ptr %p',ret='ptr');b=ir('%q = getelementptr i8, ptr %p, i64 -1\nret ptr %q','ptr %p',ret='ptr');self.assertEqual(self.status(a,b),'proved')
    def test_gep_private_rejected(self):
        a=ir('%p = alloca i32, align 4\n%q = getelementptr i32, ptr %p, i64 0\nret i32 0');b=ir('ret i32 0');self.assertRaises(Unsupported,prove_pair,a,b,extended=True)
    def test_trunc_strengthening(self):
        a=ir('%v = trunc i64 %x to i32\nret i32 %v','i64 %x');b=ir('%v = trunc nuw i64 %x to i32\nret i32 %v','i64 %x');self.assertEqual(self.status(a,b),'disproved');self.assertEqual(self.status(b,a),'proved')
    def test_trunc_domain(self):
        a=ir('%x = zext i32 %v to i64\n%q = trunc nuw i64 %x to i32\nret i32 %q','i32 %v');b=ir('ret i32 %v','i32 %v');self.assertEqual(self.status(a,b),'proved')
