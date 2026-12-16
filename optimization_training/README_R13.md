# R13: four independent phase banks

Offline research overlay. No production compiler files, frozen assets or runtime call sites are modified. Exactly four active research model pairs are located under `banks/{ssa,isel,regalloc,mir}/{locator,selector}.pt`. The old checkpoints are archived under `banks/legacy`, not loaded by these models. R6 shared model is not used.

## Data

`training.jsonl` contains translated R12 linked observations; repeated rows are retained. `historical_patterns.jsonl` contains symbolic patterns from the original K5 source tables, existing MIR scheduling templates and G3C affine templates. G3C source prototypes are algebraically admissible source expressions constructed from existing target template coefficients, not measured teacher preferences. Frozen K5 patterns are not concrete live graphs. `negative_candidates.jsonl` contains alternate unannotated anchors and a few destination/out-of-contract controls, not generally proved negatives. Each phase has a source-only typed graph representation with node attributes, typed edges, ordered operands, anchor, ABI and substage; current research packing hashes source features into 1,024 floats. Graphs remain available separately for future lossless device packing. Target graph, IDs, proof hashes and teacher names are not inputs. Some machine snapshots describe whole regions rather than native per-register labels.

`bank.json` preserves every R12 table entry, ID and payload verbatim. A separate `selector_slot_to_phase_id` maps model output slots to trained IDs; deferred IDs are not output slots. Native executor bindings remain unchanged. `hard/<phase>/records.jsonl` holds unconverted observations, including originals and reasons. `hard/<phase>/table_entries.jsonl` holds entries for which no supported training example could be produced. These are copies; original catalog IDs remain in place. `hard/unresolved_evidence.jsonl` contains unpaired and pending-verification/binding evidence references. The full evidence ledger and prior R12 catalogs/checkpoints are retained under `banks/`. Legacy category-specific asset references, including R6 register-home and G4B address/placement assets, remain in `banks/native_asset_inventory.json`; no new labels were invented for these without suitable source/target graphs.

## Reproduce

Requires Python, NumPy, PyTorch. Extract original R12 migrated archive separately, not over this output. Use the compiler export/repository that contains the matching `selfhost/assets` K5 manifests and bank arrays. Run from the repository root (PowerShell):

```powershell
python optimization_training/phase_banks/train_four.py --r12 C:/path/to/r12/optimization_training/banks --native-root . --out C:/path/to/r13/optimization_training --epochs 25 --threads 4 --device cpu
python optimization_training/phase_banks/check_four.py --root optimization_training
```

The second command checks the supplied R13 package; for a fresh training output copy the R12 `legacy` directory and original per-phase catalogs into `banks/legacy/R12_catalogs` first. The original K5 inputs are verified against their frozen digest manifest. The training report and per-bank checkpoint replay features are included. Two independent MLPs per phase were initialized from scratch because prior input formats differ. One output slot per trained phase ID; repeated exact graph+anchor examples contribute capped logarithmic weight, and ambiguous valid IDs use a set-valued loss. Deterministic exact graph+anchor grouping and roughly 20% holdout are used; this is not a function/library held-out split. The published pair per phase is refit on all examples after evaluation. CPU training is offline only. No runtime GPU implementation or native performance claim.

## Limitations

The training labels are historical proofs/conditional observations and prototypes; this round is not a new semantic proof of every table entry. Native feature packing, legality gates, transaction adapters and final qualification must be completed before replacing any deployed weights. Held-out concrete observed positives had zero correct joint proposals, indicating insufficient reusable class coverage. RegAlloc and MIR remain particularly sparse. Do not deploy these experimental weights.
