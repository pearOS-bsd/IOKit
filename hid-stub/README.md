# hid-stub

A small test server for the service `com.apple.iohideventsystem`: it takes the service from launchd, prints the id of every request and answers the open (id 70000) with a port and everything else with a plain success.  Only for finding out what a client of the HID event system sends; a real replacement comes later.  Build: `sh build.sh OUT`.

**In the pearOS image** (since 2026-12-01): the launchd of `d` makes the port of `com.apple.iohideventsystem` at its start, and without a server the first request waits for ever.  Every titled AppKit window sends one (`+[NSEvent doubleClickInterval]`, `io_hideventsystem_open`), so a Mac program hung in `-[NSWindow initWithContentRect:...]`.  `rc.d/wsbsd_macstack` starts this stand-in until a real server exists.
