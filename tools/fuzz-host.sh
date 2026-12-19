#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HOSTCC="${HOSTCC:-cc}"
TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/aero-fuzz.XXXXXX")"
trap 'rm -rf "$TMP_DIR"' EXIT

"$HOSTCC" -std=c11 -Wall -Wextra -Werror -O1 -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I"$ROOT_DIR/src" -o "$TMP_DIR/fuzz-contracts" \
    "$ROOT_DIR/tests/host/fuzz_contracts.c" \
    "$ROOT_DIR/src/core/aero_conf.c" \
    "$ROOT_DIR/src/ipc/clip_ipc.c" \
    "$ROOT_DIR/src/sec/app_gate.c"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$TMP_DIR/fuzz-contracts"
