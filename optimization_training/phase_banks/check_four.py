"""Recheck migration accounting, graph contracts and trained checkpoint replay."""
import argparse,collections,hashlib,pathlib,unittest
import numpy as np,torch
from train_four import *
class Checks(unittest.TestCase):
    def test_shared_port(self):
        g=expression(['or',['shl',['v',0],['c',13]],['lshr',['v',0],['c',19]]],32)
        self.assertEqual(sum(n['op']=='input' for n in g['nodes']),1)
        self.assertEqual(sum(n['op']=='const' for n in g['nodes']),2)
    def test_operand_order(self):
        self.assertNotEqual(expression(['sub',['v',0],['c',1]],32),expression(['sub',['c',1],['v',0]],32))
    def test_branch(self):
        self.assertEqual(len({digest(branch(i)) for i in (0,1,None)}),3)
    def test_graph_bounds(self):
        with self.assertRaises(Deferred):Graph().finish(0)
    def test_width(self):
        self.assertNotEqual(digest(expression(['add',['v',0],['c',2]],32)),digest(expression(['add',['v',0],['c',2]],64)))
    def test_features(self):
        g=expression(['add',['v',0],['c',2]],32);self.assertTrue(np.array_equal(pack(g),pack(g)));self.assertEqual(pack(g).shape,(1024,))
    def test_accounting(self):
        b=self.root;total=0
        for ph in PHASES:
            d=b/'banks'/ph;orig=b/'banks/legacy/R12_catalogs'/ph;old=rows(orig/'training.jsonl');new=rows(d/'training.jsonl');hard=rows(b/'hard'/ph/'records.jsonl');seen=[x['provenance']['row'] for x in new]+[x['row_index'] for x in hard];self.assertEqual(sorted(seen),list(range(len(old))));total+=len(old)
            self.assertEqual(js(d/'bank.json')['entries'],js(orig/'bank.json')['entries']);self.assertTrue(all(x['record']==old[x['row_index']] for x in hard))
        self.assertEqual(total,810)
        self.assertEqual(sum(len(js(b/'banks'/ph/'bank.json')['entries']) for ph in PHASES),5415)
        self.assertEqual(len(rows(b/'banks/evidence.jsonl')),4320)
    def test_checkpoint_replay(self):
        for ph in PHASES:
            d=self.root/'banks'/ph;cat=js(d/'bank.json');report=js(d/'model_report.json');a=np.load(d/'training_features.npz');ids=a['selector_ids'].tolist();self.assertEqual(ids,cat['trained_selector_ids']);self.assertEqual(len(set(a['graph_sha256'])),len(a['graph_sha256']));self.assertTrue(set(ids)<=set(range(len(cat['entries']))));
            nets=[]
            for name,n in [('locator',1),('selector',len(ids))]:
                state=torch.load(d/(name+'.pt'),weights_only=True,map_location='cpu');self.assertEqual(state['phase'],ph);self.assertEqual(state['network'],name);self.assertFalse(state['production_ready']);net=model(n);net.load_state_dict(state['state_dict']);nets.append(net)
            x=torch.from_numpy(a['features']);y=a['positive'];target=np.unpackbits(a['selector_targets'],axis=1)[:,:len(ids)];hits=fp=0
            with torch.no_grad():
                for k in range(0,len(x),256):
                    p=(nets[0](x[k:k+256]).flatten()>0).numpy();s=nets[1](x[k:k+256]).argmax(1).numpy();yy=y[k:k+len(p)];hits+=int((p&yy&target[np.arange(k,k+len(p)),s].astype(bool)).sum());fp+=int((p&~yy).sum())
            self.assertEqual(hits,report['full_replay']['joint_hits']);self.assertEqual(fp,report['full_replay']['locator_false'])
    def test_positive_negative_disjoint(self):
        for ph in PHASES:
            d=self.root/'banks'/ph;pos={digest(x['graph']) for f in ('training.jsonl','historical_patterns.jsonl') for x in rows(d/f)};neg={digest(x['graph']) for x in rows(d/'negative_candidates.jsonl')};self.assertFalse(pos&neg)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--root',type=pathlib.Path,required=True);a=p.parse_args();Checks.root=a.root;torch.set_num_threads(4);unittest.main(argv=['check_four'],verbosity=2)
