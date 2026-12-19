# Private backend names

Phase 4 renames private helpers in `pipeline_stages`. Public entry points,
CUDA kernel names, asset paths and optimization policies are unchanged.

| Previous name | Current name |
| --- | --- |
| e15_ssa_optimize | optimize_ssa |
| e15_ra_capture_tag | capture_allocation_snapshot |
| e15_ra_capture_buf | capture_allocation_buffer |
| e15_ra_capture | capture_final_allocation |
| e15_machine_capture | capture_machine_snapshot |
| e15_mir_stage_dump | capture_mir_stage |
| e15_fixed_dump | capture_fixed_packet_leaf |
| e15_prepare_fixed_gate | prepare_fixed_loop_gate |
| e15_chain_alloc | allocate_dependency_closure |
| e15_chain | run_dependency_closure |
| e15_plan_internal | execute_plan |
| e15_lower_ready | lower_prepared_plan |
| e15_compile_plan_mode | compile_plan_with_mode |
| ba_leaf | find_packet_leaf |
| ba_lower_ready | lower_optimized_ssa |
| ca_lower_source | lower_source_with_job |
| e17aw_clone | clone_device_buffer |
| diagnostic_stage | report_stage_start |

## Ownership and execution

The ordered includes retain the original translation unit and shared local
variables. The runtime owns device allocations recorded in `E2Result`.
`e2_release` synchronizes and releases those allocations. SSA and MIR views
borrow device pointers from their owning results. The `RUN` macro launches
the named device kernel through `E2Runtime` and records errors in the result.
Diagnostic captures perform optional readback and do not supply optimizer
decisions.

The allocator's liveness bitsets use `K * W` 32-bit words per unit, where
`K` is the block capacity and `W = (V + 31) / 32`. The assignment arrays
have `V` entries per unit. Frame and saved-register arrays have `F`
entries per unit. These dimensions describe allocated storage and may include
inactive entries.

## Verification

The Linux GCC optimized backend has identical executable text and relocation
records before and after renaming. The source-file symbol differs because the
reference has a different filename. Windows CUDA qualification is pending.

After extracting over the Phase 3 project, run

    python qualify_phase3.py --smoke

Or use the existing `--mda` argument for the archived inputs. The runner
compares the current backend against the saved Phase 1–2 backend.
