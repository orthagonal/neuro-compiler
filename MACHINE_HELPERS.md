# Machine emission helpers

The machine pipeline now calls `cleanup_machine_recipes`,
`relax_machine_branches` and `emit_machine_unwind` for the existing learned
cleanup, branch-width resolution and target unwind metadata.

The helpers borrow device buffers owned by the machine result. The cleanup
helper returns the changed-function mask to the caller. Existing regional
encoding and final text generation remain in `machine_run_mode`.

Extract this overlay over the project containing the allocator frame overlay.
Run `python qualify_phase3.py --smoke` in Developer PowerShell. Use the
existing `--mda` argument for the full comparison.

Linux C17 compilation and comparator tests are local checks. Windows CUDA
qualification is pending.
