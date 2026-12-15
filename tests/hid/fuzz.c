// Robustness of our IOHIDEvent code on hostile input: mutated serialised events go through CreateWithBytes and, when
// accepted, through every accessor and a second serialisation.  Build with the sanitizers (see run-fuzz.sh).
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef struct __IOHIDEvent *R;
extern R IOHIDEventCreateWithBytes(CFAllocatorRef, const uint8_t *, CFIndex);
extern CFDataRef IOHIDEventCreateData(CFAllocatorRef, R);
extern R IOHIDEventCreate(CFAllocatorRef, uint32_t, uint64_t, uint32_t);
extern R IOHIDEventCreateCopy(CFAllocatorRef, R);
extern CFIndex IOHIDEventGetIntegerValue(R, uint32_t);
extern double IOHIDEventGetDoubleValue(R, uint32_t);
extern void IOHIDEventSetIntegerValue(R, uint32_t, CFIndex);
extern void IOHIDEventSetDoubleValue(R, uint32_t, double);
extern void IOHIDEventAppendEvent(R, R);
extern uint8_t *IOHIDEventGetDataValue(R, uint32_t);
extern void IOHIDEventGetVendorDefinedData(R, uint8_t **, CFIndex *);
static uint32_t rnd(void) { static uint64_t s = 88172645463325252ull; s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); }
static void exercise(R e) {
    for (uint32_t t = 0; t < 46; t++) for (uint32_t i = 0; i < 40; i += 1) {
        uint32_t f = (t << 16) | i; (void)IOHIDEventGetIntegerValue(e, f); (void)IOHIDEventGetDoubleValue(e, f);
        if ((i & 7) == 0) { IOHIDEventSetIntegerValue(e, f, (CFIndex)rnd()); IOHIDEventSetDoubleValue(e, f, (double)rnd() / 7.0); }
    }
    uint8_t *dp; CFIndex dl; IOHIDEventGetVendorDefinedData(e, &dp, &dl); (void)IOHIDEventGetDataValue(e, (30 << 16) | 3);
    CFDataRef d = IOHIDEventCreateData(0, e); if (d) CFRelease(d);
    R c = IOHIDEventCreateCopy(0, e); if (c) CFRelease(c);
}
int main(int argc, char **argv) {
    int iters = argc > 1 ? atoi(argv[1]) : 20000, accepted = 0;
    for (int it = 0; it < iters; it++) {
        R base = IOHIDEventCreate(0, (uint32_t)(rnd() % 44), 1, 0), k = IOHIDEventCreate(0, (uint32_t)(rnd() % 44), 2, 0);
        if (!base) continue;
        if (k && (rnd() & 1)) IOHIDEventAppendEvent(base, k);
        CFDataRef d = IOHIDEventCreateData(0, base);
        uint8_t buf[1024]; CFIndex n = CFDataGetLength(d); if (n > (CFIndex)sizeof buf) n = sizeof buf;
        memcpy(buf, CFDataGetBytePtr(d), n);
        CFRelease(d); CFRelease(base); if (k) CFRelease(k);
        int muts = rnd() % 6;
        for (int m = 0; m < muts; m++) buf[rnd() % n] = (uint8_t)rnd();
        if (rnd() % 7 == 0) n = rnd() % (n + 1);
        R e = IOHIDEventCreateWithBytes(0, buf, n);
        if (e) { accepted++; exercise(e); CFRelease(e); }
    }
    printf("fuzz: %d iterations, %d accepted, no crash\n", iters, accepted);
    return 0;
}
