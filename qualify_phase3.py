"""Qualify the backend split against the Phase 1–2 implementation."""
from pathlib import Path
import shutil
import qualify


def stage(work, variant):
    if variant == "original":
        shutil.copytree(qualify.ROOT / "selfhost", work / "selfhost")
        shutil.copyfile(qualify.ROOT / "build.ps1", work / "build.ps1")
    if variant in ("original", "instrumented"):
        shutil.copyfile(qualify.ROOT / "tools/reference/pipeline_phase12.c",
                        work / "selfhost/compiler/middleend/adapters_r9/pipeline_e15.c")
    # Candidate is already installed in the temporary tree after this replacement.
    else:
        shutil.copyfile(qualify.ROOT / "selfhost/compiler/middleend/adapters_r9/pipeline_e15.c",
                        work / "selfhost/compiler/middleend/adapters_r9/pipeline_e15.c")


if __name__ == "__main__":
    qualify.stage = stage
    raise SystemExit(qualify.main())
