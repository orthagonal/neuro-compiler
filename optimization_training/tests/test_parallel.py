import hashlib, pathlib, sqlite3, sys, tempfile, threading, unittest
from collections import Counter
from unittest.mock import patch
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
import parallel_worker as w
from extract import digest
from verify import solve
class Parallel(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup);p=pathlib.Path(self.tmp.name)
        w.proofs=p;w.db=sqlite3.connect(':memory:',isolation_level=None);self.addCleanup(w.db.close)
        w.db.execute('CREATE TABLE proofs(namespace,digest,answer,solver,PRIMARY KEY(namespace,digest))');w.ns='test';w.mutexes=[threading.Lock()];w.timeout=5000;w.stats=Counter()
        self.q='(set-logic QF_BV)\n(set-option :timeout 5000)\n(assert false)\n(check-sat)\n'
    def test_dedup(self):
        self.assertEqual(w.check(self.q)[0],'proved');self.assertEqual(w.check(self.q)[0],'proved');self.assertEqual((w.stats['solves'],w.stats['hits']),(1,1))
    def test_namespace(self):
        w.check(self.q);w.ns='new';w.check(self.q);self.assertEqual(w.stats['solves'],2)
    def test_unknown_not_cached(self):
        with patch.object(w,'solve',return_value=('unknown','fixture')):
            self.assertEqual(w.check(self.q)[0],'unknown');self.assertEqual(w.check(self.q)[0],'unknown')
        self.assertEqual(w.stats['solves'],2);self.assertEqual(w.db.execute('select count(*) from proofs').fetchone()[0],0)
    def test_tampered_proof(self):
        w.check(self.q);(w.proofs/(hashlib.sha256(self.q.encode()).hexdigest()+'.smt2')).write_text('bad')
        with self.assertRaisesRegex(ValueError,'integrity'):w.check(self.q)
    def test_span_hash(self):
        p=w.proofs/'t';p.write_bytes(b'x\ny\n');w.raw=w.proofs;w.raw_manifest={'t':hashlib.sha256(p.read_bytes()).hexdigest()};ev=dict(path='t',sha256=w.raw_manifest['t'],start_line=1,end_line=1,content_sha256=digest(['x']));self.assertEqual(w.span(w.raw,ev),['x']);ev['content_sha256']='bad'
        with self.assertRaisesRegex(ValueError,'content hash'):w.span(w.raw,ev)
    def test_timeout_control(self):
        self.assertEqual(solve(self.q,timeout_ms=1000)[0],'unsat')
        with self.assertRaises(ValueError):solve(self.q,timeout_ms=0)
