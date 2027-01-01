# IOKit

The IOKit side that Mac programs and daemons talk to, in user space.  (The kernel half, the registry nodes `io_nodes` served over Mach IPC — IOSurfaceRoot, IONameMatch, `io_registry_entry_get_property_bin_buf` — lives in `darwinator`: `src/mach_ipc.c`.)

- `framework/` — IOKit.framework: Apple's IOKitUser (registry, services, user clients, CF serializer, plug-ins) and our IOHIDEvent, built on FreeBSD (`framework/build.sh`).
- `hid-evdev/` — `pear-hid-evdev`: the FreeBSD evdev devices (keyboard, mouse, tablet, touchpad) as virtual services of the HID event system, for the Mach-O WindowServer, which hosts that system as on the Mac; `include/pear_hid_usage.h` is the table of their HID usages.
- `hid-stub/` — `hid-stub`, a stand-in for `com.apple.iohideventsystem`: takes the service from launchd, answers the open with a port and everything else with success; for finding out what a client of the HID event system sends, and as the base of the real replacement.

- `src/hid/IOHIDEvent.c` — the IOHIDEvent object of IOKit.framework (105 of the 141 `IOHIDEvent*` exports; keyboard, button, pointer, scroll, digitizer / finger, gesture creators, field accessors, tree, serialisation), written from observation of Apple's IOKit: `tests/hid/probe-layout.c` + `tools/hid/gen-field-table.py` make the field table, `tests/hid/run-diff.sh` runs one transcript program against Apple's IOKit and against ours and diffs it (identical, 19,236 lines), `tests/hid/run-override.sh` puts ours in place of Apple's on a Mac with dyld interposition.  Details and the list of what is missing: https://github.com/pearOS-bsd/docs/blob/main/development/IOHID-EVENT.md

To do: the event system client / service client (`com.apple.iohideventsystem`), IOHIDManager and friends on the IOKit user client, the registry data as files (display, power, backlight), HID events from the window server (`WindowServer`) to the Mac clients.

## Upstream sources (starting point)
`upstream/` holds unmodified source of other open projects (see [PROVENANCE.md](PROVENANCE.md)).  Survey: https://github.com/pearOS-bsd/docs/blob/main/development/EXISTING-PROJECTS.md
