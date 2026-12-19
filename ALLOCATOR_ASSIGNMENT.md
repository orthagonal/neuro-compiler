# Register assignment extraction

`assign_registers` performs baseline placement followed by the existing
R9, R6, G2 and global refinement transactions. It returns a
`RegisterAssignments` view of device buffers owned by `E2Result`.
The caller continues with spill reuse and frame layout.

The original launch order, guards and diagnostic snapshots are preserved.
The new function changes host code generation. GPU execution requires
Windows CUDA qualification.

Extract over the project containing the liveness overlay and run

    python qualify_phase3.py --smoke

Use the existing `--mda` argument for the full comparison against the
saved Phase 1–2 backend.
