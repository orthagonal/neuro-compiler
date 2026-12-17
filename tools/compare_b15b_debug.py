from pathlib import Path
import numpy as np
import torch

s = Path("runs/g4b15b_native_debug2.txt").read_text()
a = s.index("G4B15B debug x") + len("G4B15B debug x")
b = s.index("\n", a)
native = np.array([float(x) for x in s[a:b].strip().rstrip(",").split(",") if x], dtype=np.float32)
f = sorted(Path("runs/python_n15_compare").glob("stage_n15_*"))[0]
d = torch.load(f, map_location="cuda:0", weights_only=False)
h, o, count = d["headers"], d["operands"], d["count"]
j = torch.arange(h.shape[1], device=h.device)
broad = (j + 6 < count[:, None]) & (h[..., 0] == 47)
ix = torch.where(broad, j, h.shape[1]).topk(4096, dim=1, largest=False, sorted=True).values
kk = (ix[0] == 78).nonzero()[0]
bi = torch.arange(1, device=h.device)[:, None, None]
jj = (ix[..., None] + torch.arange(7, device=h.device)).clamp_max(h.shape[1] - 1)
hh, oo = h[bi, jj], o[bi, jj]
from windows_target.g4b15b_model import graph, load
cat, edges, mask = graph(hh, oo, torch.ones(hh.shape[:-1], dtype=torch.bool, device="cuda:0"))
kidx = int(kk.item())
edge_check = torch.zeros_like(edges)
for ii in range(7):
    for jj2 in range(7):
        for q in range(3):
            edge_check[0, kidx, ii, jj2, q] = bool(oo[0, kidx, ii, q, 1] == hh[0, kidx, jj2, 11] and oo[0, kidx, ii, q, 0] == 1)
        edge_check[0, kidx, ii, jj2, 3] = bool((hh[0, kidx, ii, 4:6] == hh[0, kidx, jj2, 4:6]).all())
        edge_check[0, kidx, ii, jj2, 4] = bool(hh[0, kidx, ii, 2] == hh[0, kidx, jj2, 2])
        edge_check[0, kidx, ii, jj2, 5] = bool(hh[0, kidx, ii, 11] == hh[0, kidx, jj2, 11] and hh[0, kidx, ii, 11] >= 0)
print("edge difference", int((edge_check[0, kidx] != edges[0, kidx]).sum()))
m = load("cuda:0")
pos = m.pos(torch.arange(7, device="cuda:0")).expand(cat.shape[:-1] + (5,))
emb = torch.cat((m.op(cat[..., 0]), m.width(cat[..., 1]), m.kind(cat[..., 2:5]).flatten(-2), m.literal(cat[..., 5:8]).flatten(-2), cat[..., 8:12].float(), pos), -1)
z = torch.nn.functional.gelu(m.enc(emb))
states = []
for mm, uu in zip(m.msg, m.update):
    ss = z.unsqueeze(-3).expand(z.shape[:-2] + (7, 7, 48))
    qq = torch.nn.functional.gelu(mm(torch.cat((ss, edges.float()), -1)))
    qq = (qq * mask[..., None, :, None]).sum(-2) / mask.sum(-1).clamp_min(1)[..., None, None]
    z = uu(torch.cat((z, qq), -1)) * mask[..., None]
    states.append(z[0, kk].squeeze(0).detach().cpu().numpy())
pool = z.sum(-2) / mask.sum(-1).clamp_min(1)[..., None]
q = torch.nn.functional.gelu(m.head[0](torch.cat((z, pool[..., None, :].expand_as(z)), -1)))
logits = m.head[2](q)[0, kk].squeeze(0).detach().cpu().numpy()
n = native[:658].reshape(7, 94)
checks = [(n[:, :46], emb[0, kk].squeeze(0).detach().cpu().numpy(), "embedding"), (n[:, 46:], torch.nn.functional.gelu(m.enc(emb))[0, kk].squeeze(0).detach().cpu().numpy(), "encoder"), (native[658:994].reshape(7, 48), states[0], "message0"), (native[994:1330].reshape(7, 48), states[1], "message1"), (native[1330:].reshape(7, 28), logits, "logits")]
for left, right, name in checks:
    diff = np.abs(left - right)
    at = np.unravel_index(np.argmax(diff), diff.shape)
    print(name, "max", float(diff.max()), "different", int((diff > 1e-4).sum()), "at", at, float(left[at]), float(right[at]))
