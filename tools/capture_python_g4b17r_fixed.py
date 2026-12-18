"""Diagnostic-only capture of the historical Python fixed route.

The compiler remains CUDA-resident; copies happen only after allocator/backend
completion and are never consumed by compilation.
"""
from pathlib import Path
import atexit
import os
import sys
import time

import torch

OUT = Path(os.environ["NCC_PY_CAPTURE_DIR"])
OUT.mkdir(parents=True, exist_ok=True)
_original_bind = None
_sequence = 0
_pending = []


def _cpu(value):
    if torch.is_tensor(value):
        return value.detach().cpu().clone()
    if isinstance(value, dict):
        return {k: _cpu(v) for k, v in value.items()}
    return value


def _device_snapshot(value):
    if torch.is_tensor(value):
        return value.clone()
    if isinstance(value, dict):
        return {k: _device_snapshot(v) for k, v in value.items()}
    return value


def _write(kind, value):
    if os.environ.get("NCC_PY_ONLY_R9") and not kind.startswith("r9_"):
        return
    if os.environ.get("NCC_PY_TRANSACTIONS_ONLY") and kind not in ("reuse_transaction", "phi_transaction"):
        return
    torch.save(_cpu(value), OUT / f"{kind}_{time.time_ns()}.pt")


def _flush():
    if not _pending:
        return
    torch.cuda.synchronize()
    for kind, value in _pending:
        _write(kind, value)
    _pending.clear()


atexit.register(_flush)


def _bind(pipe, net, program):
    global _original_bind, _sequence
    _original_bind(pipe, net, program)
    regalloc = pipe.previous.regalloc
    backend = pipe.native
    isel = pipe.previous.isel
    old_isel_run = isel.run
    old_regalloc_run = regalloc.run
    old_backend_run = backend.run

    def isel_run():
        result = old_isel_run()
        _pending.append((f"isel_{_sequence}", {
            "ssa": {
                "rows": isel.packet.rows,
                "args": isel.packet.args,
                "live": isel.packet.live,
                "counts": isel.packet.counts,
            },
            "mir": {k: isel.output[k] for k in ("headers", "operands", "count", "status")},
        }))
        return result

    isel.run = isel_run

    def regalloc_run():
        global _sequence
        stage8 = 0
        old_stage = regalloc.stage

        def stage_capture(number, stream):
            nonlocal stage8
            result = old_stage(number, stream)
            if number == 8:
                stage8 += 1
                if stage8 == 20:
                    _pending.append((f"baseline_{stage8}_{_sequence}", {
                        "home": regalloc.home.clone(),
                        "owner": regalloc.owner.clone(),
                        "bank": regalloc.bank.clone(),
                    }))
            return result

        regalloc.stage = stage_capture
        result = old_regalloc_run()
        _pending.append((f"allocator_{_sequence}", {
            "ssa": {
                "rows": regalloc.packet.rows,
                "args": regalloc.packet.args,
                "live": regalloc.packet.live,
                "counts": regalloc.packet.counts,
                "phi": regalloc.packet.metadata["phi"],
            },
            "mir": {k: regalloc.mir.buffers[k] for k in ("headers", "operands", "count")},
            # Snapshot the allocator output before the backend is allowed to
            # mutate its physical buffers.  The audit compares allocator
            # physical MIR, not the later target-lowering view.
            "allocation": _device_snapshot(result),
        }))
        _sequence += 1
        return result

    def backend_run(*args, **kwargs):
        result = old_backend_run(*args, **kwargs)
        _pending.append((f"backend_{_sequence}", result))
        return result

    regalloc.run = regalloc_run
    backend.run = backend_run


def main():
    from windows_target import n18_driver

    if os.environ.get("NCC_PY_TRANSACTIONS_ONLY"):
        from windows_target import round4_spills, round3_allocate
        old_reuse = round4_spills.reuse
        old_phi_scratch = round3_allocate.phi_scratch

        def reuse_capture(*args, **kwargs):
            result = old_reuse(*args, **kwargs)
            _pending.append(("reuse_transaction", {
                "mapping": result[0], "keep": result[1],
                "owner": args[0], "block": args[1], "begin": args[2],
                "end": args[3], "home": args[4], "first": args[5],
                "last": args[6], "phi": args[7], "nphi": args[8],
                "C": args[9], "O": args[10],
            }))
            return result

        def phi_capture(*args, **kwargs):
            result = old_phi_scratch(*args, **kwargs)
            _pending.append(("phi_transaction", {
                "mapping": result[0], "keep": result[1],
            }))
            return result

        round4_spills.reuse = reuse_capture
        round3_allocate.phi_scratch = phi_capture

    # Optional migration-audit witness for the original G4B12 transaction.
    # This is intentionally opt-in and CPU-only; production compilation never
    # enables it and therefore never reads back allocator tensors.
    if os.environ.get("NCC_PY_G4B12_DUMP"):
        from windows_target import g4b12_allocate
        dump = Path(os.environ["NCC_PY_G4B12_DUMP"])
        dump.mkdir(parents=True, exist_ok=True)
        old_promote = g4b12_allocate.promote

        def promote_capture(owner, begin, end, home, bank, width, uses,
                           protected, O, F, mode='global', net=None,
                           reglist=g4b12_allocate.REGS):
            _pending.append(("g4b12_before", {
                "owner": owner.clone(), "begin": begin.clone(),
                "end": end.clone(), "home_before": home.clone(),
                "bank": bank.clone(), "width": width.clone(),
                "uses": uses.clone(), "protected": protected.clone(),
                "O": O, "F": F, "mode": mode,
            }))
            result = old_promote(owner, begin, end, home, bank, width, uses,
                                 protected, O, F, mode, net, reglist)
            _pending.append(("g4b12_after", {"home_after": home.clone(), "stats": {
                k: v.clone() if torch.is_tensor(v) else v for k, v in result.items()
            }}))
            return result

        g4b12_allocate.promote = promote_capture

    from isel.mir import MIRBinding
    raw_isel_run = MIRBinding.run

    def raw_isel_capture(self):
        result = raw_isel_run(self)
        _pending.append((f"raw_isel_{_sequence}", {
            "mir": {k: _device_snapshot(self.output[k]) for k in ("headers", "operands", "count", "status")},
        }))
        return result

    MIRBinding.run = raw_isel_capture

    if os.environ.get("NCC_PY_R9_DUMP"):
        from windows_target import round10_allocate
        from windows_target import round9_allocate
        dump_r9 = Path(os.environ["NCC_PY_R9_DUMP"])
        dump_r9.mkdir(parents=True, exist_ok=True)
        old_r9 = round10_allocate.r9
        r9_seen = False

        def r9_capture(*args, **kwargs):
            nonlocal r9_seen
            record = None
            if not r9_seen and len(args) >= 20:
                r9_seen = True
                names = ('owner','block','begin','end','home_before','bank','first','last','packed','use','defs','edge_use','live_in','live_out','phi','nphi','headers','operands','count','F')
                record = {k: v.clone() if torch.is_tensor(v) else v for k,v in zip(names,args)}
                record['exclude'] = kwargs.get('exclude').clone() if torch.is_tensor(kwargs.get('exclude')) else None
                _pending.append(('r9_before', record))
            result = old_r9(*args, **kwargs)
            if record is not None:
                _pending.append(('r9_after', {'home_after': args[4].clone()}))
            return result

        round10_allocate.r9 = r9_capture
        round9_allocate.allocate = r9_capture

    def wrap_mir_stage(module, name):
        old = getattr(module, "rewrite")

        def wrapped(*args, **kwargs):
            packet = args[0] if args and isinstance(args[0], dict) else None
            if packet is not None and "count" in packet and name == "n15":
                _pending.append((f"stage_{name}_before", {
                    "headers": packet["headers"].clone(),
                    "operands": packet["operands"].clone(),
                    "count": packet["count"].clone(),
                }))
            result = old(*args, **kwargs)
            if packet is not None and "count" in packet:
                _pending.append((f"stage_{name}", {
                    "headers": packet["headers"].clone(),
                    "operands": packet["operands"].clone(),
                    "count": packet["count"].clone(),
                }))
            return result

        setattr(module, "rewrite", wrapped)

    from windows_target import g4b16c_mir, g4b13_mir, g3c_isel, n15_mir, g4b15b_mir
    if os.environ.get("NCC_PY_G4B16C_DUMP"):
        old_collect = g4b16c_mir.collect
        def collect_capture(*args, **kwargs):
            result = old_collect(*args, **kwargs)
            torch.save(_cpu(result), Path(os.environ["NCC_PY_G4B16C_DUMP"]))
            return result
        g4b16c_mir.collect = collect_capture
    old_n15_select = n15_mir.select

    def n15_select_capture(x, candidate, legal, net):
        result = old_n15_select(x, candidate, legal, net)
        _pending.append((f"n15_masks_{_sequence}", {
            "candidate": candidate.clone(),
            "legal": legal.clone(),
            "take": result.clone(),
            "features": x.clone(),
        }))
        return result

    n15_mir.select = n15_select_capture
    wrap_mir_stage(g4b16c_mir, "g4b16c")
    wrap_mir_stage(g4b13_mir, "g4b13")
    wrap_mir_stage(g3c_isel, "g3c")
    wrap_mir_stage(n15_mir, "n15")

    for name in ("branch", "immediate"):
        old = getattr(g4b15b_mir, name)

        def wrapped(*args, _old=old, _name=name, **kwargs):
            result = _old(*args, **kwargs)
            if len(args) > 3 and torch.is_tensor(args[3]):
                _pending.append((f"stage_g4b15b_{_name}", {
                    "count": args[3].clone(),
                    "stats": _device_snapshot(result),
                }))
            return result

        setattr(g4b15b_mir, name, wrapped)

    global _original_bind
    _original_bind = n18_driver.bind
    n18_driver.bind = _bind

    from windows_target import g4b17r_driver
    g4b17r_driver.main()


if __name__ == "__main__":
    main()
