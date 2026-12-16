# xxHash research experiment R2

This is a CPU research experiment, not a native compiler overlay. The existing K5 root network's original FP32 feature trunk is copied from EXPORT_MANIFEST.zip after verifying every original tensor SHA-256. The two experimental heads (locator and selector) are newly initialized, not the native production locator/selector checkpoints. No original bank IDs or weights are modified. The research indices 0..20 are private to this checkpoint. The native compiler must not load them.

## Reproduce

From the repository root, with Python with NumPy and PyTorch installed:

```powershell
python optimization_training/experiments/xxhash_r2/run.py `
  --export path/to/EXPORT_MANIFEST.zip `
  --mined path/to/xxhash_mined_transformations_v3.zip `
  --trace path/to/xxhash-r19-20261215-164447-078812.zip `
  --out optimization_training/runs/xxhash_r2
```

The three input archives are from the previous experiments. No Z3 import is needed for this replay: it checks the archived proof digests and `proved` labels rather than rerunning the solver. For a new dataset, proof generation and legality verification remain separate required gates.

## Scope and data

- 234 previously verified scalar graph pairs; 211 do not reduce abstract operation count, 2 reducing patterns use rotations outside this K5 opcode subset, 21 admitted. V5 full-snapshot proofs do not yet have native transaction labels and are not used here.
- Training uses roots and subroots of the teacher patterns, with root-level commutative variants. Candidate IDs are deduplicated by the upstream miner, and all structurally compatible IDs are accepted by the selector loss. Observations are capped at four per source pattern for weighting. In this admitted subset each entry has one observation. Subroots and variants are correlated, not independent evidence.
- Native structural tests scan the archived B3 before/after tensors, expand same-width pure arithmetic where possible, and recognize constants and simple constant casts. The exact-pattern matcher is a diagnostic label oracle only; no compilation edits are applied. The K5-style features are not qualified as identical to native graph packing; the root output flag is always one, and tree identity is structural. The native candidate matches do not prove definedness, dominance, effects or liveness. They overlap and must not be summed as savings.
- Initial baseline is newly initialized research heads on the same copied trunk, NOT the current native optimizer. Teacher-only training and negative-control calibration are separate stages. Calibration uses 197 native roots from 14 functions without admitted matches. Evaluation uses other native functions (same library, not independent holdout; selection of the split used match availability). No native positive roots are used in fitting. Results are graph recognition, not binary quality.

## Result (CPU)

Teacher-only model: 10/10 structural positives recognized in native post-optimization capture, 133 false locator proposals in 288 modeled roots. On the 91-root disjoint native function subset the teacher-only model had 10/10 joint hits and 26 false proposals; after negative calibration 7/10 joint hits and 5 false proposals. Selector alone remains 10/10 on this positive set. The checkpoint contains the calibrated locator. The evidence indicates two mask-removal and two adjacent-add folding opportunities (other matching roots overlap); actual deletion/byte savings and runtime are not measured.

Next gate: convert proven patterns to native transaction records with stable existing bank IDs or append-only new IDs, confirm native feature parity and GPU legality, then benchmark with a native experimental copy. No production change is included.
