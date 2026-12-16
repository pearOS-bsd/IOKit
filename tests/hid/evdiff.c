// Differential transcript of the IOHIDEvent API.  Build twice and diff the output:
//   Apple:  cc evdiff.c -framework IOKit -framework CoreFoundation -o evdiff-apple
//   ours:   cc evdiff.c ../../src/hid/IOHIDEvent.c -I../../src/hid -framework CoreFoundation -o evdiff-ours
// Everything printed is deterministic; doubles are printed with 3 decimals (ours stores fixed point
// fields as IOFixed, see docs/IOHID-EVENT.md).
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
typedef struct __IOHIDEvent *R;
extern CFTypeID IOHIDEventGetTypeID(void);
extern R IOHIDEventCreate(CFAllocatorRef, uint32_t, uint64_t, uint32_t);
extern R IOHIDEventCreateCopy(CFAllocatorRef, R);
extern R IOHIDEventCreateWithData(CFAllocatorRef, CFDataRef);
extern CFDataRef IOHIDEventCreateData(CFAllocatorRef, R);
extern CFIndex IOHIDEventGetDataLength(R);
extern CFIndex IOHIDEventReadBytes(R, void *, CFIndex);
extern uint32_t IOHIDEventGetType(R);
extern uint64_t IOHIDEventGetTimeStamp(R);
extern void IOHIDEventSetTimeStamp(R, uint64_t);
extern uint64_t IOHIDEventGetSenderID(R);
extern void IOHIDEventSetSenderID(R, uint64_t);
extern uint32_t IOHIDEventGetEventFlags(R);
extern void IOHIDEventSetEventFlags(R, uint32_t);
extern uint8_t IOHIDEventGetPhase(R);
extern void IOHIDEventSetPhase(R, uint8_t);
extern Boolean IOHIDEventIsAbsolute(R);
extern Boolean IOHIDEventIsRepeat(R);
extern CFArrayRef IOHIDEventGetChildren(R);
extern R IOHIDEventGetParent(R);
extern Boolean IOHIDEventConformsTo(R, uint32_t);
extern R IOHIDEventGetEvent(R, uint32_t);
extern void IOHIDEventAppendEvent(R, R);
extern void IOHIDEventRemoveEvent(R, R);
extern CFStringRef IOHIDEventTypeGetName(uint32_t);
extern const char *IOHIDEventGetTypeString(uint32_t);
extern CFIndex IOHIDEventGetIntegerValue(R, uint32_t);
extern void IOHIDEventSetIntegerValue(R, uint32_t, CFIndex);
extern double IOHIDEventGetFloatValue(R, uint32_t);
extern void IOHIDEventSetFloatValue(R, uint32_t, double);
extern double IOHIDEventGetDoubleValue(R, uint32_t);
extern void IOHIDEventSetDoubleValue(R, uint32_t, double);
extern R IOHIDEventCreateKeyboardEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, Boolean, uint32_t);
extern R IOHIDEventCreateButtonEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t);
extern R IOHIDEventCreateScrollEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateTranslationEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateRelativePointerEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateMouseEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateCollectionEvent(CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateLEDEvent(CFAllocatorRef, uint64_t, uint32_t, uint8_t, uint32_t, uint32_t);
extern R IOHIDEventCreateVendorDefinedEvent(CFAllocatorRef, uint64_t, uint16_t, uint16_t, uint32_t, uint8_t *, CFIndex, uint32_t);
extern R IOHIDEventCreateUnicodeEvent(CFAllocatorRef, uint64_t, uint8_t *, CFIndex, uint32_t, uint32_t);
extern R IOHIDEventCreateUnicodeEventWithQuality(CFAllocatorRef, uint64_t, uint8_t *, CFIndex, uint32_t, double, uint32_t);
extern R IOHIDEventCreateDigitizerEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, double, double, double, double, double, Boolean, Boolean, uint32_t);

extern uint32_t IOHIDEventGetScrollMomentum(R);
extern void IOHIDEventSetScrollMomentum(R, int);
extern uint64_t IOHIDEventGetUInt64Value(R, uint32_t);
extern void IOHIDEventSetUInt64Value(R, uint32_t, uint64_t);
extern Boolean IOHIDEventConformsToWithOptions(R, uint32_t, uint32_t);
extern uint8_t *IOHIDEventGetDataValue(R, uint32_t);
extern void IOHIDEventGetVendorDefinedData(R, uint8_t **, CFIndex *);
extern R IOHIDEventCreateRotationEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateScaleEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateVelocityEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateDigitizerFingerEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double, double, double, double, Boolean, Boolean, uint32_t);
extern R IOHIDEventCreateDigitizerFingerEventWithQuality(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double, double, double, double, double, double, double, double, double, Boolean, Boolean, uint32_t);
typedef struct { double x, y, z; } P3;
extern void IOHIDEventSetRepeat(R, Boolean);
extern R IOHIDEventCreateSwipeEvent(CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateDockSwipeEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double, double);
extern R IOHIDEventCreateNavigationSwipeEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double, double);
extern R IOHIDEventCreateFluidTouchGestureEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double, double);
extern R IOHIDEventCreateBoundaryScrollEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, double, double, double);
extern R IOHIDEventCreateGenericGestureEvent(CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateSymbolicHotKeyEvent(CFAllocatorRef, uint64_t, uint32_t, int, uint32_t);
extern R IOHIDEventCreateForceEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, double, double);
extern R IOHIDEventCreateCollectionEventWithUsage(CFAllocatorRef, uint64_t, uint16_t, uint16_t, uint8_t, uint32_t) __attribute__((weak_import));
extern P3 IOHIDEventGetPosition(R);
extern P3 IOHIDEventGetPositionWithOptions(R, uint32_t);
extern void IOHIDEventSetPosition(R, P3);
extern void IOHIDEventSetPositionWithOptions(R, uint32_t, P3);
extern CFIndex IOHIDEventGetAttributeDataLength(R);
extern void *IOHIDEventGetAttributeDataPtr(R);
extern void IOHIDEventGetAttributeData(R, void *, size_t);
extern void IOHIDEventSetAttributeData(R, void *, size_t);
extern void IOHIDEventGetIntegerMultiple(R, const uint32_t *, CFIndex *, CFIndex);
extern void IOHIDEventSetIntegerMultiple(R, const uint32_t *, const CFIndex *, CFIndex);
extern void IOHIDEventGetFloatMultiple(R, const uint32_t *, double *, CFIndex);
extern void IOHIDEventSetFloatMultiple(R, const uint32_t *, const double *, CFIndex);
extern void IOHIDEventSetDoubleMultiple(R, const uint32_t *, const double *, CFIndex);
extern void IOHIDEventGetUInt64Multiple(R, const uint32_t *, uint64_t *, CFIndex);
extern void IOHIDEventSetUInt64Multiple(R, const uint32_t *, const uint64_t *, CFIndex);
extern void IOHIDEventGetIntegerMultipleWithOptions(R, const uint32_t *, CFIndex *, CFIndex, uint32_t);
extern CFArrayRef IOHIDEventCreateArrayOfEventsWithType(R, uint32_t, uint32_t) __attribute__((weak_import));
extern uint32_t IOHIDEventGetTimeStampType(R);
extern uint64_t IOHIDEventGetTimeStampOfType(R, uint32_t);
extern void IOHIDEventSetTimeStampOfType(R, uint64_t, uint32_t);
extern uint64_t IOHIDEventGetLatency(R, uint32_t);
extern R IOHIDEventCreateProgressEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, double);
extern R IOHIDEventCreateAccelerometerEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateAccelerometerEventWithType(CFAllocatorRef, uint64_t, double, double, double, uint32_t, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateGyroEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateGyroEventWithType(CFAllocatorRef, uint64_t, double, double, double, uint32_t, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateCompassEvent(CFAllocatorRef, uint64_t, double, double, double, uint32_t);
extern R IOHIDEventCreateCompassEventWithType(CFAllocatorRef, uint64_t, double, double, double, uint32_t, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateAmbientLightSensorEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t);
extern R IOHIDEventCreateProximtyEvent(CFAllocatorRef, uint64_t, uint16_t, uint32_t);
extern R IOHIDEventCreateProximtyLevelEvent(CFAllocatorRef, uint64_t, uint16_t, uint32_t, uint32_t);
extern R IOHIDEventCreateProximtyProbabilityEvent(CFAllocatorRef, uint64_t, uint16_t, uint32_t, uint32_t);
extern R IOHIDEventCreateAtmosphericPressureEvent(double, CFAllocatorRef, uint64_t, uint32_t, uint32_t);
extern R IOHIDEventCreateOrientationEvent(double, double, double, CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreatePolarOrientationEvent(double, double, double, CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateQuaternionOrientationEvent(double, double, double, double, CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateDeviceOrientationEventWithUsage(CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateZoomToggleEvent(CFAllocatorRef, uint64_t);
extern R IOHIDEventCreateBrightnessEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint64_t, uint32_t);
extern R IOHIDEventCreateBiometricEvent(double, CFAllocatorRef, uint64_t, uint32_t, uint32_t);
extern R IOHIDEventCreateHeartRateEvent(CFAllocatorRef, uint64_t, uint32_t) __attribute__((weak_import));
extern R IOHIDEventCreateMotionActivtyEvent(double, CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateMotionGestureEvent(double, CFAllocatorRef, uint64_t, uint32_t);
extern R IOHIDEventCreateGameControllerEvent(CFAllocatorRef, uint64_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
extern R IOHIDEventCreateTouchSensitiveButtonEvent(double, double, CFAllocatorRef, uint64_t, uint16_t, uint16_t, int32_t, uint32_t);
extern R IOHIDEventCreateTouchSensitiveButtonEventWithRadius(double, double, double, double, double, double, CFAllocatorRef, uint64_t, uint16_t, uint16_t, uint32_t, int32_t, uint32_t);
extern R IOHIDEventCreateForceStageEvent(double, double, double, double, double, CFAllocatorRef, uint64_t, uint32_t, uint8_t, uint32_t);
static void hex(const char *tag, R e) {
    CFDataRef d = e ? IOHIDEventCreateData(kCFAllocatorDefault, e) : NULL;
    printf("%s: ", tag);
    if (!d) { puts("(null)"); return; }
    const uint8_t *p = CFDataGetBytePtr(d);
    for (CFIndex i = 0; i < CFDataGetLength(d); i++) printf("%02x", p[i]);
    printf(" len=%ld getlen=%ld\n", (long)CFDataGetLength(d), (long)IOHIDEventGetDataLength(e));
    CFRelease(d);
}
static void info(const char *tag, R e) {
    if (!e) { printf("%s: null\n", tag); return; }
    CFArrayRef c = IOHIDEventGetChildren(e);
    printf("%s: type=%u ts=%llu sender=%llu flags=%08x phase=%u abs=%d rep=%d children=%ld parent=%d\n", tag, IOHIDEventGetType(e),
           (unsigned long long)IOHIDEventGetTimeStamp(e), (unsigned long long)IOHIDEventGetSenderID(e), IOHIDEventGetEventFlags(e),
           IOHIDEventGetPhase(e), IOHIDEventIsAbsolute(e), IOHIDEventIsRepeat(e), c ? (long)CFArrayGetCount(c) : -1, IOHIDEventGetParent(e) != NULL);
    hex(tag, e);
}
static int skipNew;   /* EVDIFF_SKIP_NEW=1: Apple's IOKit of this macOS lacks the functions added later (see run-diff.sh) */
int main(void) {
    skipNew = getenv("EVDIFF_SKIP_NEW") != NULL;
    printf("typeid-registered=%d\n", IOHIDEventGetTypeID() != 0);
    for (uint32_t t = 0; t < 48; t++) {
        CFStringRef n = IOHIDEventTypeGetName(t); char b[64] = "?"; if (n) CFStringGetCString(n, b, sizeof b, kCFStringEncodingUTF8);
        const char *ts = IOHIDEventGetTypeString(t);
        R e = IOHIDEventCreate(kCFAllocatorDefault, t, 77, 0);
        printf("type %u name=%s cstr=%s create=%d\n", t, b, ts ? ts : "(null)", e != NULL);
        if (e) { info("create", e); CFRelease(e); }
    }
    R e;
    e = IOHIDEventCreateKeyboardEvent(0, 1000, 0x07, 0x04, 1, 0); info("kbd-a-down", e); CFRelease(e);
    e = IOHIDEventCreateKeyboardEvent(0, 1001, 0x0c, 0xe9, 0, 0x10000); info("kbd-vol-up-rep", e);
    printf("kbd fields: page=%ld usage=%ld down=%ld rep=%ld press=%ld\n", (long)IOHIDEventGetIntegerValue(e, (3<<16)|0), (long)IOHIDEventGetIntegerValue(e, (3<<16)|1), (long)IOHIDEventGetIntegerValue(e, (3<<16)|2), (long)IOHIDEventGetIntegerValue(e, (3<<16)|3), (long)IOHIDEventGetIntegerValue(e, (3<<16)|4)); CFRelease(e);
    e = IOHIDEventCreateButtonEvent(0, 2000, 0x5, 0); info("button", e); CFRelease(e);
    e = IOHIDEventCreateScrollEvent(0, 3000, 1.5, -2.25, 0.125, 0); info("scroll", e);
    printf("scroll vals: %.3f %.3f %.3f\n", IOHIDEventGetFloatValue(e, (6<<16)|0), IOHIDEventGetFloatValue(e, (6<<16)|1), IOHIDEventGetFloatValue(e, (6<<16)|2)); CFRelease(e);
    e = IOHIDEventCreateTranslationEvent(0, 3001, 10, -20.5, 3, 0); info("translation", e); CFRelease(e);
    e = IOHIDEventCreateRelativePointerEvent(0, 4000, 3, -4, 0, 0x1, 0x0, 0); info("ptr-down", e);
    for (long i = 0; e && IOHIDEventGetChildren(e) && i < CFArrayGetCount(IOHIDEventGetChildren(e)); i++) info("  child", (R)CFArrayGetValueAtIndex(IOHIDEventGetChildren(e), i));
    printf("conformsTo button=%d pointer=%d kbd=%d\n", IOHIDEventConformsTo(e, 2), IOHIDEventConformsTo(e, 17), IOHIDEventConformsTo(e, 3));
    R b = IOHIDEventGetEvent(e, 2); printf("GetEvent(button)=%d parentIsE=%d\n", b != NULL, b && IOHIDEventGetParent(b) == e);
    R cp = IOHIDEventCreateCopy(0, e); info("copy", cp); CFRelease(cp);
    CFDataRef d = IOHIDEventCreateData(0, e); R w = IOHIDEventCreateWithData(0, d); info("withdata", w); CFRelease(w); CFRelease(d);
    IOHIDEventSetSenderID(e, 0xabcdef); printf("sender prop: %llx %llx\n", (unsigned long long)IOHIDEventGetSenderID(e), b ? (unsigned long long)IOHIDEventGetSenderID(b) : 0);
    if (b) { IOHIDEventRemoveEvent(e, b); printf("after remove: children=%ld conformsButton=%d parent=%d\n", IOHIDEventGetChildren(e) ? (long)CFArrayGetCount(IOHIDEventGetChildren(e)) : -1, IOHIDEventConformsTo(e, 2), IOHIDEventGetParent(b) != NULL); }
    CFRelease(e);
    e = IOHIDEventCreateRelativePointerEvent(0, 4001, 0, 0, 0, 0x6, 0x3, 0); info("ptr-multi", e);
    for (long i = 0; e && IOHIDEventGetChildren(e) && i < CFArrayGetCount(IOHIDEventGetChildren(e)); i++) info("  child", (R)CFArrayGetValueAtIndex(IOHIDEventGetChildren(e), i));
    CFRelease(e);
    e = IOHIDEventCreateMouseEvent(0, 4002, 1, 1, 0, 0, 0, 0); info("mouse", e); CFRelease(e);
    e = IOHIDEventCreateCollectionEvent(0, 5000, 0); info("collection", e);
    R k = IOHIDEventCreateKeyboardEvent(0, 5001, 7, 0x2c, 1, 0); IOHIDEventAppendEvent(e, k); CFRelease(k);
    R k2 = IOHIDEventCreateLEDEvent(0, 5002, 0, 2, 1, 0); IOHIDEventAppendEvent(e, k2); info("led", k2); CFRelease(k2);
    info("collection+2", e);
    printf("conformsTo kbd=%d led=%d scroll=%d\n", IOHIDEventConformsTo(e, 3), IOHIDEventConformsTo(e, 26), IOHIDEventConformsTo(e, 6));
    CFDataRef cd = IOHIDEventCreateData(0, e); R cw = IOHIDEventCreateWithData(0, cd); info("coll-withdata", cw); CFRelease(cw); CFRelease(cd);
    CFRelease(e);
    e = IOHIDEventCreateLEDEvent(0, 5100, 0x4, 3, 0, 0); info("led-mask", e); CFRelease(e);
    e = IOHIDEventCreateLEDEvent(0, 5101, 0, 3, 0, 0); info("led-off", e); CFRelease(e);
    uint8_t vd[5] = {1, 2, 3, 4, 5};
    e = IOHIDEventCreateVendorDefinedEvent(0, 6000, 0xff00, 0x23, 7, vd, 5, 0); info("vendor", e); CFRelease(e);
    uint8_t un[4] = {0x41, 0, 0x42, 0};
    e = IOHIDEventCreateUnicodeEvent(0, 6100, un, 4, 1, 0); info("unicode", e); CFRelease(e);
    e = IOHIDEventCreateUnicodeEventWithQuality(0, 6101, un, 4, 2, 0.5, 0); info("unicode-q", e); CFRelease(e);
    e = IOHIDEventCreateDigitizerEvent(0, 7000, 2, 1, 2, 0x3, 0x1, 0.25, 0.5, 0.0, 0.75, 0.125, 1, 1, 0); info("digitizer", e);
    printf("digitizer vals: x=%.3f y=%.3f press=%.3f aux=%.3f range=%ld touch=%ld\n", IOHIDEventGetFloatValue(e, (11<<16)|0), IOHIDEventGetFloatValue(e, (11<<16)|1), IOHIDEventGetFloatValue(e, (11<<16)|10), IOHIDEventGetFloatValue(e, (11<<16)|11), (long)IOHIDEventGetIntegerValue(e, (11<<16)|8), (long)IOHIDEventGetIntegerValue(e, (11<<16)|9));
    R f = IOHIDEventCreateDigitizerEvent(0, 7001, 2, 2, 3, 0x2, 0x0, 0.5, 0.5, 0.0, 0.5, 0.0, 1, 0, 0); IOHIDEventAppendEvent(e, f); info("digitizer-child", f); CFRelease(f);
    info("digitizer+child", e); printf("digitizer parent childEventMask=%ld eventMask=%ld\n", (long)IOHIDEventGetIntegerValue(e, (11<<16)|24), (long)IOHIDEventGetIntegerValue(e, (11<<16)|7));
    CFRelease(e);
    e = IOHIDEventCreateRotationEvent(0, 8000, 1.25, 2.5, -3.75, 0); info("rotation", e); CFRelease(e);
    e = IOHIDEventCreateScaleEvent(0, 8001, 1.25, 2.5, -3.75, 0); info("scale", e); CFRelease(e);
    e = IOHIDEventCreateVelocityEvent(0, 8002, 1.25, 2.5, -3.75, 0); info("velocity", e); CFRelease(e);
    e = IOHIDEventCreateScrollEvent(0, 8003, 0, 1, 0, 0);
    for (int m = 0; m < 9; m++) { IOHIDEventSetScrollMomentum(e, m); printf("momentum set %d -> get %u flags %08x\n", m, IOHIDEventGetScrollMomentum(e), IOHIDEventGetEventFlags(e)); }
    CFRelease(e);
    { R v = IOHIDEventCreateVendorDefinedEvent(0, 8100, 0xff00, 0x23, 7, vd, 5, 0); uint8_t *dp = NULL; CFIndex dl = -1;
      IOHIDEventGetVendorDefinedData(v, &dp, &dl); printf("vendor data len=%ld bytes=%d\n", (long)dl, dp ? memcmp(dp, vd, 5) == 0 : -1);
      uint8_t *dv2 = IOHIDEventGetDataValue(v, (1 << 16) | 4); printf("getdatavalue vendor ok=%d\n", dv2 && memcmp(dv2, vd, 5) == 0);
      R c = IOHIDEventCreateCollectionEvent(0, 8101, 0); IOHIDEventAppendEvent(c, v);
      dp = NULL; dl = -1; IOHIDEventGetVendorDefinedData(c, &dp, &dl); printf("vendor in collection len=%ld ok=%d\n", (long)dl, dp && memcmp(dp, vd, 5) == 0);
      printf("conformsWithOptions vendor=%d/%d kbd=%d\n", IOHIDEventConformsToWithOptions(c, 1, 0), IOHIDEventConformsToWithOptions(c, 1, 0xf0000000), IOHIDEventConformsToWithOptions(c, 3, 0));
      CFRelease(c); CFRelease(v);
      R k = IOHIDEventCreateKeyboardEvent(0, 8102, 7, 4, 1, 0); dp = (uint8_t *)1; dl = -1; IOHIDEventGetVendorDefinedData(k, &dp, &dl); printf("vendor in kbd: ptr=%d len=%ld\n", dp != NULL, (long)dl); CFRelease(k);
      R u = IOHIDEventCreateUnicodeEvent(0, 8103, un, 4, 1, 0); uint8_t *up = IOHIDEventGetDataValue(u, (30 << 16) | 3); printf("unicode data ok=%d\n", up && memcmp(up, un, 4) == 0); CFRelease(u); }
    e = IOHIDEventCreateDigitizerFingerEvent(0, 9000, 3, 4, 0x1, 0.1, 0.2, 0.3, 0.4, 0.5, 1, 1, 0); info("finger", e); CFRelease(e);
    e = IOHIDEventCreateDigitizerFingerEventWithQuality(0, 9001, 5, 6, 0x3, 0.1, 0.2, 0.3, 0.4, 0.5, 0.61, 0.62, 0.63, 0.64, 0.65, 1, 0, 0x100);
    info("finger-q", e); for (int i = 0; i < 32; i++) printf("  f%d=%.3f", i, IOHIDEventGetFloatValue(e, (11 << 16) | i)); puts(""); CFRelease(e);
    e = IOHIDEventCreateSwipeEvent(0, 9100, 0x5); printf("swipe: type=%u mask=%ld (options are uninitialised on the Mac: not compared)\n", IOHIDEventGetType(e), (long)IOHIDEventGetIntegerValue(e, (16<<16)|0)); CFRelease(e);
    e = IOHIDEventCreateDockSwipeEvent(0, 9101, 0x3, 2, 0, 0.5, 0.25, -0.75); info("dockswipe", e); CFRelease(e);
    e = IOHIDEventCreateNavigationSwipeEvent(0, 9102, 0x3, 2, 0x100, 0.5, 0.25, -0.75); info("navswipe", e); CFRelease(e);
    e = IOHIDEventCreateFluidTouchGestureEvent(0, 9103, 4, 7, 0, 0.5, 0.25, -0.75); info("fluidtouch", e); CFRelease(e);
    e = IOHIDEventCreateBoundaryScrollEvent(0, 9104, 4, 0, 0.5, 0.25, -0.75); info("boundaryscroll", e); CFRelease(e);
    e = IOHIDEventCreateGenericGestureEvent(0, 9105, 9); printf("genericgesture: type=%u gesture=%ld (options not compared)\n", IOHIDEventGetType(e), (long)IOHIDEventGetIntegerValue(e, (39<<16)|1)); CFRelease(e);
    e = IOHIDEventCreateSymbolicHotKeyEvent(0, 9106, 36, 1, 0); info("hotkey-down", e); CFRelease(e);
    e = IOHIDEventCreateSymbolicHotKeyEvent(0, 9107, 36, 0, 0x10000); info("hotkey-up", e); CFRelease(e);
    e = IOHIDEventCreateForceEvent(0, 9108, 2, 1, 0, 0.75, 0.5); info("force", e); CFRelease(e);
    if (!skipNew) { e = IOHIDEventCreateCollectionEventWithUsage(0, 9109, 0xff00, 5, 1, 0); info("collection-usage", e); CFRelease(e); }
    e = IOHIDEventCreateKeyboardEvent(0, 9110, 7, 4, 1, 0); IOHIDEventSetRepeat(e, 0); info("kbd-repeat", e); CFRelease(e);
    { R tr = IOHIDEventCreateTranslationEvent(0, 9111, 1.5, 2.5, 3.5, 0); P3 p = IOHIDEventGetPosition(tr); printf("pos translation %.3f %.3f %.3f\n", p.x, p.y, p.z);
      P3 q = { 4.5, 5.5, 6.5 }; IOHIDEventSetPosition(tr, q); p = IOHIDEventGetPosition(tr); printf("pos translation after set %.3f %.3f %.3f\n", p.x, p.y, p.z); CFRelease(tr);
      R sc = IOHIDEventCreateScrollEvent(0, 9112, 1, 2, 3, 0); IOHIDEventSetPositionWithOptions(sc, 0, q); p = IOHIDEventGetPositionWithOptions(sc, 0); printf("pos scroll %.3f %.3f %.3f\n", p.x, p.y, p.z); CFRelease(sc);
      R kb = IOHIDEventCreateKeyboardEvent(0, 9113, 7, 4, 1, 0); p = IOHIDEventGetPosition(kb); printf("pos kbd %.3f %.3f %.3f\n", p.x, p.y, p.z); CFRelease(kb);
      R pc = IOHIDEventCreateRelativePointerEvent(0, 9114, 1, 2, 3, 1, 0, 0); p = IOHIDEventGetPosition(pc); printf("pos pointer %.3f %.3f %.3f\n", p.x, p.y, p.z);
      R cc = IOHIDEventCreateCollectionEvent(0, 9115, 0); R dz = IOHIDEventCreateDigitizerEvent(0, 9116, 2, 1, 2, 3, 0, 0.5, 0.25, 0.125, 0, 0, 1, 1, 0); IOHIDEventAppendEvent(cc, dz);
      p = IOHIDEventGetPositionWithOptions(cc, 0); printf("pos collection(0) %.3f %.3f %.3f\n", p.x, p.y, p.z); p = IOHIDEventGetPositionWithOptions(cc, 0x1); printf("pos collection(1) %.3f %.3f %.3f\n", p.x, p.y, p.z);
      CFRelease(cc); CFRelease(dz); CFRelease(pc); }
    { e = IOHIDEventCreateKeyboardEvent(0, 9200, 7, 4, 1, 0); uint8_t ad[5] = {9, 8, 7, 6, 5}; IOHIDEventSetAttributeData(e, ad, 5);
      printf("attr len=%ld\n", (long)IOHIDEventGetAttributeDataLength(e)); uint8_t back[8] = {0}; IOHIDEventGetAttributeData(e, back, 8); for (int i = 0; i < 8; i++) printf("%02x", back[i]); puts("");
      info("with-attr", e); CFDataRef d2 = IOHIDEventCreateData(0, e); R w2 = IOHIDEventCreateWithData(0, d2); info("with-attr-roundtrip", w2); printf("attr after roundtrip len=%ld\n", (long)IOHIDEventGetAttributeDataLength(w2)); CFRelease(w2); CFRelease(d2);
      IOHIDEventSetAttributeData(e, NULL, 0); printf("attr cleared len=%ld\n", (long)IOHIDEventGetAttributeDataLength(e)); CFRelease(e); }
    { e = IOHIDEventCreateTranslationEvent(0, 9201, 1, 2, 3, 0); uint32_t fl[3] = {(4 << 16) | 0, (4 << 16) | 1, (4 << 16) | 2}; CFIndex iv3[3] = {7, 8, 9}, ov[3]; double dv3[3] = {1.5, 2.5, 3.5}, od[3]; uint64_t uv[3] = {11, 12, 13}, ou[3];
      IOHIDEventSetIntegerMultiple(e, fl, iv3, 3); IOHIDEventGetIntegerMultiple(e, fl, ov, 3); printf("multi int %ld %ld %ld\n", (long)ov[0], (long)ov[1], (long)ov[2]);
      IOHIDEventSetFloatMultiple(e, fl, dv3, 3); IOHIDEventGetFloatMultiple(e, fl, od, 3); printf("multi float %.3f %.3f %.3f\n", od[0], od[1], od[2]);
      IOHIDEventSetDoubleMultiple(e, fl, dv3, 3); IOHIDEventSetUInt64Multiple(e, fl, uv, 3); IOHIDEventGetUInt64Multiple(e, fl, ou, 3); printf("multi u64 %llu %llu %llu\n", ou[0], ou[1], ou[2]);
      IOHIDEventGetIntegerMultipleWithOptions(e, fl, ov, 3, 0xf0000000); printf("multi int opts %ld %ld %ld\n", (long)ov[0], (long)ov[1], (long)ov[2]); CFRelease(e); }
    if (!skipNew)
    { R c = IOHIDEventCreateCollectionEvent(0, 9202, 0); R k1 = IOHIDEventCreateKeyboardEvent(0, 9203, 7, 4, 1, 0); R k2 = IOHIDEventCreateKeyboardEvent(0, 9204, 7, 5, 1, 0x10000); R l1 = IOHIDEventCreateLEDEvent(0, 9205, 1, 1, 1, 0);
      IOHIDEventAppendEvent(c, k1); IOHIDEventAppendEvent(c, l1); IOHIDEventAppendEvent(c, k2);
      CFArrayRef a1 = IOHIDEventCreateArrayOfEventsWithType(c, 3, 0xf0000000); printf("array kbd(all)=%ld\n", a1 ? (long)CFArrayGetCount(a1) : -1);
      CFArrayRef a2 = IOHIDEventCreateArrayOfEventsWithType(c, 3, 0x10000); printf("array kbd(repeat)=%ld\n", a2 ? (long)CFArrayGetCount(a2) : -1);
      CFArrayRef a3 = IOHIDEventCreateArrayOfEventsWithType(c, 6, 0xf0000000); printf("array scroll=%ld\n", a3 ? (long)CFArrayGetCount(a3) : -1);
      CFArrayRef a4 = IOHIDEventCreateArrayOfEventsWithType(c, 37, 0xf0000000); printf("array collection=%ld\n", a4 ? (long)CFArrayGetCount(a4) : -1);
      CFArrayRef a5 = IOHIDEventCreateArrayOfEventsWithType(c, 3, 0); printf("array kbd(0)=%ld\n", a5 ? (long)CFArrayGetCount(a5) : -1);
      CFRelease(c); CFRelease(k1); CFRelease(k2); CFRelease(l1); }
    { e = IOHIDEventCreateKeyboardEvent(0, 123456789, 7, 4, 1, 0); printf("tstype=%u ts0=%llu ts2=%llu\n", IOHIDEventGetTimeStampType(e), (unsigned long long)IOHIDEventGetTimeStampOfType(e, 0), (unsigned long long)IOHIDEventGetTimeStampOfType(e, 2));
      IOHIDEventSetTimeStampOfType(e, 5000, 0); printf("set type0: tstype=%u ts=%llu\n", IOHIDEventGetTimeStampType(e), (unsigned long long)IOHIDEventGetTimeStamp(e));
      printf("latency in the past >0: %d, scale ratio ok: %d\n", IOHIDEventGetLatency(e, 1000) > 0, IOHIDEventGetLatency(e, 1000) / 1000 <= IOHIDEventGetLatency(e, 1000000) + 2); CFRelease(e); }
    e = IOHIDEventCreateProgressEvent(0, 9302, 5, 0, 42.75); info("progress", e); CFRelease(e);
    // sensor and device events (decompiled creators; the bytes and getters are compared with Apple's)
    { double nan = __builtin_nan(""); R t;
#define SENS(tag, expr) t = expr; info(tag, t); if (t) CFRelease(t)
      SENS("accel", IOHIDEventCreateAccelerometerEvent(0, 9400, 0.5, -1.25, 9.75, 0));
      SENS("accel-t", IOHIDEventCreateAccelerometerEventWithType(0, 9401, 0.5, nan, 9.75, 3, 4, 5, 0x10000));
      SENS("gyro", IOHIDEventCreateGyroEvent(0, 9402, 1.5, 2.5, -3.5, 0));
      SENS("gyro-t", IOHIDEventCreateGyroEventWithType(0, 9403, 1.5, 2.5, -3.5, 6, 7, 8, 0));
      SENS("compass", IOHIDEventCreateCompassEvent(0, 9404, 10.5, 20.25, -30.125, 0));
      SENS("compass-t", IOHIDEventCreateCompassEventWithType(0, 9405, 10.5, 20.25, -30.125, 1, 2, 3, 0));
      SENS("als", IOHIDEventCreateAmbientLightSensorEvent(0, 9406, 1234, 0));
      SENS("prox", IOHIDEventCreateProximtyEvent(0, 9407, 5, 0));
      SENS("prox-level", IOHIDEventCreateProximtyLevelEvent(0, 9408, 5, 77, 0));
      SENS("prox-prob", IOHIDEventCreateProximtyProbabilityEvent(0, 9409, 5, 88, 0));
      SENS("pressure", IOHIDEventCreateAtmosphericPressureEvent(101.325, 0, 9410, 9, 0));
      SENS("orient", IOHIDEventCreateOrientationEvent(0.25, 0.5, 0.75, 0, 9411, 0));
      SENS("orient-polar", IOHIDEventCreatePolarOrientationEvent(0.25, nan, 0.75, 0, 9412, 0));
      SENS("orient-quat", IOHIDEventCreateQuaternionOrientationEvent(0.1, 0.2, 0.3, 0.4, 0, 9413, 0));
      SENS("orient-usage", IOHIDEventCreateDeviceOrientationEventWithUsage(0, 9414, 0x42));
      SENS("zoom", IOHIDEventCreateZoomToggleEvent(0, 9415));
      SENS("brightness", IOHIDEventCreateBrightnessEvent(0, 9416, 11, 22, 0x1122334455667788ull, 0));
      SENS("biometric", IOHIDEventCreateBiometricEvent(0.75, 0, 9417, 4, 0));
      if (!skipNew && IOHIDEventCreateHeartRateEvent) SENS("heartrate", IOHIDEventCreateHeartRateEvent(0, 9418, 72));
      SENS("motion-activity", IOHIDEventCreateMotionActivtyEvent(0.5, 0, 9419, 3));
      SENS("motion-gesture", IOHIDEventCreateMotionGestureEvent(0.5, 0, 9420, 2));
      SENS("gamecontroller", IOHIDEventCreateGameControllerEvent(0, 9421, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 0));
      SENS("tsb", IOHIDEventCreateTouchSensitiveButtonEvent(1.5, 2.5, 0, 9422, 0xff00, 0x12, 1, 0));
      SENS("tsb-radius", IOHIDEventCreateTouchSensitiveButtonEventWithRadius(1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 0, 9423, 0xff00, 0x13, 9, 1, 0));
      SENS("forcestage", IOHIDEventCreateForceStageEvent(1.5, 2.5, 3.5, 4.5, 5.5, 0, 9424, 2, 1, 0)); }
    // flags, phase, timestamp
    e = IOHIDEventCreate(0, 3, 10, 0x01000000); info("flags0", e);
    IOHIDEventSetPhase(e, 0x42); IOHIDEventSetEventFlags(e, IOHIDEventGetEventFlags(e) | 0x10000); IOHIDEventSetTimeStamp(e, 99); info("flags1", e); CFRelease(e);
    // field round trips
    static const long iv[] = {-1, 0, 1, 0x5a, 70000, -70000};
    static const double dv[] = {0.5, -1.5, 123.456, 1000000.25, 0.0};
    for (uint32_t t = 0; t < 44; t++) {
        for (int i = 0; i < 40; i++) {
            uint32_t field = (t << 16) | i;
            R x = IOHIDEventCreate(0, t, 1, 0); if (!x) break;
            if (i == 0) hex("probe-zero", x);
            CFRelease(x);
            for (unsigned k = 0; k < sizeof iv / sizeof *iv; k++) {
                x = IOHIDEventCreate(0, t, 1, 0);
                IOHIDEventSetIntegerValue(x, field, iv[k]);
                CFDataRef dd = IOHIDEventCreateData(0, x); const uint8_t *p = CFDataGetBytePtr(dd);
                uint32_t h = 2166136261u; for (CFIndex q = 0; q < CFDataGetLength(dd); q++) h = (h ^ p[q]) * 16777619u;
                printf("seti %u.%d %ld -> geti=%ld getd=%.3f getu=%llu hash=%08x\n", t, i, iv[k], (long)IOHIDEventGetIntegerValue(x, field), IOHIDEventGetDoubleValue(x, field), (unsigned long long)IOHIDEventGetUInt64Value(x, field), h);
                IOHIDEventSetUInt64Value(x, field, (uint64_t)iv[k]);
                CFRelease(dd); CFRelease(x);
            }
            for (unsigned k = 0; k < sizeof dv / sizeof *dv; k++) {
                x = IOHIDEventCreate(0, t, 1, 0);
                IOHIDEventSetDoubleValue(x, field, dv[k]);
                CFDataRef dd = IOHIDEventCreateData(0, x); const uint8_t *p = CFDataGetBytePtr(dd);
                uint32_t h = 2166136261u; for (CFIndex q = 0; q < CFDataGetLength(dd); q++) h = (h ^ p[q]) * 16777619u;
                printf("setd %u.%d %.3f -> geti=%ld getd=%.3f getf=%.3f hash=%08x\n", t, i, dv[k], (long)IOHIDEventGetIntegerValue(x, field), IOHIDEventGetDoubleValue(x, field), IOHIDEventGetFloatValue(x, field), h);
                CFRelease(dd); CFRelease(x);
            }
        }
    }
    return 0;
}
