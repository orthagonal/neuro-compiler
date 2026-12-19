# Backend organization

The Phase 3 change splits `pipeline_e15.c` into ordered private includes
under `compiler/middleend/adapters_r9/pipeline_stages`. The implementation
remains in one translation unit. Shared local buffers retain their lifetimes.

The include order follows MIR construction, optimization, ABI adaptation,
register liveness, assignment, spill and frame layout, physical MIR, machine
emission, symbols, objects and source lowering. The largest orchestration
functions still use their original local variables. Further extraction into
typed interfaces remains possible.

`tools/reference/pipeline_phase12.c` preserves the prior implementation
for qualification. The runner builds in a temporary copy. From x64 Developer
PowerShell run

    python qualify_phase3.py --smoke

For the four archived MDAnalysis cases run

    python qualify_phase3.py --mda C:\GitHub\neuro-compiler-integrated\runs\mda_g4b17r_windows_20261211_184141_815700

The runner compares the Phase 1–2 backend with the split backend using the
same CLI and assets. Windows CUDA qualification remains to be run locally.
