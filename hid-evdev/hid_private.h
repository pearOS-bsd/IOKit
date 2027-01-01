/* SPDX-License-Identifier: BSD-2-Clause
 * The functions of Apple's IOKit.framework the SDK does not declare (signatures: docs development/IOHID-EVENT.md, and the decompile of macOS 26.7.2 for the virtual service). */
#ifndef PEAR_HID_PRIVATE_H
#define PEAR_HID_PRIVATE_H
#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <mach/mach_time.h>
#include <stdint.h>

typedef struct __IOHIDEvent *IOHIDEventRef;
typedef struct __IOHIDEventSystemClient *IOHIDEventSystemClientRef;
typedef struct __IOHIDServiceClient *IOHIDVirtualServiceClientRef;
struct pear_vs_callbacks { void *fn[10]; };		/* all empty: the properties are given at creation */

enum { PEAR_HID_KEYBOARD = 3, PEAR_HID_SCROLL = 6, PEAR_HID_POINTER = 17 };	/* IOHIDEventType */
#define PEAR_HID_FIELD(type, n) ((uint32_t)(type) << 16 | (n))
#define PEAR_HID_OPTION_ABSOLUTE 1u

extern IOHIDEventRef IOHIDEventCreateKeyboardEvent(CFAllocatorRef, uint64_t ts, uint32_t page, uint32_t usage, Boolean down, uint32_t options);
extern IOHIDEventRef IOHIDEventCreateRelativePointerEvent(CFAllocatorRef, uint64_t ts, double x, double y, double z, uint32_t buttons, uint32_t oldButtons, uint32_t options);
extern IOHIDEventRef IOHIDEventCreateScrollEvent(CFAllocatorRef, uint64_t ts, double x, double y, double z, uint32_t options);
extern void IOHIDEventSetRepeat(IOHIDEventRef, Boolean);
extern IOHIDEventRef IOHIDEventCreateScaleEvent(CFAllocatorRef, uint64_t ts, double x, double y, double z, uint32_t options);
extern IOHIDEventRef IOHIDEventCreateRotationEvent(CFAllocatorRef, uint64_t ts, double x, double y, double z, uint32_t options);
extern void IOHIDEventSetPhase(IOHIDEventRef, uint8_t);
extern uint8_t IOHIDEventGetPhase(IOHIDEventRef);
extern void IOHIDEventSetScrollMomentum(IOHIDEventRef, int32_t);
extern uint32_t IOHIDEventGetScrollMomentum(IOHIDEventRef);
extern uint32_t IOHIDEventGetType(IOHIDEventRef);
extern long IOHIDEventGetIntegerValue(IOHIDEventRef, uint32_t field);
extern double IOHIDEventGetFloatValue(IOHIDEventRef, uint32_t field);
extern Boolean IOHIDEventIsAbsolute(IOHIDEventRef);
extern Boolean IOHIDEventIsRepeat(IOHIDEventRef);

extern IOHIDEventSystemClientRef IOHIDEventSystemClientCreateWithType(CFAllocatorRef, uint32_t type, CFDictionaryRef);
extern void IOHIDEventSystemClientSetDispatchQueue(IOHIDEventSystemClientRef, dispatch_queue_t);
extern void IOHIDEventSystemClientActivate(IOHIDEventSystemClientRef);
extern IOHIDVirtualServiceClientRef IOHIDVirtualServiceClientCreateWithCallbacks(IOHIDEventSystemClientRef, CFDictionaryRef, const struct pear_vs_callbacks *, void *target, void *refcon);
extern Boolean IOHIDVirtualServiceClientDispatchEvent(IOHIDVirtualServiceClientRef, IOHIDEventRef);
extern void IOHIDVirtualServiceClientRemove(IOHIDVirtualServiceClientRef);
#endif
