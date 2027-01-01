# hid-evdev

`pear-hid-evdev` makes each `/dev/input/event*` of FreeBSD a virtual service of the Mac's HID event system (`IOHIDVirtualServiceClient`): keyboard, mouse, absolute pointer (tablet), touchpad.  Its events are ordinary `IOHIDEvent`s that every client of the event system sees, and the Mach-O WindowServer, which hosts that system (`IOHIDEventSystemCreate` / `Open`, as on the Mac), takes them from its callback.  Build and test: `sh build.sh OUTDIR` on macOS.  Details: https://github.com/pearOS-bsd/docs/blob/main/development/WINDOWSERVER-INPUT.md
