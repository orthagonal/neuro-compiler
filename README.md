# ISEL installer repair

Use this installer in place of the original r2 installer. It anchors the
file-scope include after stage diagnostics, tolerates whitespace differences
in the expected ISEL statements and reports the exact failed check.

Extract to a separate folder and run from that folder:

    python .\apply.py --root C:\GitHub\neuro-compiler

The installer creates .isel-bank-backup copies before editing. If it reports
a mismatch, it stops and prints the relevant file or source block.
Rebuild and qualify on Windows after a successful installation.
