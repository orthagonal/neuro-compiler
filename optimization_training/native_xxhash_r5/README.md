# XR5: native learned CFG transaction candidate

Additive experimental overlay for the installed R4.2 C17/CUDA NeuroCompiler. This does not change any original optimizer weights, IDs, frozen assets or the installed XR4 CUBIN. No third model: it exports the exact FP32 weights of the V7 research locator and selector CFG heads and their two proven table entries, in a separate CFG namespace. The locator scores the normalized condition representation; the selector chooses a bank ID. A deterministic binder validates the typed literal or literal logical-not condition, target port, and structural transaction. The actual optimization proposal comes from both trained heads; no function names or xxHash-specific optimization rules enter production code. The bank is restricted to these two literal-branch templates; it is not general learned constant propagation.

## Native transaction

The new stage is unconditional on both integrated lowering routes after XR4 and before ISEL/RA. The device derives the rank, live terminators and edge coverage; proposes all eligible branch edits; solves old/new reachability with one CTA per function; verifies retained dependencies and exact live PHI predecessor coverage; compacts edge and PHI records using a parallel prefix scan; and commits stable-ID row, operand, branch-target, live, active, reach, edge, PHI and count edits. No host D2H data transfer or host graph processing is used. Unchanged row identities, original order, block descriptors and representative mapping are preserved. Cross-block dominance preservation uses the precondition that incoming SSA was valid: removing edges cannot create new paths or new references. The independent offline oracle also checks actual dominance after applying edits. Unsupported or malformed graph metadata rejects the whole proposed transaction without mutating input buffers, with an explicit status report. Other original optimizer passes stay enabled. Status bit meanings: 1 header/producer, 2 row order, 4 live row/terminal structure, 8 edge table, 16 reachability, 32 live dependency, 64 PHI, 128 block/row reach metadata.

Scope is the existing single-unit integrated Win64/ELF scalar backend ABI (capacity K <=4096, F <=4096, rows/edges/PHIs <=1M). CUDA work uses device lanes, CTA reachability and scan; the CPU path exists only for qualification. PHI checks still scan the current record list and have not been scaled on very large programs.

## Offline results (already run)

- Real archived xxHash post-optimization SSA: 105 conditional branches, 34 proposals, 15 surviving edits, 105 newly unreachable blocks, 647 live rows removed, 150 edges removed, 348 PHI records removed. Largest function's live rows 714 -> 113.
- An independent graph reachability/dominance oracle agrees exactly with modified tensors. Padded capacity case passes. Second invocation makes zero changes. Seven malformed input cases reject and leave every tested input field byte-identical. Total 10/10 CPU replay cases.
- The actual C17 launcher was separately invoked using a CPU callback harness, including padded function capacity; 10/10 cases passed, allocation/release checked. Installer anchors/preflight pass on the archived base and library-recovery source versions, with archived R4 insertion applied. No real Windows build or CUDA execution was performed here.
- Important limitation: the earlier diagnostic ZIP did not include packed edges, active, reach or rep. Edges were reconstructed from actual terminators and matched the original count; active and reach are qualification surrogates. The installer first tests the identical compiled SM75 CUBIN on the real GPU, then the live compiler checks its actual edge/PHI/use metadata. The archived test does not certify live input parity or emitted machine code. No code size or runtime claim until benchmark.

## Local test (Developer PowerShell from C:\GitHub\neuro-compiler)

Extract the overlay into that directory, preserving the installed R4.2. Run:

```
powershell -ExecutionPolicy Bypass -File .\optimization_training\native_xxhash_r5\run_local.ps1
```

If benchmark path differs, supply `-Benchmark C:/path/benchmark_compilers.py`. The script stops if install, GPU replay or build fails. Installer checks payload hashes, validates source anchors, compiles native SM75 CUBIN (avoids PTX JIT incompatibility), runs all 10 GPU cases and only then installs. Builds separately into `build_xr5`. Benchmark validates installation ledger, executable marker, successful live report, both correctness checks, same configured source hash and all six reference checksums. Upload `xxhash-xr5-*-candidate.zip`; if any step fails, send output instead.

Manual steps:
```
python optimization_training/native_xxhash_r5/apply.py --root . --check
python optimization_training/native_xxhash_r5/apply.py --root .
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_xr5
python optimization_training/native_xxhash_r5/benchmark.py --root . --benchmark C:/GitHub/library-benchmark/benchmark_compilers.py
```

If installed, preserve R4 build. Rollback restores exact pre-XR5 sources and removes only new assets, refusing changed installed files:
```
python optimization_training/native_xxhash_r5/apply.py --root . --rollback
```

Backups kept in XR5's own directory; never replace R4's backup. Do not rerun install over the installed version. Local dependencies: CUDA toolkit with SM75 support, Python NumPy. PyTorch/Z3 not required for replay/installation because exact weights, proof artifacts and fixture outputs are bundled. CUDA compile/run and actual xxHash benchmark are pending. The broader backend bank is unchanged and not yet integrated.
