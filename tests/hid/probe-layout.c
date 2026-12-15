// Probe of the IOHIDEvent field layout of whatever IOHIDEvent implementation the program links
// (Apple's IOKit, or ours).  For every event type and every field index it writes marker values
// with the public setters and records which bytes of the serialized event change.
// Output (machine readable, consumed by gen-field-table.py):
//   T type datalen sizefield name   one line per event type that can be created
//   F type index A:off:hex B:off:hex D:off:hex geti_after_A getd_after_B geti_after_70000
// A = SetIntegerValue(-1), B = SetDoubleValue(0.5), D = SetIntegerValue(1); off = first changed
// byte of the event data (queue-element header removed), hex = changed bytes.
// Build against Apple:  cc probe-layout.c -framework IOKit -framework CoreFoundation
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct __IOHIDEvent *IOHIDEventRef;
extern IOHIDEventRef IOHIDEventCreate(CFAllocatorRef, uint32_t type, uint64_t ts, uint32_t options);
extern void IOHIDEventSetIntegerValue(IOHIDEventRef, uint32_t field, CFIndex v);
extern void IOHIDEventSetDoubleValue(IOHIDEventRef, uint32_t field, double v);
extern CFIndex IOHIDEventGetIntegerValue(IOHIDEventRef, uint32_t field);
extern double IOHIDEventGetDoubleValue(IOHIDEventRef, uint32_t field);
extern CFDataRef IOHIDEventCreateData(CFAllocatorRef, IOHIDEventRef);
extern CFStringRef IOHIDEventTypeGetName(uint32_t);
#define HDR 28   /* IOHIDSystemQueueElement in front of the event data */

static int snap(IOHIDEventRef e, uint8_t *out, int max) {
    CFDataRef d = IOHIDEventCreateData(kCFAllocatorDefault, e);
    if (!d) return 0;
    int n = (int)CFDataGetLength(d); if (n > max) n = max;
    memcpy(out, CFDataGetBytePtr(d), n); CFRelease(d); return n;
}
static void diff(const uint8_t *a, const uint8_t *b, int n, char *out, size_t cap) {
    int first = -1, last = -1;
    for (int k = HDR; k < n; k++) if (a[k] != b[k]) { if (first < 0) first = k; last = k; }
    if (first < 0) { snprintf(out, cap, "-"); return; }
    int p = snprintf(out, cap, "%d:", first - HDR);
    for (int k = first; k <= last; k++) p += snprintf(out + p, cap - p, "%02x", b[k] ^ a[k] ? b[k] : 0);
}
int main(void) {
    for (uint32_t t = 0; t < 44; t++) {
        IOHIDEventRef base = IOHIDEventCreate(kCFAllocatorDefault, t, 1000, 0);
        if (!base) continue;
        uint8_t z[1024]; int zn = snap(base, z, sizeof z);
        char b[64] = "?"; CFStringRef nm = IOHIDEventTypeGetName(t);
        if (nm) CFStringGetCString(nm, b, sizeof b, kCFStringEncodingUTF8);
        uint32_t szf; memcpy(&szf, z + HDR, 4); printf("T %u %d %u %s\n", t, zn - HDR, szf, b);
        for (int i = 0; i < 48; i++) {
            uint32_t field = (t << 16) | i;
            char A[96], B[96], D[96]; uint8_t d[1024]; int n;
            IOHIDEventRef e = IOHIDEventCreate(kCFAllocatorDefault, t, 1000, 0);
            IOHIDEventSetIntegerValue(e, field, -1);
            n = snap(e, d, sizeof d); diff(z, d, n < zn ? n : zn, A, sizeof A);
            long ga = (long)IOHIDEventGetIntegerValue(e, field); CFRelease(e);
            e = IOHIDEventCreate(kCFAllocatorDefault, t, 1000, 0);
            IOHIDEventSetDoubleValue(e, field, 0.5);
            n = snap(e, d, sizeof d); diff(z, d, n < zn ? n : zn, B, sizeof B);
            double gb = IOHIDEventGetDoubleValue(e, field); CFRelease(e);
            e = IOHIDEventCreate(kCFAllocatorDefault, t, 1000, 0);
            IOHIDEventSetIntegerValue(e, field, 1);
            n = snap(e, d, sizeof d); diff(z, d, n < zn ? n : zn, D, sizeof D);
            CFRelease(e);
            e = IOHIDEventCreate(kCFAllocatorDefault, t, 1000, 0);
            IOHIDEventSetIntegerValue(e, field, 70000);
            long ge = (long)IOHIDEventGetIntegerValue(e, field); CFRelease(e);
            if (A[0] != '-' || B[0] != '-' || D[0] != '-')
                printf("F %u %d %s %s %s %ld %g %ld\n", t, i, A, B, D, ga, gb, ge);
        }
        CFRelease(base);
    }
    return 0;
}
