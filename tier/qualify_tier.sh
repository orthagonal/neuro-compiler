#!/usr/bin/env bash
set -euo pipefail
base=$(realpath "${1:?baseline selfhost directory}")
cd "$(dirname "$0")"
exe=$(mktemp); trap 'rm -f "$exe"' EXIT
for tier in small xxhash; do
 flags=(); if [[ $tier == xxhash ]]; then flags=(-DR20G_N=8192 -DR20G_K=512 -DR20G_G=1024 -DR20G_P=8192 -DR20G_E=4096); fi
 echo "tier=$tier"
 for test in tier_info test_scan test_cfg test_effects; do
  cc -std=c17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -I "$base" -I . "${flags[@]}" "$test.c" -o "$exe"
  "$exe"
 done
done
