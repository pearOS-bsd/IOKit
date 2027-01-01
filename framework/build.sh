#!/bin/sh
# SPDX-License-Identifier: BSD-2-Clause
# IOKit.framework: the user-space IOKit library of Apple's IOKitUser (upstream/IOKitUser, APSL 2.0, unmodified) as a Mach-O framework: the
# registry, services, user clients, notifications, the CF serializer and plug-ins.  Built on FreeBSD against the header tree of dyld/tools/sdk.
#   sh framework/build.sh OUT     OUT: an empty folder; SDK_WORK (default /root/oss)
# Output: OUT/IOKit.framework.  Not in it yet: power management, power sources, graphics, HID and the other subprojects.
set -e
F="$(cd "$(dirname "$0")" && pwd)"; R="$F/.."; U="$R/upstream/IOKitUser"; O="$(mkdir -p "${1:?}" && cd "${1:?}" && pwd)"; W="${SDK_WORK:-/root/oss}"
I="$W/sdk/usr/include"; CC="${CC:-/usr/local/llvm21/bin/clang}"; LD="${CC%clang}ld64.lld"; NM="${CC%clang}llvm-nm"
RES=$("$CC" -print-resource-dir)/include
H="$O/hdr"; mkdir -p "$H/IOKit" "$O/o" "$O/mig"
for f in "$W"/xnu/iokit/IOKit/*.h "$U"/*.h; do ln -sf "$f" "$H/IOKit/${f##*/}"; done
: > "$H/AvailabilityInternalPrivate.h"	# named by resource_private.h; nothing of it is used
T="--target=x86_64-apple-macosx14.0"
# libxpc's public header is not in the header tree: the calls IOKitLib makes (to IOKit's open service for user clients it may not open itself)
mkdir -p "$H/xpc"
cat > "$H/xpc/xpc.h" <<'XPC'
#include <stdint.h>
#include <dispatch/dispatch.h>
typedef void *xpc_object_t, *xpc_connection_t;
typedef const struct _xpc_type_s *xpc_type_t;
extern const struct _xpc_type_s _xpc_type_dictionary;
#define XPC_TYPE_DICTIONARY (&_xpc_type_dictionary)
xpc_connection_t xpc_connection_create(const char *name, dispatch_queue_t queue);
void xpc_connection_set_event_handler(xpc_connection_t c, void (^handler)(xpc_object_t));
void xpc_connection_resume(xpc_connection_t c);
xpc_object_t xpc_connection_send_message_with_reply_sync(xpc_connection_t c, xpc_object_t message);
xpc_object_t xpc_dictionary_create(const char *const *keys, const xpc_object_t *values, unsigned long count);
void xpc_dictionary_set_uint64(xpc_object_t d, const char *key, uint64_t value);
void xpc_dictionary_set_int64(xpc_object_t d, const char *key, int64_t value);
uint64_t xpc_dictionary_get_uint64(xpc_object_t d, const char *key);
int xpc_dictionary_dup_fd(xpc_object_t d, const char *key);
xpc_type_t xpc_get_type(xpc_object_t o);
void xpc_release(xpc_object_t o);
XPC
mkdir -p "$H/System/libkern"; ln -sf "$W/xnu/libkern/libkern/OSSerializeBinary.h" "$H/System/libkern/OSSerializeBinary.h"
[ -d "$W/libdispatch/private" ] || git clone -q --depth 1 https://github.com/apple-oss-distributions/libdispatch "$W/libdispatch"
mkdir -p "$H/dispatch"; for f in "$W"/libdispatch/private/*.h; do ln -sf "$f" "$H/dispatch/${f##*/}"; done
cp "$R/../libsystem/upstream/syslog/libsystem_asl.tproj/include/asl.h" "$H/asl.h"
# the calls of <mach/mach_port.h> as xnu's MIG makes their header
mkdir -p "$O/mig/mach"
cc -E -x c -undef -D__MIGCOM__ -D__x86_64__ -D__LP64__ -DKERNEL_USER=1 -DLIBSYSCALL_INTERFACE=1 -nostdinc -I"$I" -I"$W/xnu/osfmk" "$W/xnu/osfmk/mach/vm_map.defs" |
	(cd "$O/mig" && "$W/build/mig/migcom" -header "$O/mig/mach/vm_map.h" -user /dev/null -server /dev/null -sheader /dev/null >/dev/null)
cc -E -x c -undef -D__MIGCOM__ -D__x86_64__ -D__LP64__ -DKERNEL_USER=1 -DLIBSYSCALL_INTERFACE=1 -nostdinc -I"$I" -I"$W/xnu/osfmk" "$W/xnu/osfmk/mach/mach_port.defs" |
	(cd "$O/mig" && "$W/build/mig/migcom" -header "$O/mig/mach/mach_port.h" -user /dev/null -server /dev/null -sheader /dev/null >/dev/null)
cc -E -x c -undef -D__MIGCOM__ -D__x86_64__ -D__LP64__ -DIOKIT -D__IOKIT_LIBRARY__ $T -nostdinc -I"$I" -I"$W/xnu/osfmk" -I"$U" "$U/iokitmig.defs" |
	(cd "$O/mig" && "$W/build/mig/migcom" -novouchers -header iokitmig64.h -user iokitmig64.c -server /dev/null -sheader /dev/null >/dev/null)
CF="$T -D__DARWIN_ONLY_UNIX_CONFORMANCE=1 -D__DARWIN_UNIX03=1 -D__DARWIN_64_BIT_INO_T=1 -DPRIVATE=1 -DIOKIT=1 -D__IOKIT_LIBRARY__=1 -nostdinc -isystem $RES -isystem $H -I$O/mig -I$U -isystem $I -idirafter $W/sdk/stubs -idirafter $W/xnu/EXTERNAL_HEADERS -idirafter $W/xnu/osfmk -fblocks -O1 -w -Wno-int-conversion -Werror=implicit-function-declaration -include $W/xnu/osfmk/mach/notify.h -include mach/vm_map.h -idirafter $W/libdispatch -idirafter $W/libdispatch/private -D__API_DEPRECATED_WITH_REPLACEMENT(...)= -D__SPI_DEPRECATED_WITH_REPLACEMENT(...)= -fvisibility=default"
fail=0; objs=""
for f in "$U/IOKitLib.c" "$U/IOCFSerialize.c" "$U/IOCFUnserialize.tab.c" "$U/IOCFPlugIn.c" "$U/IOCFURLAccess.c" "$U/IODataQueueClient.c" "$R/src/hid/IOHIDEvent.c" "$O/mig/iokitmig64.c"; do
	o="$O/o/$(basename "$f" | tr . _).o"; objs="$objs $o"
	extra=""; case $f in */IOCFURLAccess.c) extra="-D_DARWIN_NO_64_BIT_INODE -U__DARWIN_64_BIT_INO_T";; esac	# it calls getdirentries, which has no 64-bit inode form
	"$CC" $CF $extra -c "$f" -o "$o" 2>"$o.log" || { fail=$((fail+1)); echo "FAILED ${f##*/}: $(grep -m3 error: "$o.log" | sed 's|.*/||')"; }
done
# iokit_user_client_trap (mach trap 100)
"$CC" $T -c "$F/iotrap.s" -o "$O/o/IOTrap.o"; objs="$objs $O/o/IOTrap.o"
[ $fail = 0 ] || exit 1
V="$O/IOKit.framework/Versions/A"; mkdir -p "$V"
tbd() { printf -- "--- !tapi-tbd\ntbd-version:     4\ntargets:         [ x86_64-macos ]\ninstall-name:    '%s'\ncurrent-version: 1\nexports:\n  - targets:         [ x86_64-macos ]\n    symbols:         [ dyld_stub_binder ]\n...\n" "$2" > "$O/$1.tbd"; }
tbd CoreFoundation /System/Library/Frameworks/CoreFoundation.framework/Versions/A/CoreFoundation
tbd libSystem /usr/lib/libSystem.B.dylib
"$LD" -arch x86_64 -platform_version macos 14.0 26.7 -dylib -install_name /System/Library/Frameworks/IOKit.framework/Versions/A/IOKit -compatibility_version 1 \
	-current_version 275 -undefined dynamic_lookup -o "$V/IOKit" $objs "$O/libSystem.tbd" "$O/CoreFoundation.tbd"
ln -sfn A "$O/IOKit.framework/Versions/Current"; ln -sfn Versions/Current/IOKit "$O/IOKit.framework/IOKit"
$NM --defined-only --extern-only --just-symbol-name "$V/IOKit" | grep -c . | sed 's/^/exports: /'
