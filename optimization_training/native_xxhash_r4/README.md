# XR4 native scalar pilot — experimental compiler copy

This round installs the **scalar branch already contained in the R3 checkpoint** into the native GPU compilation path, not the new backend branches. The R3 backend bank contains only Linux teacher snapshots. Its feature representation and ABI do not match native Win64 MIR. All 20 backend variants remain gated; see `backend_admission.json`.

## What changed

- Original trained scalar R2/R3 feature trunk and locator/selector heads exported exactly as FP32 bits; all 21 private selector indices retained. No original production assets changed. This is a separate experimentally trained pair, not a retrain of the old frozen K5 heads.
- Seven entries fit a generic two-arithmetic-node -> one-arithmetic-node, 32/64-bit unsigned SSA transaction. Each was independently re-proved with QF_BV SMT from the actual bank source/destination; seven `.smt2` files included. Other IDs cannot apply. The device verifies exact typed operands and literals, a single-use inner row, original block/order and valid live definitions. Only the neural locator and selector propose a transformation; a rejected proof-domain match leaves the compiler unchanged. No handwritten optimization-choice rules. Root identity is unchanged. One old inner row is deleted or repurposed as a constant. Device-side conflict ownership prevents concurrent overlapping writes. No host decisions from graph data.
- CUDA source is C++17 because of CUDA syntax; the host launcher is C17. All production graph discovery, inference, verification and commits are on GPU, with no Python/PyTorch runtime. Uses a simple sparse affine first layer and one thread per bounded root, not yet performance-tuned GEMM. Device memory is read-only for weights. The installed CUBIN hash is independently frozen; prior module hashes remain intact.
- Both integrated ELF and Win64 paths are patched after existing K5, before MIR/R19. Normal integrated compilation in the experimental build runs XR4 without an opt-in flag. Other legacy driver paths are not claimed supported.

## Local test (x64 Developer PowerShell)

Extract into `C:\GitHub\neuro-compiler`. Use the existing CUDA 13.x toolkit and Python with NumPy. The package includes a native SSA fixture taken from the user's previous xxHash benchmark; no extra archive needed for the gate.

```powershell
cd C:\GitHub\neuro-compiler
python optimization_training/native_xxhash_r4/apply.py --root . --check
python optimization_training/native_xxhash_r4/apply.py --root .
```

The second command compiles native `sm_75` CUBIN using local `nvcc` (avoiding unsupported PTX versions), then uses the real CUDA driver to load the exact CUBIN with `cuModuleLoad`, resolve all five entries, and run four archived SSA fixture cases. It must pass exact output/plan/counter comparisons and extra-use rejection controls **before it edits any source**. If it fails, send the error; old files remain intact. Existing frozen assets are not changed. If nvcc is not on PATH, pass `--nvcc 'C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.4\bin\nvcc.exe'` (adjust version). Installation refuses unrecognized source anchors or existing XR4 files; the user's current source is not assumed identical to the export.

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -BuildDir build_xr4
python optimization_training/native_xxhash_r4/benchmark.py --root . `
  --benchmark C:/GitHub/library-benchmark/benchmark_compilers.py
```

Preserve `build_cuda` as baseline. Optionally append `--baseline C:/GitHub/neuro-compiler/build_cuda/neurocc.exe` to benchmark a fresh paired baseline. Upload `xxhash-xr4-*-candidate.zip` (and baseline if requested). The wrapper enables only the small GPU report (`XR4 scalar eligible=... locator=... certified=... committed=... removed=...`) and disables the large post-compilation tensor trace. The tiny diagnostic print is not a compilation decision. Compilation time with this report includes its overhead. Existing runner's exact flags/correctness harness retained.

Rollback (only if patched sources still equal installed digests):

```powershell
python optimization_training/native_xxhash_r4/apply.py --root . --rollback
```

Original sources stored in `optimization_training/native_xxhash_r4/backup`. No existing binary is overwritten by the installer. Rebuild baseline only if necessary. `EXPORT_MANIFEST.json` remains historical; changed existing source hashes in `selfhost/path-mapping.json` updated, new module has its own manifest.

## Qualification completed in this environment

- CPU compilation of the same device bodies and execution of lanes on archived native xxHash before/after snapshots: 3 accepted edits on each, two live SSA rows removed and one arithmetic row replaced by a constant (3 fewer arithmetic ops). After capture: 214 modeled eligible roots, 13 locator positives, 3 certified/committed. The 64-bit adjacent-add fold is not selected by the trained locator; no deterministic bypass. Results are not final bytes.
- Exact 3350-feature arrays on 248 before and 246 after rows versus Python R2 native feature extraction, 494/494 selector argmax agreement, 494/494 locator decisions, maximum absolute logit error 1.526e-5. Complete bounded feature trees only; deeper or unsupported graphs abstain. The feature-test domain includes more rows than transaction eligibility.
- Each of three accepted sites rejected with extra phi use injected; 196,608 independent concrete root comparisons passed. Synthetic mutations are negative controls, not valid source programs. See `qualification.json`, `transaction_check.json`.
- Host pipeline and CLI patched against actual historical export and C17 syntax-checked. CUDA compiler and GPU not available in this environment; GPU compilation, end-to-end Win64 correctness and code-size/runtime improvements **not yet measured**. Local fail-closed CUDA gate mandatory. This is a narrow first real native integration, not full R3 backend deployment or parity.

`export.py`, `qualify.py`, `make_fixture.py`, `verify_transactions.py` are offline research tools; no runtime Python dependency. The package includes pre-exported exact weights and fixture; you do not need to regenerate them.
