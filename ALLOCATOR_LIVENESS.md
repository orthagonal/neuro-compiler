# Register liveness extraction

The allocator now calls `compute_register_liveness` in
`pipeline_stages/register_liveness_helper.inc`. It builds definitions and uses,
constructs successor edges, propagates live sets and computes interval hulls.
The call returns a `RegisterLiveness` view of buffers owned by the enclosing
`E2Result`. The caller retains the same release responsibility.

The original device launches and diagnostic reads remain in their original
order. Register assignment, spill layout and physical MIR still use the
existing implementation. Further extraction can use the returned view.

Linux C17 syntax compilation passed with the existing incompatible-pointer
warnings suppressed. The extracted host function changes machine code layout,
so binary identity of the host compiler is no longer an expected check.
Windows CUDA qualification remains pending.

Extract this overlay over the Phase 4 project and run from Developer PowerShell

    python qualify_phase3.py --smoke

For the full comparison use the existing `--mda` argument. The runner compares
against the saved Phase 1–2 backend. Check the resulting summary and traces.
