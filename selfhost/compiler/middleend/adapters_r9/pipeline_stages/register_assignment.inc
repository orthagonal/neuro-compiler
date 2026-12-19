 RegisterAssignments assignments;
 assign_registers(rt, s, r, asset, win64, passes, B, O, V, K, W, F,
     counts, headers, operands, total, rows, args, phi, live, producer, ms, status,
     begin, end, owner, bank, width, block, first, last, objsize, objowner, li, lo, use, defs, eu,
     keys, sorted, perm, tmp, ptmp, gather, scanout, scanbuf, &assignments);
 I *calls = assignments.calls;
 I *home = assignments.home;
 I *endkeys = assignments.endkeys;
 I *candidate = assignments.candidate;
 I *cross = assignments.cross;
 I *existing = assignments.existing;
 I *prefix = assignments.prefix;
 I *suffix = assignments.suffix;
