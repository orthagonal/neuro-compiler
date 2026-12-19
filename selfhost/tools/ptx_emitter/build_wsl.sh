#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
vendor="$root/vendor_v060"
target="$vendor/ptx6/target"
build="${1:-$root/build}"
mkdir -p "$build"
compiler="${CC:-cc}"
"$compiler" -std=c17 -O2 -I "$target" "$target/emit.c" "$target/b3/ast.c" \
  "$target/b3/semantic.c" "$target/b3/ssa.c" "$target/b3/alias.c" "$target/b3/wire.c" \
  -lm -o "$build/neurocc-ptx"
"$compiler" -std=c17 -O2 -I "$vendor" \
  "$vendor"/{tensor,frontend,trace,beam_native,cst_check,lexer_native,prepare_native,scope_native,lower_native,pack_native,native_front}.c \
  "$root/reference_accel.c" -lm -o "$build/neurocc-ptx-front"
