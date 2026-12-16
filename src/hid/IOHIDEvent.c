/*
 * IOHIDEvent: the event object of IOKit's HID event system (IOKit.framework, IOHIDEvent*).
 *
 * Apple does not publish the user space implementation (IOKitUser/hid.subproj/IOHIDEvent.c is an empty
 * stub in every release).  This file is written from what the Mac does: the field table
 * (IOHIDEventFieldTable.inc) is generated from a probe run against Apple's IOKit
 * (tests/hid/probe-layout.c, tools/hid/gen-field-table.py), the creators and the tree rules from
 * the decompiled behaviour and from tests/hid/evdiff.c run against both implementations.
 * Documentation of the evidence: docs/IOHID-EVENT.md.
 *
 * Copyright (c) pearOS contributors.  BSD-2-Clause.
 */
#include <CoreFoundation/CoreFoundation.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>

typedef struct __IOHIDEvent *IOHIDEventRef;
typedef uint32_t IOHIDEventType;
typedef uint32_t IOHIDEventField;
typedef uint32_t IOOptionBits;
typedef double IOHIDFloat;
void IOHIDEventSetAttributeData(struct __IOHIDEvent *e, void *data, size_t length);

enum {
    kEvtNull = 0, kEvtVendorDefined = 1, kEvtButton = 2, kEvtKeyboard = 3, kEvtTranslation = 4,
    kEvtScroll = 6, kEvtDigitizer = 11, kEvtPointer = 17, kEvtLED = 26, kEvtUnicode = 30,
    kEvtCollection = 37, kEvtTypeCount = 44
};
enum { kOptAbsolute = 0x1, kOptCollection = 0x2, kOptRepeat = 0x10000, kOptZero = 0x800000, kOptPhaseMask = 0xff000000 };

/* The CoreFoundation runtime SPI (CFRuntime.h of the CF open source; exported by Apple's CF as well). */
typedef struct { uintptr_t _cfisa; uint8_t _cfinfo[4]; uint32_t _rc; } EvtRuntimeBase;
typedef struct {
    CFIndex version;
    const char *className;
    void (*init)(CFTypeRef);
    CFTypeRef (*copy)(CFAllocatorRef, CFTypeRef);
    void (*finalize)(CFTypeRef);
    Boolean (*equal)(CFTypeRef, CFTypeRef);
    CFHashCode (*hash)(CFTypeRef);
    CFStringRef (*copyFormattingDesc)(CFTypeRef, CFDictionaryRef);
    CFStringRef (*copyDebugDesc)(CFTypeRef);
    void (*reclaim)(CFTypeRef);
    uint32_t (*refcount)(intptr_t, CFTypeRef);
} EvtRuntimeClass;
extern CFTypeID _CFRuntimeRegisterClass(const EvtRuntimeClass *cls);
extern CFTypeRef _CFRuntimeCreateInstance(CFAllocatorRef, CFTypeID, CFIndex extra, unsigned char *category);

struct __IOHIDEvent {
    EvtRuntimeBase base;
    uint64_t timeStamp;
    uint64_t senderID;
    uint64_t typeMask;
    CFMutableArrayRef children;
    struct __IOHIDEvent *parent;
    uint32_t datalen;
    void *attrData;             /* attribute data (queue element attributes), length rounded up to 4 */
    uint32_t attrLen;
    uint8_t tsContinuous;       /* the time stamp is in continuous time */
    uint32_t createOptions;     /* options at creation: the queue element keeps them
                                 * when the event flags are changed later */
    uint32_t shadowValid;       /* bit n: shadow[n] holds the exact value of the n-th IOFixed field (the Mac
                                 * keeps doubles in memory and converts on the wire; see docs/IOHID-EVENT.md) */
    double shadow[32];
    uint8_t data[];             /* the event as it is on the wire: size, type, options, depth, fields */
};

#include "IOHIDEventFieldTable.inc"

#define EVT_DATA(e) ((e)->data)
#define EVT_U32(e, o) (*(uint32_t *)(void *)(EVT_DATA(e) + (o)))
#define EVT_TYPE(e) EVT_U32(e, 4)
#define EVT_OPTIONS(e) EVT_U32(e, 8)

static CFTypeID gEventTypeID;
static pthread_once_t gEventOnce = PTHREAD_ONCE_INIT;

static void EventFinalize(CFTypeRef cf) {
    IOHIDEventRef e = (IOHIDEventRef)cf;
    if (e->children) {
        CFIndex n = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < n; i++) {
            IOHIDEventRef c = (IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i);
            if (c) c->parent = NULL;
        }
        CFRelease(e->children);
        e->children = NULL;
    }
    free(e->attrData);
    e->attrData = NULL;
}
static CFStringRef EventCopyDebugDesc(CFTypeRef cf);
static void EventRegister(void) {
    static const EvtRuntimeClass cls = {
        0, "IOHIDEvent", NULL, NULL, EventFinalize, NULL, NULL, NULL, EventCopyDebugDesc, NULL, NULL
    };
    gEventTypeID = _CFRuntimeRegisterClass(&cls);
}
CFTypeID IOHIDEventGetTypeID(void) {
    pthread_once(&gEventOnce, EventRegister);
    return gEventTypeID;
}

static int TypeKnown(uint32_t type) {
    return type < kEvtTypeCount && kEventTypeTable[type].copylen != 0;
}

/* ---- creation ------------------------------------------------------------------------------ */

/* __IOHIDEventCreate: the generic constructor; `size` is the size of the event data. */
IOHIDEventRef _IOHIDEventCreate(CFAllocatorRef allocator, size_t size, IOHIDEventType type, uint64_t timeStamp,
                                IOOptionBits options) {
    if (type >= 64 || size < 16) return NULL;
    IOHIDEventRef e = (IOHIDEventRef)_CFRuntimeCreateInstance(allocator, IOHIDEventGetTypeID(),
                                                              (CFIndex)(sizeof(struct __IOHIDEvent) - sizeof(EvtRuntimeBase) + size), NULL);
    if (!e) return NULL;
    memset((char *)e + sizeof(EvtRuntimeBase), 0, sizeof(struct __IOHIDEvent) - sizeof(EvtRuntimeBase) + size);
    e->datalen = (uint32_t)size;
    e->createOptions = options;
    e->timeStamp = timeStamp;
    e->typeMask = 1ULL << type;
    EVT_U32(e, 0) = (uint32_t)size;
    EVT_U32(e, 4) = type;
    EVT_U32(e, 8) = options;
    return e;
}

IOHIDEventRef IOHIDEventCreate(CFAllocatorRef allocator, IOHIDEventType type, uint64_t timeStamp, IOOptionBits options) {
    if (!TypeKnown(type)) return NULL;
    IOHIDEventRef e = _IOHIDEventCreate(allocator, kEventTypeTable[type].copylen, type, timeStamp, options);
    if (e) EVT_U32(e, 0) = kEventTypeTable[type].sizefield;
    return e;
}

/* ---- field access -------------------------------------------------------------------------- */

static const typeof(kEventFieldTable[0]) *FindField(uint32_t type, uint32_t index) {
    for (size_t i = 0; i < sizeof kEventFieldTable / sizeof kEventFieldTable[0]; i++)
        if (kEventFieldTable[i].type == type && kEventFieldTable[i].index == index) return &kEventFieldTable[i];
    return NULL;
}

IOHIDEventRef IOHIDEventGetEventWithOptions(IOHIDEventRef event, IOHIDEventType type, IOOptionBits options) {
    (void)options;
    if (!event) return NULL;
    if (EVT_TYPE(event) == type) return event;
    if ((event->typeMask >> (type & 63)) & 1 && event->children) {
        CFIndex n = CFArrayGetCount(event->children);
        for (CFIndex i = 0; i < n; i++) {
            IOHIDEventRef r = IOHIDEventGetEventWithOptions((IOHIDEventRef)CFArrayGetValueAtIndex(event->children, i), type, options);
            if (r) return r;
        }
    }
    return NULL;
}
IOHIDEventRef IOHIDEventGetEvent(IOHIDEventRef event, IOHIDEventType type) {
    return IOHIDEventGetEventWithOptions(event, type, 0xf0000000);
}

static uint64_t LoadLE(const uint8_t *p, unsigned w) {
    uint64_t v = 0;
    for (unsigned i = 0; i < w; i++) v |= (uint64_t)p[i] << (8 * i);
    return v;
}
static void StoreLE(uint8_t *p, unsigned w, uint64_t v) {
    for (unsigned i = 0; i < w; i++) p[i] = (uint8_t)(v >> (8 * i));
}

typedef typeof(kEventFieldTable[0]) FieldRow;
/* The digitizer's orientation union: which fields exist depends on orientationType (wire offset 64):
 * 0 tilt (13, 14), 1 polar (15 altitude, 16 azimuth, 17 quality, 18 density, 20 major, 21 minor radius),
 * 2 quality (17 quality, 18 density, 19 irregularity, 20 major, 21 minor radius, 26 accuracy). */
static const FieldRow kOrientationFields[] = {
    { 11, 13, 5, 68, 4, 0 }, { 11, 14, 5, 72, 4, 0 },
    { 11, 15, 5, 68, 4, 0 }, { 11, 16, 5, 72, 4, 0 }, { 11, 17, 5, 76, 4, 0 }, { 11, 18, 5, 80, 4, 0 }, { 11, 20, 5, 84, 4, 0 }, { 11, 21, 5, 88, 4, 0 },
    { 11, 17, 5, 68, 4, 0 }, { 11, 18, 5, 72, 4, 0 }, { 11, 19, 5, 76, 4, 0 }, { 11, 20, 5, 80, 4, 0 }, { 11, 21, 5, 84, 4, 0 }, { 11, 26, 5, 88, 4, 0 },
};
static const uint8_t kOrientationType[] = { 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2 };
#define N_ORIENT (sizeof kOrientationFields / sizeof kOrientationFields[0])
static const FieldRow *FindOrientationField(IOHIDEventRef ev, uint32_t index) {
    if (ev->datalen < 92) return NULL;
    uint32_t ot = EVT_U32(ev, 64);
    for (size_t i = 0; i < N_ORIENT; i++)
        if (kOrientationFields[i].index == index && kOrientationType[i] == ot) return &kOrientationFields[i];
    return NULL;
}
static int FixedOrdinal(const FieldRow *f) {
    if (f >= kOrientationFields && f < kOrientationFields + N_ORIENT) return 16 + (int)(f - kOrientationFields);
    int n = 0;
    for (const FieldRow *r = kEventFieldTable; r != f; r++)
        if (r->type == f->type && r->kind == 5) n++;
    return n < 16 ? n : -1;
}
/* kIOHIDEventFieldDigitizerEstimatedMask (11.30) is synthesised from the estimated bits of the event mask */
static int IsEstimatedMask(IOHIDEventRef ev, uint32_t type, uint32_t index) { return type == kEvtDigitizer && index == 30 && ev->datalen >= 44; }
static int64_t EstimatedMaskGet(IOHIDEventRef ev) {
    uint32_t m = EVT_U32(ev, 40);
    return ((m >> 28) & 1 ? 1 << 15 : 0) | ((m >> 29) & 1 ? 1 << 16 : 0) | ((m >> 30) & 1 ? 1 << 10 : 0) | ((m >> 31) & 1 ? 1 << 23 : 0);
}
static void EstimatedMaskSet(IOHIDEventRef ev, int64_t v) {
    uint32_t m = EVT_U32(ev, 40) & 0x0fffffffu;
    m |= ((v & (1 << 15)) ? 1u << 28 : 0) | ((v & (1 << 16)) ? 1u << 29 : 0) | ((v & (1 << 10)) ? 1u << 30 : 0) | ((v & (1 << 23)) ? 1u << 31 : 0);
    EVT_U32(ev, 40) = m;
}
static const FieldRow kOrientationTypeRow = { 11, 31, 0, 64, 4, 0 };

/* Resolve the event and field description of a field id; type 0 fields belong to the event itself. */
static IOHIDEventRef ResolveField(IOHIDEventRef event, IOHIDEventField field, IOOptionBits options,
                                  const typeof(kEventFieldTable[0]) **spec) {
    uint32_t type = (field >> 16) & 0xffff, index = field & 0xffff;
    IOHIDEventRef ev = type == kEvtNull ? event : IOHIDEventGetEventWithOptions(event, type, options);
    if (!ev) return NULL;
    if (IsEstimatedMask(ev, type, index)) { *spec = NULL; return ev; }
    if (type == kEvtDigitizer && ((index >= 13 && index <= 21) || index == 26 || index == 23)) {
        *spec = index == 23 ? (ev->datalen >= 68 && EVT_U32(ev, 64) == 0 ? FindField(type, index) : NULL)
                            : FindOrientationField(ev, index);
        if (!*spec) return NULL;
    } else if (type == kEvtDigitizer && index == 31 && ev->datalen >= 68) {
        *spec = &kOrientationTypeRow;
    } else {
        *spec = FindField(type, index);
    }
    if (!*spec || (*spec)->off + (*spec)->width > ev->datalen) return NULL;
    return ev;
}

/* double to IOFixed the way the Mac's cvttsd2si does it: NaN and out of range give 0x80000000 */
static uint32_t FixedFromDouble(double v) {
    double x = v * 65536.0;
    if (x != x) return 0x80000000u;
#if defined(__aarch64__)
    if (x >= 2147483648.0) return 0x7fffffffu;           /* saturates */
    if (x <= -2147483649.0) return 0x80000000u;
#else
    if (x >= 2147483648.0 || x <= -2147483649.0) return 0x80000000u;
#endif
    return (uint32_t)(int32_t)x;
}
/* Apple's code converts doubles with plain C casts, so the result for NaN and out of range values is the CPU's:
 * x86_64 gives the "indefinite" integer (INT_MIN) and a negative double cast to unsigned wraps through int64;
 * arm64 saturates and a negative double cast to unsigned gives 0.  These helpers reproduce each (the C casts
 * themselves are undefined there). */
#if defined(__aarch64__)
static int64_t DoubleToI64(double v) {
    if (v != v) return 0;
    if (v >= 9223372036854775808.0) return INT64_MAX;
    if (v <= -9223372036854775808.0) return INT64_MIN;
    return (int64_t)v;
}
static uint64_t DoubleToU64(double v) {
    if (v != v || v <= 0) return 0;
    if (v >= 18446744073709551616.0) return UINT64_MAX;
    return (uint64_t)v;
}
#else
static int64_t DoubleToI64(double v) {
    if (!(v > -9223372036854775808.0 && v < 9223372036854775808.0)) return INT64_MIN;
    return (int64_t)v;
}
static uint64_t DoubleToU64(double v) { return (uint64_t)DoubleToI64(v); }
#endif
static int32_t DoubleToI32(double v) {
#if defined(__aarch64__)
    if (v != v) return 0;
    if (v >= 2147483648.0) return INT32_MAX;
    if (v <= -2147483649.0) return INT32_MIN;
#else
    if (!(v > -2147483649.0 && v < 2147483648.0)) return INT32_MIN;
#endif
    return (int32_t)v;
}
static int64_t FieldGetInteger(IOHIDEventRef ev, const typeof(kEventFieldTable[0]) *f) {
    const uint8_t *p = EVT_DATA(ev) + f->off;
    switch (f->kind) {
    case 0: return (int64_t)LoadLE(p, f->width);                     /* INT: unsigned (width 8: the bits as int64) */
    case 1: case 5: {
        int o = f->kind == 5 ? FixedOrdinal(f) : -1;
        if (o >= 0 && (ev->shadowValid >> o) & 1) return (int64_t)ev->shadow[o];
        int32_t v = (int32_t)LoadLE(p, 4); return v == INT32_MIN ? v : v / 65536;
    }
    case 2: case 3: {
        uint64_t raw = LoadLE(p, f->width), m = f->mask;
        unsigned sh = 0; while (m && !(m & 1)) { m >>= 1; sh++; }
        return (int64_t)((raw >> sh) & m);
    }
    case 4: { double d; memcpy(&d, p, 8); return DoubleToI64(d); }
    }
    return 0;
}
static double FieldGetDouble(IOHIDEventRef ev, const typeof(kEventFieldTable[0]) *f) {
    const uint8_t *p = EVT_DATA(ev) + f->off;
    if (f->kind == 1 || f->kind == 5) {
        int o = f->kind == 5 ? FixedOrdinal(f) : -1;
        if (o >= 0 && (ev->shadowValid >> o) & 1) return ev->shadow[o];
        int32_t v = (int32_t)LoadLE(p, 4); return v == INT32_MIN ? NAN : v / 65536.0;
    }
    if (f->kind == 4) { double d; memcpy(&d, p, 8); return d; }
    if (f->kind == 0 && f->width == 8) return (double)LoadLE(p, 8);
    return (double)FieldGetInteger(ev, f);
}
static void FieldSetBits(IOHIDEventRef ev, const typeof(kEventFieldTable[0]) *f, uint64_t v) {
    uint8_t *p = EVT_DATA(ev) + f->off;
    uint64_t raw = LoadLE(p, f->width), m = f->mask;
    unsigned sh = 0; uint64_t mm = m; while (mm && !(mm & 1)) { mm >>= 1; sh++; }
    raw = (raw & ~m) | ((v << sh) & m);
    StoreLE(p, f->width, raw);
}
static void FieldSetInteger(IOHIDEventRef ev, const typeof(kEventFieldTable[0]) *f, int64_t v) {
    if (f == &kOrientationTypeRow) return;              /* orientationType (11.31) is read only */
    uint8_t *p = EVT_DATA(ev) + f->off;
    switch (f->kind) {
    case 0: StoreLE(p, f->width, (uint64_t)v); break;
    case 1: StoreLE(p, 4, v == INT32_MIN ? 0x80000000u : (uint64_t)((uint32_t)v << 16)); break;   /* wraps like int arithmetic */
    case 5: {
        StoreLE(p, 4, FixedFromDouble((double)v));
        int o = FixedOrdinal(f);
        if (o >= 0) { ev->shadow[o] = (double)v; ev->shadowValid |= 1u << o; }
        break;
    }
    case 2: FieldSetBits(ev, f, (uint64_t)v); break;
    case 3: FieldSetBits(ev, f, v != 0); break;
    case 4: { double d = (double)v; memcpy(p, &d, 8); break; }
    }
}
static void FieldSetDouble(IOHIDEventRef ev, const typeof(kEventFieldTable[0]) *f, double v) {
    if (f == &kOrientationTypeRow) return;
    uint8_t *p = EVT_DATA(ev) + f->off;
    switch (f->kind) {
    case 0:
#if defined(__aarch64__)
        /* the compiler converts through int32 for 1 and 2 byte fields and through unsigned for 4 and 8 */
        StoreLE(p, f->width, f->width < 4 ? (uint64_t)(int64_t)DoubleToI32(v) : DoubleToU64(v));
#else
        StoreLE(p, f->width, DoubleToU64(v));
#endif
        break;
    case 1: StoreLE(p, 4, FixedFromDouble(v)); break;
    case 5: {
        StoreLE(p, 4, FixedFromDouble(v));
        int o = FixedOrdinal(f);
        if (o >= 0) { ev->shadow[o] = v; ev->shadowValid |= 1u << o; }
        break;
    }
    case 2: FieldSetBits(ev, f, DoubleToU64(v)); break;
    case 3: FieldSetBits(ev, f, v != 0); break;
    case 4: memcpy(p, &v, 8); break;
    }
}

CFIndex IOHIDEventGetIntegerValueWithOptions(IOHIDEventRef event, IOHIDEventField field, IOOptionBits options) {
    const typeof(kEventFieldTable[0]) *f; IOHIDEventRef ev = ResolveField(event, field, options, &f);
    if (ev && !f) return (CFIndex)EstimatedMaskGet(ev);
    return ev ? (CFIndex)FieldGetInteger(ev, f) : 0;
}
CFIndex IOHIDEventGetIntegerValue(IOHIDEventRef event, IOHIDEventField field) {
    return IOHIDEventGetIntegerValueWithOptions(event, field, 0xf0000000);
}
void IOHIDEventSetIntegerValueWithOptions(IOHIDEventRef event, IOHIDEventField field, CFIndex value, IOOptionBits options) {
    const typeof(kEventFieldTable[0]) *f; IOHIDEventRef ev = ResolveField(event, field, options, &f);
    if (ev && !f) EstimatedMaskSet(ev, value);
    else if (ev) FieldSetInteger(ev, f, value);
}
void IOHIDEventSetIntegerValue(IOHIDEventRef event, IOHIDEventField field, CFIndex value) {
    IOHIDEventSetIntegerValueWithOptions(event, field, value, 0xf0000000);
}
double IOHIDEventGetDoubleValueWithOptions(IOHIDEventRef event, IOHIDEventField field, IOOptionBits options) {
    const typeof(kEventFieldTable[0]) *f; IOHIDEventRef ev = ResolveField(event, field, options, &f);
    if (ev && !f) return 0;   /* the Mac's double getter returns 0 for the synthesised field */
    return ev ? FieldGetDouble(ev, f) : 0;
}
double IOHIDEventGetDoubleValue(IOHIDEventRef event, IOHIDEventField field) {
    return IOHIDEventGetDoubleValueWithOptions(event, field, 0xf0000000);
}
void IOHIDEventSetDoubleValueWithOptions(IOHIDEventRef event, IOHIDEventField field, double value, IOOptionBits options) {
    const typeof(kEventFieldTable[0]) *f; IOHIDEventRef ev = ResolveField(event, field, options, &f);
    if (ev && !f) { /* integer only */ }
    else if (ev) FieldSetDouble(ev, f, value);
}
void IOHIDEventSetDoubleValue(IOHIDEventRef event, IOHIDEventField field, double value) {
    IOHIDEventSetDoubleValueWithOptions(event, field, value, 0xf0000000);
}
/* IOHIDFloat is a double on LP64 */
IOHIDFloat IOHIDEventGetFloatValueWithOptions(IOHIDEventRef e, IOHIDEventField f, IOOptionBits o) { return IOHIDEventGetDoubleValueWithOptions(e, f, o); }
IOHIDFloat IOHIDEventGetFloatValue(IOHIDEventRef e, IOHIDEventField f) { return IOHIDEventGetDoubleValue(e, f); }
void IOHIDEventSetFloatValueWithOptions(IOHIDEventRef e, IOHIDEventField f, IOHIDFloat v, IOOptionBits o) { IOHIDEventSetDoubleValueWithOptions(e, f, v, o); }
void IOHIDEventSetFloatValue(IOHIDEventRef e, IOHIDEventField f, IOHIDFloat v) { IOHIDEventSetDoubleValue(e, f, v); }

/* ---- plain accessors ----------------------------------------------------------------------- */

IOHIDEventType IOHIDEventGetType(IOHIDEventRef e) { return EVT_TYPE(e); }
extern uint64_t mach_absolute_time(void);
extern uint64_t mach_continuous_time(void);
uint64_t IOHIDEventGetTimeStamp(IOHIDEventRef e) {
    uint64_t t = e->timeStamp;
    if (e->tsContinuous) {          /* stored in continuous time: convert to absolute */
        uint64_t d = mach_continuous_time() - mach_absolute_time();
        if (t < d) return 0;
        t -= d;
    }
    return t;
}
void IOHIDEventSetTimeStamp(IOHIDEventRef e, uint64_t ts) { e->timeStamp = ts; e->tsContinuous = 0; }
uint32_t IOHIDEventGetTimeStampType(IOHIDEventRef e) { return e->tsContinuous; }
uint64_t IOHIDEventGetTimeStampOfType(IOHIDEventRef e, uint32_t type) {
    if (type == 0) return IOHIDEventGetTimeStamp(e);
    uint64_t t = e->timeStamp;
    if (type == 1) {                /* continuous */
        if (!e->tsContinuous) t += mach_continuous_time() - mach_absolute_time();
        return t;
    }
    if (type == 2 && !e->tsContinuous) return IOHIDEventGetTimeStamp(e);
    return t;
}
void IOHIDEventSetTimeStampOfType(IOHIDEventRef e, uint64_t ts, uint32_t type) {
    e->timeStamp = ts;
    if (type == 1) e->tsContinuous = 1; else if (type == 0) e->tsContinuous = 0;
}
/* ticks since the event time stamp in units of `scale` nanoseconds (kMicrosecondScale 1000 ...); 0 if in the future */
extern int mach_timebase_info(void *);
uint64_t IOHIDEventGetLatency(IOHIDEventRef e, uint32_t scale) {
    struct { uint32_t numer, denom; } tb = { 1, 1 };
    mach_timebase_info(&tb);
    uint64_t now = mach_absolute_time(), t = IOHIDEventGetTimeStamp(e);
    if (now < t || !scale) return 0;
    return (now - t) * tb.numer / tb.denom / scale;
}
uint64_t IOHIDEventGetSenderID(IOHIDEventRef e) { return e->senderID; }
void IOHIDEventSetSenderID(IOHIDEventRef e, uint64_t id) {
    e->senderID = id;
    if (e->children) {
        CFIndex n = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < n; i++) IOHIDEventSetSenderID((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i), id);
    }
}
IOOptionBits IOHIDEventGetEventFlags(IOHIDEventRef e) { return EVT_OPTIONS(e); }
void IOHIDEventSetEventFlags(IOHIDEventRef e, IOOptionBits flags) { EVT_OPTIONS(e) = flags; }
uint8_t IOHIDEventGetPhase(IOHIDEventRef e) { return (uint8_t)(EVT_OPTIONS(e) >> 24); }
void IOHIDEventSetPhase(IOHIDEventRef e, uint8_t phase) { EVT_OPTIONS(e) = (EVT_OPTIONS(e) & 0x00ffffff) | ((uint32_t)phase << 24); }
Boolean IOHIDEventIsAbsolute(IOHIDEventRef e) { return EVT_OPTIONS(e) & kOptAbsolute; }
Boolean IOHIDEventIsRepeat(IOHIDEventRef e) { return (EVT_OPTIONS(e) >> 16) & 1; }
CFArrayRef IOHIDEventGetChildren(IOHIDEventRef e) { return e->children; }
IOHIDEventRef IOHIDEventGetParent(IOHIDEventRef e) { return e->parent; }
Boolean IOHIDEventConformsTo(IOHIDEventRef e, IOHIDEventType type) { return (e->typeMask >> (type & 63)) & 1; }

static CFStringRef gTypeNames[kEvtTypeCount];
static pthread_once_t gNamesOnce = PTHREAD_ONCE_INIT;
static void NamesInit(void) {
    /* CFSTR constants, like the Mac's: CFStringGetCStringPtr works on them */
    gTypeNames[0] = CFSTR("NULL");
    gTypeNames[1] = CFSTR("VendorDefined");
    gTypeNames[2] = CFSTR("Button");
    gTypeNames[3] = CFSTR("Keyboard");
    gTypeNames[4] = CFSTR("Translation");
    gTypeNames[5] = CFSTR("Rotation");
    gTypeNames[6] = CFSTR("Scroll");
    gTypeNames[7] = CFSTR("Scale");
    gTypeNames[8] = CFSTR("Zoom");
    gTypeNames[9] = CFSTR("Velocity");
    gTypeNames[10] = CFSTR("Orientation");
    gTypeNames[11] = CFSTR("Digitizer");
    gTypeNames[12] = CFSTR("AmbientLightSensor");
    gTypeNames[13] = CFSTR("Accelerometer");
    gTypeNames[14] = CFSTR("Proximity");
    gTypeNames[15] = CFSTR("Temperature");
    gTypeNames[16] = CFSTR("NavigationSwipe");
    gTypeNames[17] = CFSTR("Pointer");
    gTypeNames[18] = CFSTR("Progress");
    gTypeNames[19] = CFSTR("MultiAxisPointer");
    gTypeNames[20] = CFSTR("Gyro");
    gTypeNames[21] = CFSTR("Compass");
    gTypeNames[22] = CFSTR("ZoomToggle");
    gTypeNames[23] = CFSTR("DockSwipe");
    gTypeNames[24] = CFSTR("SymbolicHotKey");
    gTypeNames[25] = CFSTR("Power");
    gTypeNames[26] = CFSTR("LED");
    gTypeNames[27] = CFSTR("FluidTouchGesture");
    gTypeNames[28] = CFSTR("BoundaryScroll");
    gTypeNames[29] = CFSTR("Biometric");
    gTypeNames[30] = CFSTR("Unicode");
    gTypeNames[31] = CFSTR("AtmosphericPressure");
    gTypeNames[32] = CFSTR("Force");
    gTypeNames[33] = CFSTR("MotionActivity");
    gTypeNames[34] = CFSTR("MotionGesture");
    gTypeNames[35] = CFSTR("GameController");
    gTypeNames[36] = CFSTR("Humidity");
    gTypeNames[37] = CFSTR("Collection");
    gTypeNames[38] = CFSTR("Brightness");
    gTypeNames[39] = CFSTR("GenericGesture");
    gTypeNames[40] = CFSTR("Unknown");
    gTypeNames[41] = CFSTR("ForceStage");
    gTypeNames[42] = CFSTR("TouchSensitiveButton");
    gTypeNames[43] = CFSTR("HeartRate");
}
CFStringRef IOHIDEventTypeGetName(IOHIDEventType type) {
    pthread_once(&gNamesOnce, NamesInit);
    return gTypeNames[type < kEvtTypeCount ? type : 40];
}
const char *IOHIDEventGetTypeString(IOHIDEventType type) {
    return CFStringGetCStringPtr(IOHIDEventTypeGetName(type), CFStringGetSystemEncoding());
}

/* ---- the tree ------------------------------------------------------------------------------ */

static void FixTypeEventMask(IOHIDEventRef e) {
    e->typeMask = 1ULL << (EVT_TYPE(e) & 63);
    if (e->children) {
        CFIndex n = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < n; i++) {
            IOHIDEventRef c = (IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i);
            if (c) { FixTypeEventMask(c); e->typeMask |= c->typeMask; }
        }
    }
}

static void SetDepth(IOHIDEventRef e, uint8_t depth) {
    EVT_DATA(e)[12] = depth;
    if (e->children) {
        CFIndex n = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < n; i++) SetDepth((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i), depth + 1);
    }
}
void IOHIDEventAppendEvent(IOHIDEventRef parent, IOHIDEventRef child) {
    if (!parent->children) {
        parent->children = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
        if (!parent->children) return;
    }
    child->parent = parent;
    SetDepth(child, EVT_DATA(parent)[12] + 1);
    uint32_t ctype = EVT_TYPE(child);
    for (IOHIDEventRef p = parent; p; p = p->parent) p->typeMask |= 1ULL << (ctype & 63);
    if (ctype == kEvtDigitizer && EVT_TYPE(parent) == kEvtDigitizer
        ) {
        /* child touches are folded into the parent's childEventMask (wire offsets: eventMask 40, childEventMask 44) */
        EVT_U32(parent, 44) |= EVT_U32(child, 40);
    }
    CFArrayAppendValue(parent->children, child);
}

void IOHIDEventRemoveEvent(IOHIDEventRef event, IOHIDEventRef child) {
    if (!child || !event->children) return;
    IOHIDEventRef owner = child->parent, root = NULL;
    if (!owner) return;
    for (IOHIDEventRef p = owner; p; p = p->parent) if (p == event) root = p;
    if (!root) return;
    CFIndex idx = CFArrayGetFirstIndexOfValue(owner->children, CFRangeMake(0, CFArrayGetCount(owner->children)), child);
    if (idx == kCFNotFound) return;
    child->parent = NULL;
    CFArrayRemoveValueAtIndex(owner->children, idx);
    IOHIDEventRef top = owner;
    while (top->parent) top = top->parent;
    FixTypeEventMask(top);
}

/* ---- serialisation: the queue element of the event system ---------------------------------- */

#define QE_HDR 28
/* The Mac writes each event with the number of bytes of its size field, and the padding some types
 * carry (Translation 12, Digitizer 56, Pointer 16 zero bytes) once, after the last event. */
static uint32_t EvSize(IOHIDEventRef e) { return EVT_U32(e, 0) < e->datalen ? EVT_U32(e, 0) : e->datalen; }
static uint32_t WireLength(IOHIDEventRef e) {
    uint32_t n = e->datalen;
    if (e->children) {
        CFIndex c = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < c; i++) n += WireLength((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i));
    }
    return n;
}
static uint32_t WireCount(IOHIDEventRef e) {
    uint32_t n = 1;
    if (e->children) {
        CFIndex c = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < c; i++) n += WireCount((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i));
    }
    return n;
}
static uint8_t *WireWrite(IOHIDEventRef e, uint8_t *out) {
    uint32_t n = EvSize(e);
    memcpy(out, EVT_DATA(e), n);
    out += n;
    if (e->children) {
        CFIndex c = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < c; i++) out = WireWrite((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i), out);
    }
    return out;
}
CFIndex IOHIDEventGetDataLength(IOHIDEventRef e) { return QE_HDR + (CFIndex)e->attrLen + (CFIndex)WireLength(e); }

CFIndex IOHIDEventReadBytes(IOHIDEventRef e, void *bytes, CFIndex length) {
    CFIndex need = IOHIDEventGetDataLength(e);
    if (length < need) return 0;
    uint8_t *p = bytes;
    memset(p, 0, (size_t)need);
    memcpy(p, &e->timeStamp, 8);
    memcpy(p + 8, &e->senderID, 8);
    memcpy(p + 16, &e->createOptions, 4);        /* the options the event was created with */
    uint32_t cnt = WireCount(e);
    memcpy(p + 24, &cnt, 4);
    memcpy(p + 20, &e->attrLen, 4);               /* attribute data sits between the header and the events */
    if (e->attrLen && e->attrData) memcpy(p + QE_HDR, e->attrData, e->attrLen);
    WireWrite(e, p + QE_HDR + e->attrLen);
    return need;
}
CFDataRef IOHIDEventCreateData(CFAllocatorRef allocator, IOHIDEventRef e) {
    CFIndex len = IOHIDEventGetDataLength(e);
    CFMutableDataRef d = CFDataCreateMutable(allocator, len);
    if (!d) return NULL;
    CFDataSetLength(d, len);
    IOHIDEventReadBytes(e, CFDataGetMutableBytePtr(d), len);
    return d;
}

/* bytes of one event on the wire: its size field */
static uint32_t WireEventLength(const uint8_t *p, uint32_t avail) {
    if (avail < 16) return 0;
    uint32_t size, type; memcpy(&size, p, 4); memcpy(&type, p + 4, 4);
    if (!TypeKnown(type) || size < 16 || size > avail) return 0;
    return size;
}
IOHIDEventRef IOHIDEventCreateWithBytes(CFAllocatorRef allocator, const uint8_t *bytes, CFIndex length) {
    if (!bytes || length < QE_HDR + 16) return NULL;
    uint32_t count; memcpy(&count, bytes + 24, 4);
    uint32_t alen; memcpy(&alen, bytes + 20, 4);
    if (alen > (uint32_t)length - QE_HDR - 16) return NULL;
    const uint8_t *p = bytes + QE_HDR + alen; uint32_t avail = (uint32_t)length - QE_HDR - alen;
    IOHIDEventRef root = NULL, stack[16] = {0};
    uint64_t ts, sender; memcpy(&ts, bytes, 8); memcpy(&sender, bytes + 8, 8);
    for (uint32_t i = 0; i < count; i++) {
        uint32_t n = WireEventLength(p, avail);
        if (!n) break;
        uint32_t type; memcpy(&type, p + 4, 4);
        size_t alloc = n > kEventTypeTable[type].copylen ? n : kEventTypeTable[type].copylen;
        IOHIDEventRef e = _IOHIDEventCreate(allocator, alloc, type, ts, 0);
        if (!e) break;
        memcpy(EVT_DATA(e), p, n);
        memcpy(&e->createOptions, bytes + 16, 4);
        e->senderID = sender;
        uint8_t depth = p[12] < 15 ? p[12] : 15;
        if (i == 0) { root = e; if (alen) IOHIDEventSetAttributeData(e, (void *)(bytes + QE_HDR), alen); }
        else if (depth > 0 && stack[depth - 1]) { IOHIDEventAppendEvent(stack[depth - 1], e); CFRelease(e); }
        else { CFRelease(e); break; }
        stack[depth] = e;
        p += n; avail -= n;
    }
    return root;
}
IOHIDEventRef IOHIDEventCreateWithData(CFAllocatorRef allocator, CFDataRef data) {
    return data ? IOHIDEventCreateWithBytes(allocator, CFDataGetBytePtr(data), CFDataGetLength(data)) : NULL;
}
IOHIDEventRef IOHIDEventCreateCopy(CFAllocatorRef allocator, IOHIDEventRef e) {
    CFDataRef d = IOHIDEventCreateData(kCFAllocatorDefault, e);
    if (!d) return NULL;
    IOHIDEventRef c = IOHIDEventCreateWithData(allocator, d);
    CFRelease(d);
    return c;
}

static CFStringRef EventCopyDebugDesc(CFTypeRef cf) {
    IOHIDEventRef e = (IOHIDEventRef)cf;
    return CFStringCreateWithFormat(kCFAllocatorDefault, NULL, CFSTR("<IOHIDEvent %p [type=%u %@ ts=%llu]>"), e,
                                    EVT_TYPE(e), IOHIDEventTypeGetName(EVT_TYPE(e)), (unsigned long long)e->timeStamp);
}

/* ---- creators ------------------------------------------------------------------------------ */

#define FINGER_ORIENTATION_TYPE_OFFSET 64   /* wire offset of orientationType; confirmed by the transcript diff */
#define F(type, idx) (((type) << 16) | (idx))
static IOHIDEventRef Make(CFAllocatorRef a, uint32_t type, uint64_t ts, IOOptionBits options) {
    return IOHIDEventCreate(a, type, ts, options);
}

IOHIDEventRef IOHIDEventCreateKeyboardEvent(CFAllocatorRef a, uint64_t ts, uint32_t usagePage, uint32_t usage,
                                            Boolean down, IOOptionBits flags) {
    IOHIDEventRef e = Make(a, kEvtKeyboard, ts, flags | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 2, usagePage);
    StoreLE(EVT_DATA(e) + 18, 2, usage);
    StoreLE(EVT_DATA(e) + 20, 4, down);
    EVT_DATA(e)[28] = 1;
    return e;
}
IOHIDEventRef IOHIDEventCreateButtonEvent(CFAllocatorRef a, uint64_t ts, uint32_t buttonMask, IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtButton, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, buttonMask);
    StoreLE(EVT_DATA(e) + 20, 4, 0x10000);
    EVT_DATA(e)[24] = 0; EVT_DATA(e)[25] = 1;
    StoreLE(EVT_DATA(e) + 28, 4, 0);
    return e;
}
static IOHIDEventRef MakeButtonChild(CFAllocatorRef a, double pressure, uint64_t ts, uint32_t mask, uint8_t number,
                                     uint32_t state, IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtButton, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, mask);
    EVT_DATA(e)[24] = number;
    StoreLE(EVT_DATA(e) + 28, 4, state & 0xff);
    StoreLE(EVT_DATA(e) + 20, 4, pressure != pressure ? 0x80000000u : (uint32_t)(int32_t)(pressure * 65536.0));
    EVT_DATA(e)[25] = 1;
    return e;
}
static void SetAxis(IOHIDEventRef e, double x, double y, double z) {
    IOHIDEventSetDoubleValueWithOptions(e, F(EVT_TYPE(e), 0), x, 0);
    IOHIDEventSetDoubleValueWithOptions(e, F(EVT_TYPE(e), 1), y, 0);
    IOHIDEventSetDoubleValueWithOptions(e, F(EVT_TYPE(e), 2), z, 0);
}
IOHIDEventRef IOHIDEventCreateScrollEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                          IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtScroll, ts, options);
    if (e) SetAxis(e, x, y, z);
    return e;
}
IOHIDEventRef IOHIDEventCreateTranslationEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                               IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtTranslation, ts, options);
    if (e) SetAxis(e, x, y, z);
    return e;
}
IOHIDEventRef IOHIDEventCreateRelativePointerEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                   uint32_t buttonMask, uint32_t oldButtonMask, IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtPointer, ts, options);
    if (!e) return NULL;
    SetAxis(e, x, y, z);
    StoreLE(EVT_DATA(e) + 28, 4, buttonMask);
    uint32_t cur = buttonMask, diff = buttonMask ^ oldButtonMask;
    while (diff) {
        if (diff & 1) {
            IOHIDEventRef c = MakeButtonChild(a, (cur & 1) ? 1.0 : 0.0, ts, buttonMask, 1, cur & 1, 0);
            if (c) { IOHIDEventAppendEvent(e, c); CFRelease(c); }
        }
        cur >>= 1; diff >>= 1;
    }
    return e;
}
IOHIDEventRef IOHIDEventCreateMouseEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                         uint32_t buttonMask, uint32_t oldButtonMask, IOOptionBits options) {
    return IOHIDEventCreateRelativePointerEvent(a, ts, x, y, z, buttonMask, oldButtonMask, options);
}
IOHIDEventRef IOHIDEventCreateCollectionEvent(CFAllocatorRef a, uint64_t ts, IOOptionBits options) {
    return Make(a, kEvtCollection, ts, options | kOptCollection);
}
IOHIDEventRef IOHIDEventCreateLEDEvent(CFAllocatorRef a, uint64_t ts, uint32_t mask, uint8_t number, uint32_t state,
                                       IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtLED, ts, options | kOptAbsolute);
    if (!e) return NULL;
    uint32_t m = mask;
    if (!mask && state) m = 1u << ((number - 1u) & 31);
    StoreLE(EVT_DATA(e) + 16, 4, m);
    EVT_DATA(e)[20] = number;
    StoreLE(EVT_DATA(e) + 24, 4, state);
    return e;
}
IOHIDEventRef IOHIDEventCreateVendorDefinedEvent(CFAllocatorRef a, uint64_t ts, uint16_t usagePage, uint16_t usage,
                                                 uint32_t version, uint8_t *data, CFIndex length, IOOptionBits options) {
    if (length < 0 || length > 0x10000000) return NULL;
    IOHIDEventRef e = _IOHIDEventCreate(a, (size_t)length + 28, kEvtVendorDefined, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 2, usagePage);
    StoreLE(EVT_DATA(e) + 18, 2, usage);
    StoreLE(EVT_DATA(e) + 20, 4, version);
    StoreLE(EVT_DATA(e) + 24, 4, (uint32_t)length);
    if (length && data) memmove(EVT_DATA(e) + 28, data, (size_t)length);
    return e;
}
IOHIDEventRef IOHIDEventCreateUnicodeEventWithQuality(CFAllocatorRef a, uint64_t ts, uint8_t *payload, CFIndex length,
                                                      uint32_t encoding, IOHIDFloat quality, IOOptionBits options) {
    if (length < 0 || length > 0x10000000) return NULL;
    IOHIDEventRef e = _IOHIDEventCreate(a, (size_t)length + 28, kEvtUnicode, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, encoding);
    StoreLE(EVT_DATA(e) + 20, 4, quality != quality ? 0x80000000u : (uint32_t)(int32_t)(quality * 65536.0));
    StoreLE(EVT_DATA(e) + 24, 4, (uint32_t)length);
    if (length && payload) memmove(EVT_DATA(e) + 28, payload, (size_t)length);
    return e;
}
IOHIDEventRef IOHIDEventCreateUnicodeEvent(CFAllocatorRef a, uint64_t ts, uint8_t *payload, CFIndex length,
                                           uint32_t encoding, IOOptionBits options) {
    return IOHIDEventCreateUnicodeEventWithQuality(a, ts, payload, length, encoding, 1.0, options);
}
IOHIDEventRef IOHIDEventCreateDigitizerEvent(CFAllocatorRef a, uint64_t ts, uint32_t transducerType, uint32_t index,
                                             uint32_t identity, uint32_t eventMask, uint32_t buttonMask, IOHIDFloat x,
                                             IOHIDFloat y, IOHIDFloat z, IOHIDFloat tipPressure, IOHIDFloat barrelPressure,
                                             Boolean range, Boolean touch, IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtDigitizer, ts,
                           (uint32_t)((buttonMask & 1) || touch) << 17 | (uint32_t)(range != 0) << 16 | options | kOptAbsolute);
    if (!e) return NULL;
    SetAxis(e, x, y, z);
    IOHIDEventSetIntegerValue(e, F(kEvtDigitizer, 4), transducerType);
    IOHIDEventSetIntegerValue(e, F(kEvtDigitizer, 5), index);
    IOHIDEventSetIntegerValue(e, F(kEvtDigitizer, 6), identity);
    IOHIDEventSetIntegerValue(e, F(kEvtDigitizer, 7), eventMask);
    IOHIDEventSetIntegerValue(e, F(kEvtDigitizer, 3), buttonMask);
    IOHIDEventSetDoubleValue(e, F(kEvtDigitizer, 10), tipPressure);
    IOHIDEventSetDoubleValue(e, F(kEvtDigitizer, 12), barrelPressure);
    return e;
}

IOHIDEventRef IOHIDEventCreateRotationEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                            IOOptionBits options) {
    IOHIDEventRef e = Make(a, 5, ts, options);
    if (e) SetAxis(e, x, y, z);
    return e;
}
IOHIDEventRef IOHIDEventCreateScaleEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                         IOOptionBits options) {
    IOHIDEventRef e = Make(a, 7, ts, options);
    if (e) SetAxis(e, x, y, z);
    return e;
}
IOHIDEventRef IOHIDEventCreateVelocityEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                            IOOptionBits options) {
    IOHIDEventRef e = Make(a, 9, ts, options);
    if (e) SetAxis(e, x, y, z);
    return e;
}

/* scroll momentum lives in two bit groups of the event flags */
uint32_t IOHIDEventGetScrollMomentum(IOHIDEventRef e) {
    uint32_t f = EVT_OPTIONS(e);
    return ((f >> 6) & 0x18) | ((f >> 28) & 7);
}
void IOHIDEventSetScrollMomentum(IOHIDEventRef e, int32_t v) {
    EVT_OPTIONS(e) = (((uint32_t)v << 6 | (uint32_t)v << 28) & 0x70000600u) | (EVT_OPTIONS(e) & 0x8ffff9ffu);
}

Boolean IOHIDEventConformsToWithOptions(IOHIDEventRef e, IOHIDEventType type, IOOptionBits options) {
    Boolean r = (e->typeMask >> (type & 63)) & 1;
    if (options < 0x10000000 && r) r = IOHIDEventGetEventWithOptions(e, type, options) != NULL;
    return r;
}

uint64_t IOHIDEventGetUInt64ValueWithOptions(IOHIDEventRef event, IOHIDEventField field, IOOptionBits options) {
    const FieldRow *f; IOHIDEventRef ev = ResolveField(event, field, options, &f);
    if (ev && !f) return (uint64_t)EstimatedMaskGet(ev);
    if (ev && (f->kind == 4 || f->kind == 5)) return DoubleToU64(FieldGetDouble(ev, f));
    return ev ? (uint64_t)FieldGetInteger(ev, f) : 0;
}
uint64_t IOHIDEventGetUInt64Value(IOHIDEventRef e, IOHIDEventField f) { return IOHIDEventGetUInt64ValueWithOptions(e, f, 0xf0000000); }
void IOHIDEventSetUInt64ValueWithOptions(IOHIDEventRef event, IOHIDEventField field, uint64_t value, IOOptionBits options) {
    IOHIDEventSetIntegerValueWithOptions(event, field, (CFIndex)value, options);
}
void IOHIDEventSetUInt64Value(IOHIDEventRef e, IOHIDEventField f, uint64_t v) { IOHIDEventSetUInt64ValueWithOptions(e, f, v, 0xf0000000); }

/* payload of the variable length events: vendor defined (field 1.4) and unicode (30.3) */
uint8_t *IOHIDEventGetDataValueWithOptions(IOHIDEventRef event, IOHIDEventField field, IOOptionBits options) {
    uint32_t type = (field >> 16) & 0xffff, index = field & 0xffff;
    if (!((type == kEvtVendorDefined && index == 4) || (type == kEvtUnicode && index == 3))) return NULL;
    IOHIDEventRef ev = IOHIDEventGetEventWithOptions(event, type, options);
    return ev && ev->datalen >= 28 ? EVT_DATA(ev) + 28 : NULL;
}
uint8_t *IOHIDEventGetDataValue(IOHIDEventRef e, IOHIDEventField f) { return IOHIDEventGetDataValueWithOptions(e, f, 0); }
void IOHIDEventGetVendorDefinedData(IOHIDEventRef event, uint8_t **data, CFIndex *length) {
    IOHIDEventRef ev = IOHIDEventGetEventWithOptions(event, kEvtVendorDefined, 0xf0000000);
    if (data) *data = ev && ev->datalen >= 28 ? EVT_DATA(ev) + 28 : NULL;
    if (length) *length = ev && ev->datalen >= 28 ? (CFIndex)EVT_U32(ev, 24) : 0;
}

IOHIDEventRef IOHIDEventCreateDigitizerFingerEventWithQuality(CFAllocatorRef a, uint64_t ts, uint32_t index, uint32_t identity,
                                                              uint32_t eventMask, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                              IOHIDFloat tipPressure, IOHIDFloat twist, IOHIDFloat minorRadius,
                                                              IOHIDFloat majorRadius, IOHIDFloat quality, IOHIDFloat density,
                                                              IOHIDFloat irregularity, Boolean range, Boolean touch,
                                                              IOOptionBits options) {
    IOHIDEventRef e = IOHIDEventCreateDigitizerEvent(a, ts, 2, index, identity, eventMask, 0, x, y, z, tipPressure, twist,
                                                     range, touch, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + FINGER_ORIENTATION_TYPE_OFFSET, 4, 2);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 17), quality, 0xf0000000);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 18), density, 0xf0000000);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 19), irregularity, 0xf0000000);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 20), majorRadius, 0xf0000000);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 21), minorRadius, 0xf0000000);
    IOHIDEventSetFloatValueWithOptions(e, F(kEvtDigitizer, 26), 0, 0xf0000000);
    return e;
}
IOHIDEventRef IOHIDEventCreateDigitizerFingerEvent(CFAllocatorRef a, uint64_t ts, uint32_t index, uint32_t identity,
                                                   uint32_t eventMask, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                   IOHIDFloat tipPressure, IOHIDFloat twist, Boolean range, Boolean touch,
                                                   IOOptionBits options) {
    return IOHIDEventCreateDigitizerFingerEventWithQuality(a, ts, index, identity, eventMask, x, y, z, tipPressure, twist,
                                                           5, 5, 1, 1, 1, range, touch, options);
}

/* ---- gestures, hot keys, force, position ---------------------------------------------------- */

void IOHIDEventSetRepeat(IOHIDEventRef e, Boolean repeat) {
    (void)repeat;                      /* the Mac sets the bit whatever the argument is */
    EVT_OPTIONS(e) |= kOptRepeat;
}
IOHIDEventRef IOHIDEventCreateSwipeEvent(CFAllocatorRef a, uint64_t ts, uint32_t swipeMask) {
    IOHIDEventRef e = Make(a, 16, ts, 0);
    if (e) { StoreLE(EVT_DATA(e) + 28, 4, swipeMask); }
    return e;
}
/* __IOHIDEventCreateSwipeEventOfTypeWithFlavor: x and y are IOFixed at 16 and 20, progress at 36 */
static IOHIDEventRef MakeSwipe(CFAllocatorRef a, uint64_t ts, uint32_t type, uint32_t swipeMask, uint16_t motion,
                               uint16_t flavor, IOHIDFloat progress, IOHIDFloat x, IOHIDFloat y, IOOptionBits options) {
    IOHIDEventRef e = Make(a, type, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 28, 4, swipeMask);
    StoreLE(EVT_DATA(e) + 32, 2, motion);
    StoreLE(EVT_DATA(e) + 34, 2, flavor);
    StoreLE(EVT_DATA(e) + 36, 4, FixedFromDouble(progress));
    StoreLE(EVT_DATA(e) + 16, 4, FixedFromDouble(x));
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(y));
    return e;
}
IOHIDEventRef IOHIDEventCreateDockSwipeEvent(CFAllocatorRef a, uint64_t ts, uint32_t swipeMask, uint32_t motion,
                                             IOOptionBits options, IOHIDFloat progress, IOHIDFloat x, IOHIDFloat y) {
    return MakeSwipe(a, ts, 23, swipeMask, (uint16_t)motion, 3, progress, x, y, options);
}
IOHIDEventRef IOHIDEventCreateNavigationSwipeEvent(CFAllocatorRef a, uint64_t ts, uint32_t swipeMask, uint32_t motion,
                                                   IOOptionBits options, IOHIDFloat progress, IOHIDFloat x, IOHIDFloat y) {
    return MakeSwipe(a, ts, 16, swipeMask, (uint16_t)motion, 5, progress, x, y, options);
}
IOHIDEventRef IOHIDEventCreateFluidTouchGestureEvent(CFAllocatorRef a, uint64_t ts, uint32_t motion, uint32_t flavor,
                                                     IOOptionBits options, IOHIDFloat progress, IOHIDFloat x, IOHIDFloat y) {
    return MakeSwipe(a, ts, 27, 0, (uint16_t)motion, (uint16_t)flavor, progress, x, y, options);
}
IOHIDEventRef IOHIDEventCreateBoundaryScrollEvent(CFAllocatorRef a, uint64_t ts, uint32_t motion, IOOptionBits options,
                                                  IOHIDFloat progress, IOHIDFloat x, IOHIDFloat y) {
    return MakeSwipe(a, ts, 28, 0, (uint16_t)motion, 0, progress, x, y, options);
}
IOHIDEventRef IOHIDEventCreateGenericGestureEvent(CFAllocatorRef a, uint64_t ts, uint32_t gestureType) {
    IOHIDEventRef e = Make(a, 39, ts, 0);
    if (e) StoreLE(EVT_DATA(e) + 16, 4, gestureType);
    return e;
}
IOHIDEventRef IOHIDEventCreateSymbolicHotKeyEvent(CFAllocatorRef a, uint64_t ts, uint32_t hotKey, int32_t flag, IOOptionBits options) {
    uint32_t o = flag ? (options | 0x10001u) : ((options & 0xfffefffeu) + 1);
    IOHIDEventRef e = Make(a, 24, ts, o);
    if (e) StoreLE(EVT_DATA(e) + 16, 4, hotKey);
    return e;
}
IOHIDEventRef IOHIDEventCreateForceEvent(CFAllocatorRef a, uint64_t ts, uint32_t stage, uint32_t behavior, IOOptionBits options,
                                         IOHIDFloat progress, IOHIDFloat stageProgress) {
    IOHIDEventRef e = Make(a, 32, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, stage);
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(progress));
    StoreLE(EVT_DATA(e) + 24, 4, behavior);
    StoreLE(EVT_DATA(e) + 28, 4, FixedFromDouble(stageProgress));
    return e;
}
IOHIDEventRef IOHIDEventCreateCollectionEventWithUsage(CFAllocatorRef a, uint64_t ts, uint16_t usagePage, uint16_t usage,
                                                       uint8_t flag, IOOptionBits options) {
    IOHIDEventRef e = Make(a, kEvtCollection, ts, options | kOptCollection);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 2, usagePage);
    StoreLE(EVT_DATA(e) + 18, 2, usage);
    EVT_DATA(e)[20] = flag;
    return e;
}

typedef struct { double x, y, z; } IOHIDPoint3;
void IOHIDEventSetAttributeData(IOHIDEventRef e, void *data, size_t length);
IOHIDPoint3 IOHIDEventGetPositionWithOptions(IOHIDEventRef event, IOOptionBits options) {
    IOHIDPoint3 p = { 0, 0, 0 };
    uint32_t t = EVT_TYPE(event);
    if (t < 12 && (((0x2e0u | 0x810u) >> t) & 1)) {
        IOHIDEventRef ev = event;
        if (options) { ev = IOHIDEventGetEventWithOptions(event, t, options); if (!ev) return p; }
        p.x = IOHIDEventGetDoubleValueWithOptions(ev, F(t, 0), 0);
        p.y = IOHIDEventGetDoubleValueWithOptions(ev, F(t, 1), 0);
        p.z = IOHIDEventGetDoubleValueWithOptions(ev, F(t, 2), 0);
    }
    return p;
}
IOHIDPoint3 IOHIDEventGetPosition(IOHIDEventRef event) { return IOHIDEventGetPositionWithOptions(event, 0xf0000000); }
void IOHIDEventSetPositionWithOptions(IOHIDEventRef event, IOOptionBits options, IOHIDPoint3 p) {
    uint32_t t = EVT_TYPE(event);
    if (t < 12 && (((0x2e0u | 0x810u) >> t) & 1)) {
        IOHIDEventRef ev = event;
        if (options) { ev = IOHIDEventGetEventWithOptions(event, t, options); if (!ev) return; }
        IOHIDEventSetDoubleValueWithOptions(ev, F(t, 0), p.x, 0);
        IOHIDEventSetDoubleValueWithOptions(ev, F(t, 1), p.y, 0);
        IOHIDEventSetDoubleValueWithOptions(ev, F(t, 2), p.z, 0);
    }
}
void IOHIDEventSetPosition(IOHIDEventRef event, IOHIDPoint3 p) { IOHIDEventSetPositionWithOptions(event, 0xf0000000, p); }

/* ---- attribute data, multiple field access, arrays ---------------------------------------- */

CFIndex IOHIDEventGetAttributeDataLength(IOHIDEventRef e) { return e->attrLen; }
void *IOHIDEventGetAttributeDataPtr(IOHIDEventRef e) { return e->attrData; }
void IOHIDEventGetAttributeData(IOHIDEventRef e, void *buffer, size_t length) {
    if ((long)e->attrLen <= (long)length) length = e->attrLen;
    memmove(buffer, e->attrData, length);
}
void IOHIDEventSetAttributeData(IOHIDEventRef e, void *data, size_t length) {
    if (e->attrData) { free(e->attrData); e->attrData = NULL; e->attrLen = 0; }
    if (length && data) {
        size_t padded = (length & ~(size_t)3) == length ? length : (length & ~(size_t)3) + 4;
        e->attrData = calloc(1, padded);
        if (e->attrData) { memmove(e->attrData, data, length); e->attrLen = (uint32_t)padded; }
    }
}

void IOHIDEventGetIntegerMultiple(IOHIDEventRef e, const IOHIDEventField *fields, CFIndex *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetIntegerValueWithOptions(e, fields[i], 0);
}
void IOHIDEventSetIntegerMultiple(IOHIDEventRef e, const IOHIDEventField *fields, const CFIndex *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetIntegerValueWithOptions(e, fields[i], values[i], 0);
}
void IOHIDEventGetIntegerMultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, CFIndex *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetIntegerValueWithOptions(e, fields[i], options);
}
void IOHIDEventSetIntegerMultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, const CFIndex *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetIntegerValueWithOptions(e, fields[i], values[i], options);
}
void IOHIDEventGetFloatMultiple(IOHIDEventRef e, const IOHIDEventField *fields, IOHIDFloat *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetDoubleValueWithOptions(e, fields[i], 0);
}
void IOHIDEventSetFloatMultiple(IOHIDEventRef e, const IOHIDEventField *fields, const IOHIDFloat *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetDoubleValueWithOptions(e, fields[i], values[i], 0);
}
void IOHIDEventGetFloatMultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, IOHIDFloat *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetDoubleValueWithOptions(e, fields[i], options);
}
void IOHIDEventSetFloatMultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, const IOHIDFloat *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetDoubleValueWithOptions(e, fields[i], values[i], options);
}
void IOHIDEventSetDoubleMultiple(IOHIDEventRef e, const IOHIDEventField *fields, const double *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetDoubleValueWithOptions(e, fields[i], values[i], 0);
}
void IOHIDEventSetDoubleMultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, const double *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetDoubleValueWithOptions(e, fields[i], values[i], options);
}
void IOHIDEventGetUInt64Multiple(IOHIDEventRef e, const IOHIDEventField *fields, uint64_t *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetUInt64ValueWithOptions(e, fields[i], 0);
}
void IOHIDEventSetUInt64Multiple(IOHIDEventRef e, const IOHIDEventField *fields, const uint64_t *values, CFIndex count) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetUInt64ValueWithOptions(e, fields[i], values[i], 0);
}
void IOHIDEventGetUInt64MultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, uint64_t *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) values[i] = IOHIDEventGetUInt64ValueWithOptions(e, fields[i], options);
}
void IOHIDEventSetUInt64MultipleWithOptions(IOHIDEventRef e, const IOHIDEventField *fields, const uint64_t *values, CFIndex count, IOOptionBits options) {
    for (CFIndex i = 0; i < count; i++) IOHIDEventSetUInt64ValueWithOptions(e, fields[i], values[i], options);
}

static void CollectOfType(IOHIDEventRef e, uint32_t type, IOOptionBits options, CFMutableArrayRef out) {
    if (EVT_TYPE(e) == type) {
        uint32_t flags = EVT_OPTIONS(e);
        if (options >= 0x10000000 || (flags & options) != 0 || (flags == 0 && options == 0)) CFArrayAppendValue(out, e);
    }
    if (e->children) {
        CFIndex n = CFArrayGetCount(e->children);
        for (CFIndex i = 0; i < n; i++) CollectOfType((IOHIDEventRef)CFArrayGetValueAtIndex(e->children, i), type, options, out);
    }
}
CFArrayRef IOHIDEventCreateArrayOfEventsWithType(IOHIDEventRef e, IOHIDEventType type, IOOptionBits options) {
    if (!((e->typeMask >> (type & 63)) & 1)) return NULL;
    CFMutableArrayRef a = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
    if (a) CollectOfType(e, type, options, a);
    return a;
}

IOHIDEventRef IOHIDEventCreateProgressEvent(CFAllocatorRef a, uint64_t ts, uint32_t progressType, IOOptionBits options,
                                            IOHIDFloat level) {
    IOHIDEventRef e = Make(a, 18, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, progressType);
    StoreLE(EVT_DATA(e) + 20, 4, (uint32_t)DoubleToI32(level));      /* the Mac stores the truncated integer, not IOFixed */
    return e;
}

/*
 * Sensor and device events.  Each creator below is written from its decompile in IOKit of macOS 26.7.2 (x86_64h): it calls
 * _IOHIDEventCreate and stores its arguments into the wire data (offsets from the start of the event data), IOFixed values
 * with the Mac's conversion (NaN gives 0x80000000).  Signature order follows the x86-64 register order of the decompile
 * (floating point arguments first in their own order, then integers); tests/hid/evdiff.c compares the bytes with Apple's.
 */
static void StoreF64(IOHIDEventRef e, unsigned off, double v) { memcpy(EVT_DATA(e) + off, &v, 8); }

static IOHIDEventRef MakeMotion(CFAllocatorRef a, uint64_t ts, uint32_t type, double x, double y, double z, uint32_t motionType,
                                uint32_t subType, uint32_t sequence, IOOptionBits options) {
    IOHIDEventRef e = Make(a, type, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, FixedFromDouble(x));
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(y));
    StoreLE(EVT_DATA(e) + 24, 4, FixedFromDouble(z));
    StoreLE(EVT_DATA(e) + 28, 4, motionType);
    StoreLE(EVT_DATA(e) + 32, 4, subType);
    StoreLE(EVT_DATA(e) + 36, 4, sequence);
    return e;
}
IOHIDEventRef IOHIDEventCreateAccelerometerEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z, IOOptionBits options) {
    return MakeMotion(a, ts, 13, x, y, z, 0, 0, 0, options);
}
IOHIDEventRef IOHIDEventCreateAccelerometerEventWithType(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                         uint32_t type, uint32_t subType, uint32_t sequence, IOOptionBits options) {
    return MakeMotion(a, ts, 13, x, y, z, type, subType, sequence, options);
}
IOHIDEventRef IOHIDEventCreateGyroEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z, IOOptionBits options) {
    return MakeMotion(a, ts, 20, x, y, z, 0, 0, 0, options);
}
IOHIDEventRef IOHIDEventCreateGyroEventWithType(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                uint32_t type, uint32_t subType, uint32_t sequence, IOOptionBits options) {
    return MakeMotion(a, ts, 20, x, y, z, type, subType, sequence, options);
}
IOHIDEventRef IOHIDEventCreateCompassEvent(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z, IOOptionBits options) {
    return MakeMotion(a, ts, 21, x, y, z, 0, 0, 0, options);
}
IOHIDEventRef IOHIDEventCreateCompassEventWithType(CFAllocatorRef a, uint64_t ts, IOHIDFloat x, IOHIDFloat y, IOHIDFloat z,
                                                   uint32_t type, uint32_t subType, uint32_t sequence, IOOptionBits options) {
    return MakeMotion(a, ts, 21, x, y, z, type, subType, sequence, options);
}

IOHIDEventRef IOHIDEventCreateAmbientLightSensorEvent(CFAllocatorRef a, uint64_t ts, uint32_t level, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 12, ts, options | kOptAbsolute);
    if (e) StoreLE(EVT_DATA(e) + 16, 4, level);
    return e;
}
/* "Proximty" is how Apple spells these exports */
IOHIDEventRef IOHIDEventCreateProximtyEvent(CFAllocatorRef a, uint64_t ts, uint16_t mask, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 14, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 2, mask);
    StoreLE(EVT_DATA(e) + 18, 2, 0);
    return e;
}
IOHIDEventRef IOHIDEventCreateProximtyLevelEvent(CFAllocatorRef a, uint64_t ts, uint16_t mask, uint32_t level, IOOptionBits options) {
    IOHIDEventRef e = IOHIDEventCreateProximtyEvent(a, ts, mask, options);
    if (e) StoreLE(EVT_DATA(e) + 20, 4, level);
    return e;
}
IOHIDEventRef IOHIDEventCreateProximtyProbabilityEvent(CFAllocatorRef a, uint64_t ts, uint16_t mask, uint32_t probability, IOOptionBits options) {
    IOHIDEventRef e = IOHIDEventCreateProximtyLevelEvent(a, ts, mask, probability, options);
    if (e) StoreLE(EVT_DATA(e) + 18, 2, 1);
    return e;
}
/* the double comes first in the register order, as in the decompile */
IOHIDEventRef IOHIDEventCreateAtmosphericPressureEvent(IOHIDFloat level, CFAllocatorRef a, uint64_t ts, uint32_t sequence, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 31, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, FixedFromDouble(level));
    StoreLE(EVT_DATA(e) + 20, 4, sequence);
    return e;
}

IOHIDEventRef IOHIDEventCreatePolarOrientationEvent(IOHIDFloat x, IOHIDFloat y, IOHIDFloat z, CFAllocatorRef a, uint64_t ts, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 10, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, FixedFromDouble(x));
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(y));
    StoreLE(EVT_DATA(e) + 24, 4, FixedFromDouble(z));
    StoreLE(EVT_DATA(e) + 32, 4, 0);
    return e;
}
IOHIDEventRef IOHIDEventCreateOrientationEvent(IOHIDFloat x, IOHIDFloat y, IOHIDFloat z, CFAllocatorRef a, uint64_t ts, IOOptionBits options) {
    return IOHIDEventCreatePolarOrientationEvent(x, y, z, a, ts, options);
}
IOHIDEventRef IOHIDEventCreateQuaternionOrientationEvent(IOHIDFloat qx, IOHIDFloat qy, IOHIDFloat qz, IOHIDFloat qw, CFAllocatorRef a,
                                                         uint64_t ts, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 10, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, FixedFromDouble(qx));
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(qy));
    StoreLE(EVT_DATA(e) + 24, 4, FixedFromDouble(qz));
    StoreLE(EVT_DATA(e) + 28, 4, FixedFromDouble(qw));
    StoreLE(EVT_DATA(e) + 32, 4, 3);
    return e;
}
IOHIDEventRef IOHIDEventCreateDeviceOrientationEventWithUsage(CFAllocatorRef a, uint64_t ts, uint32_t usage) {
    IOHIDEventRef e = Make(a, 10, ts, 0);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 32, 4, 1);
    StoreLE(EVT_DATA(e) + 16, 4, usage);
    return e;
}

IOHIDEventRef IOHIDEventCreateZoomToggleEvent(CFAllocatorRef a, uint64_t ts) { return Make(a, 22, ts, 0); }
IOHIDEventRef IOHIDEventCreateBrightnessEvent(CFAllocatorRef a, uint64_t ts, uint32_t v0, uint32_t v1, uint64_t v2, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 38, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, v0);
    StoreLE(EVT_DATA(e) + 20, 4, v1);
    StoreLE(EVT_DATA(e) + 24, 8, v2);
    return e;
}
IOHIDEventRef IOHIDEventCreateBiometricEvent(IOHIDFloat level, CFAllocatorRef a, uint64_t ts, uint32_t eventType, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 29, ts, options | kOptAbsolute);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, eventType);
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(level));
    StoreLE(EVT_DATA(e) + 24, 4, 0);
    EVT_DATA(e)[32] = 0;
    return e;
}
IOHIDEventRef IOHIDEventCreateHeartRateEvent(CFAllocatorRef a, uint64_t ts, uint32_t bpm) {
    IOHIDEventRef e = Make(a, 43, ts, 0);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, bpm);
    StoreF64(e, 24, 1.0);
    StoreLE(EVT_DATA(e) + 32, 2, 0);
    StoreLE(EVT_DATA(e) + 36, 4, 0);
    return e;
}
IOHIDEventRef IOHIDEventCreateMotionActivtyEvent(IOHIDFloat confidence, CFAllocatorRef a, uint64_t ts, uint32_t activity) {
    IOHIDEventRef e = Make(a, 33, ts, 0);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(confidence));
    StoreLE(EVT_DATA(e) + 16, 4, activity);
    return e;
}
IOHIDEventRef IOHIDEventCreateMotionGestureEvent(IOHIDFloat progress, CFAllocatorRef a, uint64_t ts, uint32_t gesture) {
    IOHIDEventRef e = Make(a, 34, ts, 0);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 20, 4, FixedFromDouble(progress));
    StoreLE(EVT_DATA(e) + 16, 4, gesture);
    return e;
}
IOHIDEventRef IOHIDEventCreateGameControllerEvent(CFAllocatorRef a, uint64_t ts, uint32_t v0, uint32_t v1, uint32_t v2, uint32_t v3,
                                                  uint32_t v4, uint32_t v5, uint32_t v6, uint32_t v7, uint32_t v8, uint32_t v9,
                                                  uint32_t v10, uint32_t v11, uint32_t v12, uint32_t v13, uint32_t v14, uint32_t v15,
                                                  uint32_t v16, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 35, ts, options);
    if (!e) return NULL;
    const uint32_t v[17] = {v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16};
    for (unsigned i = 0; i < 17; i++) StoreLE(EVT_DATA(e) + 16 + 4 * i, 4, v[i]);
    return e;
}
IOHIDEventRef IOHIDEventCreateTouchSensitiveButtonEvent(IOHIDFloat x, IOHIDFloat y, CFAllocatorRef a, uint64_t ts, uint16_t usagePage,
                                                        uint16_t usage, int32_t state, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 42, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 2, usagePage);
    StoreLE(EVT_DATA(e) + 18, 2, usage);
    StoreF64(e, 24, x);
    StoreF64(e, 32, y);
    EVT_DATA(e)[40] = state != 0;
    StoreLE(EVT_DATA(e) + 44, 4, 0);
    for (unsigned o = 48; o <= 72; o += 8) StoreLE(EVT_DATA(e) + o, 8, 0x7ff8000000000000ull);      /* NaN: no radius */
    return e;
}
IOHIDEventRef IOHIDEventCreateTouchSensitiveButtonEventWithRadius(IOHIDFloat r0, IOHIDFloat r1, IOHIDFloat x, IOHIDFloat y, IOHIDFloat r2,
                                                                  IOHIDFloat r3, CFAllocatorRef a, uint64_t ts, uint16_t usagePage,
                                                                  uint16_t usage, uint32_t v44, int32_t state, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 42, ts, options);
    if (!e) return NULL;
    StoreF64(e, 48, r0);
    StoreF64(e, 56, r1);
    StoreF64(e, 24, x);
    StoreF64(e, 32, y);
    StoreF64(e, 64, r2);
    StoreF64(e, 72, r3);
    StoreLE(EVT_DATA(e) + 44, 4, v44);
    StoreLE(EVT_DATA(e) + 16, 2, usagePage);
    StoreLE(EVT_DATA(e) + 18, 2, usage);
    EVT_DATA(e)[40] = state != 0;
    return e;
}
IOHIDEventRef IOHIDEventCreateForceStageEvent(IOHIDFloat d0, IOHIDFloat d1, IOHIDFloat d2, IOHIDFloat d3, IOHIDFloat d4, CFAllocatorRef a,
                                              uint64_t ts, uint32_t v0, uint8_t v1, IOOptionBits options) {
    IOHIDEventRef e = Make(a, 41, ts, options);
    if (!e) return NULL;
    StoreLE(EVT_DATA(e) + 16, 4, v0);
    EVT_DATA(e)[20] = v1;
    StoreF64(e, 24, d0);
    StoreF64(e, 32, d1);
    StoreF64(e, 40, d2);
    StoreF64(e, 48, d3);
    StoreF64(e, 56, d4);
    return e;
}
