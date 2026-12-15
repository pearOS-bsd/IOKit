#!/bin/sh
# Step 4: put ours in place of Apple's IOHIDEvent code for a program that links Apple's IOKit, without touching
# /System: ours is built as a dylib in a private path with every exported function renamed pear_<name>, plus a
# __DATA,__interpose table (replacement = ours, replacee = IOKit's) that dyld applies at load
# (DYLD_INSERT_LIBRARIES; the Mac VM has SIP and AMFI off).  Shows which image provides the symbols (dladdr),
# then runs the Apple-linked evdiff with the override and compares its transcript with Apple's own.
set -e
H="$(cd "$(dirname "$0")" && pwd)"; S="$H/../../src/hid"; O="${1:-${TMPDIR:-/tmp}/iohid-diff}"; mkdir -p "$O/lib"
CC="${CC:-clang}"
$CC -w -I"$S" -c "$S/IOHIDEvent.c" -o "$O/plain.o"
nm -gU "$O/plain.o" | awk '$2=="T" {sub(/^_/, "", $3); print $3}' | sort > "$O/names.txt"
# only the names this macOS's IOKit has (older macOS lacks some): the interpose table needs a replacee for each
cat > "$O/have.c" <<'EOT'
#include <dlfcn.h>
#include <stdio.h>
int main(int argc, char **argv) { void *h = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit", RTLD_NOW);
  char n[256]; while (scanf("%255s", n) == 1) if (dlsym(h, n)) puts(n); return 0; }
EOT
$CC -w -o "$O/have" "$O/have.c"
"$O/have" < "$O/names.txt" > "$O/names-have.txt"; mv "$O/names.txt" "$O/names-all.txt"; mv "$O/names-have.txt" "$O/names.txt"
sed 's/.*/#define & pear_&/' "$O/names-all.txt" > "$O/rename.h"
{ echo '#include <stdint.h>'
  sed 's/.*/extern void pear_&(void);/' "$O/names-all.txt"
  sed 's/.*/extern void \&(void);/' "$O/names.txt"
  echo 'struct pear_tuple { const void *replacement; const void *replacee; };'
  echo '__attribute__((used, section("__DATA,__interpose"))) static const struct pear_tuple pear_table[] = {'
  sed 's/.*/    { (const void *)pear_&, (const void *)& },/' "$O/names.txt"
  echo '};'; } > "$O/interpose.c"
$CC -w -c "$O/interpose.c" -o "$O/interpose.o"
$CC -w -dynamiclib -include "$O/rename.h" -I"$S" -o "$O/lib/libpearIOHID.dylib" "$S/IOHIDEvent.c" "$O/interpose.o" \
    -framework IOKit -framework CoreFoundation -install_name "$O/lib/libpearIOHID.dylib"
$CC -w -o "$O/whoprovides" "$H/whoprovides.c" -framework IOKit -framework CoreFoundation
$CC -w -o "$O/evdiff-apple" "$H/evdiff.c" -framework IOKit -framework CoreFoundation -Wl,-undefined,dynamic_lookup   # weak_import: newer macOS only
echo "--- without override:"; "$O/whoprovides"
echo "--- with override:";    DYLD_INSERT_LIBRARIES="$O/lib/libpearIOHID.dylib" "$O/whoprovides"
[ "$(sw_vers -productVersion | cut -d. -f1)" -ge 26 ] || export EVDIFF_SKIP_NEW=1
"$O/evdiff-apple" > "$O/apple.txt"
DYLD_INSERT_LIBRARIES="$O/lib/libpearIOHID.dylib" "$O/evdiff-apple" > "$O/override.txt"
if cmp -s "$O/apple.txt" "$O/override.txt"; then echo "override transcript IDENTICAL ($(wc -l < "$O/override.txt") lines)"; else echo "override transcript DIFFERENT"; exit 1; fi
