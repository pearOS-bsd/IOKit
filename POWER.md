# IOPMrootDomain: what a Mac program needs from the system for sleep and wake notifications

Status (2026-12-24): pieces 1 and 2 (registry nodes, the root domain opens and takes the calls) are in `darwinator`; piece 3 (sleep and wake messages) is not built.
Proposal of 2026-12-23:  Written for the legacy `securityd` (Security repository), whose power watcher is inert on pearOS because the call below fails; the same
call is made by many other Mac programs (loginwindow, WindowServer, powerd clients, Dock, every app that wants to know about sleep).  Nothing here is built yet.

## The call

`IORegisterForSystemPower(refcon, &port, callback, &notifier)` (`upstream/IOKitUser/pwr_mgt.subproj/IOPMLib.c`, line 271, Apple's own source; the code in the
shared cache is the same).  Step by step:

1. `IORegistryEntryFromPath(kIOMainPortDefault, "IOPower:/IOPowerConnection/IOPMrootDomain")`: a path in the **IOPower plane** (`kIOPowerPlane` = `"IOPower"`).
2. `IOServiceOpen(root, mach_task_self(), 0, &connect)`: the user client of the root domain, class `RootDomainUserClient` (the Mac's registry entry has
   `"IOUserClientClass" = "RootDomainUserClient"`).  `connect` is the "kernel port" that the caller later gives to `IOAllowPowerChange`.
3. `IOServiceAddInterestNotification(port, root, "IOAppPowerStateInterest", callback, refcon, &notifier)`: type `kIOAppPowerStateInterest`
   (`xnu/iokit/IOKit/IOKitKeys.h`: `"IOAppPowerStateInterest"`).  Messages arrive on the notification port as `IOServiceInterestContent` and call `callback(refcon, service,
   messageType, messageArgument)`.
4. The program answers `kIOMessageCanSystemSleep` and `kIOMessageSystemWillSleep` with `IOAllowPowerChange(connect, (intptr_t)messageArgument)`
   = `IOConnectCallScalarMethod(connect, kPMAllowPowerChange /* 3 */, &notificationID, 1, NULL, NULL)` (`xnu/iokit/IOKit/pwr_mgt/IOPMLibDefs.h`; `IOCancelPowerChange` is
   selector 4).  The system waits for the answers (30 s) before it goes to sleep.

Messages (`xnu/iokit/IOKit/IOMessage.h`, `iokit_common_msg(n)` = `0xe0000000 | n`): `kIOMessageCanSystemSleep` 0x270, `kIOMessageSystemWillNotSleep` 0x290,
`kIOMessageSystemWillSleep` 0x280, `kIOMessageSystemWillPowerOn` 0x320, `kIOMessageSystemHasPoweredOn` 0x300.

## What the Mac has (observed on macOS 26.7.2, `ioreg -p IOPower`, `ioreg -c IOPMrootDomain -r`)

```
+-o Root  <class IORegistryEntry>
  +-o IORootParent  <class IORootParent>
    +-o IOPowerConnection  <class IOPowerConnection>
+-o IOPMrootDomain  <class IOPMrootDomain, registered, matched, active>
      "IOUserClientClass" = "RootDomainUserClient"
      "IOPowerManagement" = {"CurrentPowerState"=4,"MaxPowerState"=4,"CapabilityFlags"=2,...}
      "System Capabilities" = 15, "IOSleepSupported" = Yes, "IOPMUserIsActive" = Yes, "SleepDisabled" = No, "BootSessionUUID" = "...", "Supported Features" = {...}
      "IOAppPowerStateInterest" / "IOPriorityPowerStateInterest" / "IOGeneralInterest" = (not serialisable)
```
The root domain is a child of an `IOPowerConnection` below `IORootParent` in the IOPower plane (and a service in the IOService plane).

## What pearOS has

The IOKit client side is Apple's (`IOKit.framework` of the shared cache); the kernel half of the registry is `darwinator`, `src/mach_ipc.c`: the table `io_nodes` (about line 3052,
IOSurfaceRoot, display and storage nodes), `io_registry_entry_from_path` (MIG id 2809: "IOService:/" and the node names only), `io_service_open_extended` (user clients; IOSurfaceRoot has
one), `io_service_add_interest_notification_64` (id 2869: answers with an object that never fires).  So step 1 fails (no IOPower plane, no `IOPMrootDomain`), and Apple's `IOPowerWatcher`
(`libsecurity_utilities/lib/powerwatch.cpp`) throws, so securityd's `Server` cannot even be made; the copy in `Security/src/securityd/powerwatch.cpp` stays inert instead.

## Done (2027-01-02)

Pieces 2 and 3 below are in `darwinator`: the user client's allow, cancel and sleep selectors, and the notifications from the
`power_suspend_early` / `power_resume` event handlers (`src/mach_ipc.c`, "Sleep and wake").  There is no `CanSystemSleep` (no idle
sleep).  The test is `darwinator/tests/mac/sleepnotify.c`.  The text below is the plan as it was written before.

## Proposal (three pieces, smallest first)

1. **Registry nodes** in `darwinator` (`io_nodes`): `IORootParent` -> `IOPowerConnection` -> `IOPMrootDomain` in the IOPower plane, with the properties above (`IOUserClientClass`,
   `IOSleepSupported`, `System Capabilities`, `IOPMUserIsActive`, `BootSessionUUID` from `kern.bootsessionuuid`).  `io_registry_entry_from_path` learns the `IOPower:` prefix.  Result: step 1 and
   every program that only reads the root domain's properties (`pmset -g`, `IOPMCopyUserActivityLevel`, `IOPMCopyPowerStateInfo`) work.
2. **The user client** `RootDomainUserClient`: `io_service_open_extended` on that node returns a connection; `io_connect_method` selectors 3 (allow) and 4 (cancel) take one scalar and
   answer success; 2 (`kPMSleepSystem`) asks the kernel to suspend (below); the others answer `kIOReturnUnsupported` like the Mac does for what a client may not call.  Step 2 and the
   acknowledgements work.
3. **Notifications**: `io_service_add_interest_notification_64` with type `IOAppPowerStateInterest` on the root domain registers the port; the kernel sends the messages above when FreeBSD
   suspends or resumes.  FreeBSD tells userland through `devd` (`system=kernel subsystem=power type=suspend|resume`, from `acpi`'s `power_pm_suspend`) and through the `EVENTHANDLER`
   `power_suspend_early` / `power_resume` in the kernel, which darwinator can hook directly: send `CanSystemSleep` (an id, wait up to 30 s for the answers of the registered clients),
   `SystemWillSleep` (same), and after resume `SystemWillPowerOn` then `SystemHasPoweredOn`.  An idle timer is not needed for the first version: only a suspend that the machine really does.

A test for each piece belongs in `tests/` of this repository (a program that calls `IORegisterForSystemPower`, prints the messages and answers them) plus a differential run on the
Mac VM (`pmset sleepnow` is not usable in the VM; `IOPMSleepSystem` is, and the lab VM can trigger the same through `kPMSleepSystem`).

## What securityd needs from it

`Security/src/securityd/powerwatch.cpp` (a copy of Apple's file, "Modified for pearOS") keeps Apple's logic; once piece 1 and 2 and 3 exist the modification is removed and Apple's file
is used as it is: `systemWillSleep` locks every keychain of a session that has "lock on sleep" set (`Session::processSystemSleep`, the data-protection `kb_lock`), `systemIsWaking` and
`systemWillPowerDown` follow (`Server::...`).  Until then no sleep event arrives and the lock-on-sleep feature is idle (documented in `docs/development/SECURITYD-LEGACY.md`).
