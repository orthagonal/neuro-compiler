import io,json,pathlib,tempfile,unittest
import sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))
from trace_extract import Miner, gcc_parts, llvm_parts, MARK, family
from jsonschema import ValidationError
class TraceTest(unittest.TestCase):
    def test_markers(self):
        for prefix in ('; ','# ',''):
            self.assertIsNotNone(MARK.match(prefix+'*** IR Dump After Pass ***:'))
    def test_bodies(self):
        self.assertEqual(gcc_parts([';; Function f (f, x)','int f ()','{','return 1;','}'],'gimple')[0],{'f':(1,5)})
        self.assertEqual(llvm_parts(['# Machine code for function f: IsSSA','  RET 0','# End machine code for function f.'],0,3,True)[0],{'f':(0,3)})
    def test_native_label_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/'trace';p.write_text('old\nnew\n');f=io.BytesIO();meta={'llvm':dict(compiler_version='test',target='x86_64',argv=[],source_sha256='x',preprocessed_sha256='y',object_sha256='z')};m=Miner(pathlib.Path(d),f,'test',meta);m.compare('llvm','mir','virtregrewriter','f',(p,['old','new'],0,1),(p,['old','new'],1,2),'paired_pass');r=json.loads(f.getvalue());self.assertEqual(r['family'],'register_allocation');r['labels']['native_bank_id']=1
            with self.assertRaises(ValidationError):m.v.validate(r)
    def test_unchanged(self):
        with tempfile.TemporaryDirectory() as d:
            p=pathlib.Path(d)/'trace';p.write_text('x\n');f=io.BytesIO();m=Miner(pathlib.Path(d),f,'test',{});x=(p,['x'],0,1);m.compare('llvm','mir','pass','f',x,x,'paired_pass');self.assertEqual(f.getvalue(),b'');self.assertEqual(m.c['llvm:unchanged'],1)
if __name__=='__main__': unittest.main()
