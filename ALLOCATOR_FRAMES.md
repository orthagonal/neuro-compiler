# Frame layout and physical MIR

The allocator now calls `layout_frame_and_emit_physical_mir` after register
assignment. This helper performs spill reuse, phi scratch mapping, frame
layout, physical MIR emission and Win64 outgoing argument adjustment.
The existing device buffers remain owned by `E2Result`.

The helper retains the original kernel launch order and diagnostic guards.
Linux C17 optimized compilation and the 13 comparator tests passed.
Windows CUDA qualification remains pending.

Extract over the project containing the register assignment and liveness
overlays. Run `python qualify_phase3.py --smoke` from Developer PowerShell.
Use the existing `--mda` argument for full qualification.
