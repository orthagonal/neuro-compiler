# Full teacher pass capture v2

Additive overlay; retain v1 `extract.py` for SMT-proved scalar candidates and the original two-network architecture. No production weights, banks, model IDs or compiler code changed.

Run from repository root with GCC and Clang installed:

```powershell
python -m pip install -r optimization_training/requirements.txt
python optimization_training/trace_extract.py C:/GitHub/library-benchmark/path/to/xxhash64.c --project xxhash --out optimization_training/runs/xxhash_full --opt O2
```

Use the same source, defines, includes, target and optimization flags as the benchmark. Repeat `--flag=-DNAME=1`, `--flag=-Iabsolute/path`, or teacher-specific `--gcc-flag=...`, `--llvm-flag=...`. For Windows use a compatible GCC and Clang target and headers. The bundled qualification is Linux x86-64, not Win64. The command accepts one translation unit per invocation; run separately for every translation unit and preserve the project split group. LTO, profile-guided builds and compilation-database orchestration are not implemented yet. The capture can be large; a small xxHash translation unit generated about 93 MiB before compression.

## Data contract

- `raw/`: GCC tree, IPA, RTL dumps, optimization remarks; LLVM paired before/after IR and machine pass traces and YAML remarks; objects, preprocessed source, commands and compiler provenance. `raw-manifest.json` contains SHA-256 for all captured files.
- `trace-observations.jsonl`: content-addressed observation, pass/family, function or whole scope, before/after file ranges and hashes, textual edit hunks, remarks (including explicit caller/callee when present). Edit offsets are zero-based half-open line indices relative to each referenced span. Every record remains unverified with null native locator/selector/lookup-table labels, enforced by `schema/trace-v2.schema.json`. No inferred negative labels.
- `coverage.json`: visit counts (even no emitted changes), changed/unchanged snapshots, unpaired/unsupported counts and families. Classifications are heuristic pass-name categories, not proof of particular edits. Counts can include analysis/debug bookkeeping, lowering, overlapping scope observations and repeated transformations. GCC order is dump-number order, not a guaranteed exact pass chronology; no deletion inferred from missing function. LLVM pairs match actual trace markers, with scope-level evidence preserved; nested pass effects may appear in parent scope. Internal changes without exposed dumps are not observable. Register mapping, instruction selection and multi-edit passes require dedicated semantic adapters before individual verified labels can be emitted. The IR-to-RTL/MIR boundaries are recorded as observations, not proved target equivalence.

## Next gate

For each observation, normalize typed graphs, recover edit points and legal binding, prove the native transformation, then append or reuse a stable existing transformation bank ID. Emit eligible edit mask and positive points for locator, and verified legal IDs for selector. Do not train on raw text edits or on unverified compiler remarks. Separate speed and size objectives and hold out projects. No third network, no handwritten optimization rules. Production inference remains GPU-resident and enabled by default; all capture and proof work here is offline research.

## Qualification

GCC 14.2 and Clang 17 on the configured XXH32/64 source from the Windows benchmark archive, Linux host target at O2. Seven regression tests passed, including the original scalar extractor tests and schema rejection of unverified native bank IDs. 233 GCC dump files, 5,632 matched LLVM pass pairs with zero unmatched markers, 2,105 changed function snapshots. See coverage.json in the evidence package for the full ledger. No new semantic proofs or native labels in v2, no compiler speed/size improvement measured. Existing scalar SMT evidence from v1 remains separate.
