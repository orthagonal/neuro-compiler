# Fast qualification

From x64 Visual Studio Developer PowerShell run

    python qualify_fast.py

The runner selects the newest successful `runs/validation_*` directory,
checks input hashes, incrementally builds the current compiler in
`build_fast_validation` and compares objects and diagnostic traces with
the saved baseline. Results go under `runs/fast_*`.

Use `--smoke` to limit the cases to hello and register pressure. Use
`--baseline runs/validation_20261218_111159` to select a specific saved run.
Without `--smoke`, all inputs from the selected baseline are used.

The build still runs asset and K5 checks. Saved baseline outputs must come
from a trusted successful qualification. The fast runner checks the input
hashes but cannot establish that an old baseline represents your intended
compiler version. Run `python qualify_phase3.py --smoke` to generate a fresh
baseline when the compiler, assets or qualification setup changes materially.
