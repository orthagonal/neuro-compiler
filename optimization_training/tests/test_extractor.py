import copy, json, pathlib, shutil, subprocess, sys, tempfile, unittest
import sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from graphs import Graph, Unsupported, llvm_graph, gcc_graph
from verify import verify
from jsonschema import Draft202012Validator
ROOT=pathlib.Path(__file__).resolve().parents[1]
class Test(unittest.TestCase):
    def test_equivalence_and_negative(self):
        a=Graph(32,['x']); a.output=a.binary('add','x','0')
        b=Graph(32,['x']); b.output=b.val('x')
        c=Graph(32,['x']); c.output=c.binary('add','x','1')
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(verify(a.finish(),b.finish(),pathlib.Path(d))['status'],'proved')
            self.assertEqual(verify(a.finish(),c.finish(),pathlib.Path(d))['status'],'disproved')
    def test_unsupported(self):
        for body in ['%2 = add nsw i32 %0, 1','%2 = shl i32 %0, 32','%2 = shl i32 %0, %0','%2 = load i32, ptr null','%2 = add i32 %0, 1, !range !1']:
            with self.assertRaises(Unsupported): llvm_graph('define i32 @f(i32 %0) {\n'+body+'\nret i32 %2\n}')
        with self.assertRaises(Unsupported): gcc_graph('int f (int x)\n{\n<bb 2> :\nreturn x_1(D);\n}')
    @unittest.skipUnless(shutil.which('gcc') and shutil.which('clang'),'teacher executables unavailable')
    def test_capture(self):
        with tempfile.TemporaryDirectory() as d:
            out=pathlib.Path(d)/'run'; subprocess.run([sys.executable,str(ROOT/'extract.py'),str(ROOT/'examples/scalar.c'),'--project','test','--out',str(out)],check=True,capture_output=True)
            rows=[json.loads(l) for l in (out/'verified.jsonl').read_text().splitlines()]; self.assertEqual({r['provenance']['teacher'] for r in rows},{'gcc','llvm'})
            validator=Draft202012Validator(json.loads((ROOT/'schema/training-v1.schema.json').read_text()))
            for r in rows:
                validator.validate(r); self.assertIsNone(r['bank']['native_bank_id']); self.assertIsNone(r['labels']['locator']); self.assertIsNone(r['objective']['runtime_ns'])
                for side in ('before_evidence','after_evidence'):
                    ev=r['provenance'][side]; lines=(out/ev['path']).read_text(errors='replace').splitlines(); self.assertTrue(1<=ev['start_line']<=ev['end_line']<=len(lines)); self.assertIn(r['provenance']['symbol'],'\n'.join(lines[ev['start_line']-1:ev['end_line']]))
            bad=copy.deepcopy(rows[0]); bad['labels']['state']='native_aligned'; self.assertFalse(validator.is_valid(bad))
if __name__=='__main__': unittest.main()
