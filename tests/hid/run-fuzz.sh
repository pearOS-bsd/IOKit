#!/bin/sh
# sh tests/hid/run-fuzz.sh [OUTDIR] [ITERATIONS]: our IOHIDEvent code under ASan + UBSan on hostile serialised events (a Mac).
set -e
H="$(cd "$(dirname "$0")" && pwd)"; S="$H/../../src/hid"; O="${1:-${TMPDIR:-/tmp}/iohid-fuzz}"; mkdir -p "$O"
${CC:-clang} -w -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -I"$S" -o "$O/fuzz" "$H/fuzz.c" "$S/IOHIDEvent.c" -framework CoreFoundation
"$O/fuzz" "${2:-20000}"
