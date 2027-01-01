#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# Builds pear-hid-evdev ON FreeBSD (the image build), without a Mac, the way WindowServer/macho-bsd.sh builds the server.
#   sh build-bsd.sh OUTDIR [WORK]        -> OUTDIR/pear-hid-evdev (unsigned: sign it with pear-hid-evdev.entitlements, iso/tools/pcodesign.py)
# WORK (default /root/oss): the header tree of dyld/tools/sdk; Libnotify is cloned into it for notify.h.
set -e
H="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "${1:?usage: $0 OUTDIR [WORK]}"; O="$(cd "$1" && pwd)"; W="${2:-/root/oss}"; I="$W/sdk/usr/include"
CC="${CLANG:-/usr/local/llvm21/bin/clang}"; LD="${LD64:-/usr/local/llvm21/bin/ld64.lld}"; RES="$($CC --print-resource-dir)/include"
[ -f "$I/mach/mach.h" ] || { echo "no header tree in $W (dyld/tools/sdk)" >&2; exit 1; }
[ -d "$W/Libnotify" ] || git clone -q --depth 1 https://github.com/apple-oss-distributions/Libnotify "$W/Libnotify"
mkdir -p "$O/o" "$O/hdr"; cp "$W/Libnotify/notify.h" "$O/hdr/"
FL="--target=x86_64-apple-macosx14.0 -O2 -nostdinc -isystem $RES -isystem $O/hdr -isystem $I -I$H -I$H/../include -DXNU_PLATFORM_MacOSX -D_DARWIN_C_SOURCE -fblocks -fno-stack-protector -D_FORTIFY_SOURCE=0 -Wno-nullability-completeness -Wno-availability -Wno-deprecated-declarations"
for n in pear-hid-evdev translate touchpad; do $CC $FL -c "$H/$n.c" -o "$O/o/$n.o"; done
tbd() { printf -- "--- !tapi-tbd\ntbd-version: 4\ntargets: [ x86_64-macos ]\ninstall-name: '%s'\nexports:\n  - targets: [ x86_64-macos ]\n    symbols: [ %s ]\n...\n" "$2" "$3" > "$O/$1.tbd"; LIBS="$LIBS $O/$1.tbd"; }
LIBS=""
tbd libSystem /usr/lib/libSystem.B.dylib dyld_stub_binder
tbd CoreFoundation /System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation ___CFConstantStringClassReference
tbd IOKit /System/Library/Frameworks/IOKit.framework/Versions/A/IOKit _IOHIDEventSystemClientCreateWithType
$LD -arch x86_64 -platform_version macos 14.0 14.0 -e _main -undefined dynamic_lookup -o "$O/pear-hid-evdev" "$O/o/pear-hid-evdev.o" "$O/o/translate.o" "$O/o/touchpad.o" $LIBS
echo "built $O/pear-hid-evdev"
