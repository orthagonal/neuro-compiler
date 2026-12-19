# Optimization names

| Descriptive name | Historical identifier | Role |
|---|---|---|
| Conditional-branch edit candidate | G15 | Separately qualified branch-edit model |
| Shared MIR edit predictor | B15B | Production predictor used by branch and immediate edits |
| Address-mode predictor | G16C | Address-mode selection |

The production branch and immediate passes use the shared MIR edit predictor.
The conditional-branch candidate has its own frozen weights and qualification.
Frozen asset paths, CUDA kernel symbols, generated PTX identifiers and
environment variable names retain their historical spellings for compatibility.
Public host entry points are `rewrite_mir_branch_edits` and
`rewrite_mir_immediate_edits`.
