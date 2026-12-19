 RegisterLiveness liveness;
 compute_register_liveness(rt, r, B, C, K, F, G, P, O, V, W,
     counts, args, edges, blocks, phi, rows, live, producer,
     blockoff, total, headers, operands, ms, errors, scanout, scanbuf, win64, &liveness);
 I *rcount = liveness.rcount;
 I *begin = liveness.begin;
 I *end = liveness.end;
 I *owner = liveness.owner;
 I *bank = liveness.bank;
 I *width = liveness.width;
 I *block = liveness.block;
 I *defpos = liveness.defpos;
 I *first = liveness.first;
 I *last = liveness.last;
 I *objsize = liveness.objsize;
 I *objowner = liveness.objowner;
 I *degrees = liveness.degrees;
 I *cursor = liveness.cursor;
 I *ptr = liveness.ptr;
 I *succ = liveness.succ;
 U *status = liveness.status;
 U *use = liveness.use;
 U *defs = liveness.defs;
 U *eu = liveness.eu;
 U *li = liveness.li;
 U *lo = liveness.lo;
 U *alt = liveness.alt;
