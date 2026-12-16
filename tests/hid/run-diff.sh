#!/bin/sh
# Build evdiff against Apple's IOKit and against src/hid/IOHIDEvent.c, run both, diff the transcripts.
# Needs a Mac (macOS CI runner or the Mac VM).  Exit 0 only if the transcripts are identical.
set -e
H="$(cd "$(dirname "$0")" && pwd)"; S="$H/../../src/hid"; O="${1:-${TMPDIR:-/tmp}/iohid-diff}"; mkdir -p "$O"
CC="${CC:-clang}"
$CC -w -o "$O/evdiff-apple" "$H/evdiff.c" -framework IOKit -framework CoreFoundation -Wl,-undefined,dynamic_lookup   # weak_import: newer macOS only
$CC -w -I"$S" -o "$O/evdiff-ours" "$H/evdiff.c" "$S/IOHIDEvent.c" -framework CoreFoundation
# macOS before 26 lacks a few functions of Apple's newer IOKit: skip them in both transcripts
[ "$(sw_vers -productVersion | cut -d. -f1)" -ge 26 ] || export EVDIFF_SKIP_NEW=1
"$O/evdiff-apple" > "$O/apple.txt"
"$O/evdiff-ours" > "$O/ours.txt"
wc -l "$O/apple.txt" "$O/ours.txt"
if diff "$O/apple.txt" "$O/ours.txt" > "$O/diff.txt"; then echo "IDENTICAL"; else echo "DIFFERENT: $(grep -c '^[<>]' "$O/diff.txt") lines (see $O/diff.txt)"; exit 1; fi
