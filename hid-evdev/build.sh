#!/bin/sh
# sh build.sh OUTDIR, on macOS: pear-hid-evdev (x86_64, signed ad hoc with its entitlements) and the translation test, which runs on the Mac too
set -e
H="$(cd "$(dirname "$0")" && pwd)"; O="${1:-$H/out}"; mkdir -p "$O"
C="clang -arch ${ARCH:-x86_64} -mmacosx-version-min=14.0 -O2 -Wall -Wextra -I$H -I$H/../include"
F="-framework CoreFoundation -framework IOKit"
$C -o "$O/pear-hid-evdev" "$H/pear-hid-evdev.c" "$H/translate.c" "$H/touchpad.c" $F -lm
codesign -f -s - --entitlements "$H/pear-hid-evdev.entitlements" "$O/pear-hid-evdev"
$C -o "$O/test_translate" "$H/test/test_translate.c" "$H/translate.c" "$H/touchpad.c" $F -lm
"$O/test_translate"
