#!/bin/sh
# sh build.sh OUTDIR -> OUTDIR/hid-stub
set -e
H="$(cd "$(dirname "$0")" && pwd)"; O="${1:-$H/out}"; mkdir -p "$O"
cc --target=x86_64-apple-macosx12.0 -O1 -ffreestanding -fno-builtin -fno-stack-protector -c "$H/hid-stub.c" -o "$O/hid-stub.o"
/usr/local/llvm21/bin/ld64.lld -arch x86_64 -platform_version macos 12.0 12.0 -e _main -o "$O/hid-stub" "$O/hid-stub.o" -L"$H" -lSystem
# the client that checks the stub with Mach calls alone (test/hidtest.c)
cc --target=x86_64-apple-macosx12.0 -O1 -ffreestanding -fno-builtin -fno-stack-protector -Wall -c "$H/test/hidtest.c" -o "$O/hidtest.o"
/usr/local/llvm21/bin/ld64.lld -arch x86_64 -platform_version macos 12.0 12.0 -e _main -o "$O/hidtest" "$O/hidtest.o" -L"$H" -lSystem
