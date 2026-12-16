# xxHash R3: backend neural experiment

R3 keeps R2's scalar checkpoint and ID mapping unchanged, and adds a research backend branch to each of the locator and selector roles. A fixed hashed token n-gram feature extractor consumes the observed source function region. No learned third optimizer, hand-coded optimization selection, production weights or native table edits. A backend locator identifies a whole-function candidate region, not a native instruction index. The selector predicts one research family ID; the exact typed variants are stored in a single experimental table. Width abstraction groups labels, not legalizes or generates replacements. No actual native feature adapter or machine-code emission is included.

Input: v5 proof archive and v2 teacher trace (Linux x86-64), plus R2 checkpoint. All 20 selected variants have original proof/domain obligations replayed, then the neural predictions are gated on representation, symbol, target ABI, typed signature and normalized source. The actual raw source snapshot is re-proved against the table variant. GCC RTL records remain conditional on the recorded cross-teacher ABI signature. Unknown or failed proof means no edit. The experiment works on complete teacher snapshots; it is not an arbitrary region rewrite engine.

Results: 12 research family IDs, 20 variants (11 reducing MIR, 4 conditional reducing RTL, 5 IR-to-MIR boundaries). Train 26 distinct snapshots (12 positives, 14 nonmatches). Hold out both 64-bit canonical-conversion functions from weight fitting: 16 snapshots (8 positives, 8 nonmatches). All 8 positive heldout cases correctly located and selected, 0 false positives on the 8 nonmatches. These are related same-library, width-normalized shapes, and the bank contains their independently proved variants. This is not independent library generalization or unseen transformation synthesis. Negative labels mean no admitted reducing/lowering template in this dataset, not global optimality. No native edit labels or code-size measurements. The sum of counts across separate pass observations is 60 -> 43 modeled MIR operations and 16 -> 8 RTL sets, not distinct final instructions or bytes. ISEL boundaries lack a comparable before count. The R2 checkpoint is nested intact in the output; original production networks are not retrained.

## Reproduce (from repo root, after installing v5.1 and extracting R2)

Use Python with PyTorch, NumPy, and Z3 installed. On Windows this may require the Python environment where PyTorch is already installed. Input ZIP paths are examples; change them to the actual locations. Output path must not exist.

```powershell
python optimization_training/experiments/xxhash_r3/run.py `
  --proofs C:/GitHub/xxhash_semantic_verification_v5.zip `
  --trace C:/GitHub/xxhash_full_teacher_trace_v2.zip `
  --r2 optimization_training/experiments/xxhash_r2/output/two_network_research.pt `
  --out optimization_training/experiments/xxhash_r3/replay_local

python optimization_training/experiments/xxhash_r3/check.py `
  --r2 optimization_training/experiments/xxhash_r2/output/two_network_research.pt `
  --output optimization_training/experiments/xxhash_r3/replay_local
```

Output includes trained research heads, bank, per-proposal replay ledger, report and SMT obligations. This is a research-only CPU experiment; the GPU-only production contract remains unchanged. Next: native B3/MIR normalization and live-outs, target-aware typed transformation binding, GPU verification/transaction, and actual full-library timing and size against the same Windows flags. Do not promote this checkpoint directly into frozen native assets.
