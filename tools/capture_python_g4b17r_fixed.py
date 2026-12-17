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
        result = old_regalloc_run()
        _pending.append((f"allocator_{_sequence}", {
            "ssa": {
                "rows": regalloc.packet.rows,
                "args": regalloc.packet.args,
                "live": regalloc.packet.live,
                "counts": regalloc.packet.counts,
            },
            "mir": {k: regalloc.mir.buffers[k] for k in ("headers", "operands", "count")},
            "allocation": result,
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

    from isel.mir import MIRBinding
    raw_isel_run = MIRBinding.run

    def raw_isel_capture(self):
        result = raw_isel_run(self)
        _pending.append((f"raw_isel_{_sequence}", {
            "mir": {k: _device_snapshot(self.output[k]) for k in ("headers", "operands", "count", "status")},
        }))
        return result

    MIRBinding.run = raw_isel_capture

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
