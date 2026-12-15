// Prints which image provides the IOHIDEvent functions in this process (proves an override really loaded).
#include <dlfcn.h>
#include <stdio.h>
#include <CoreFoundation/CoreFoundation.h>
extern void *IOHIDEventCreate(CFAllocatorRef, unsigned, unsigned long long, unsigned);
extern const char *IOHIDEventGetTypeString(unsigned);
int main(void) {
    Dl_info i;
    if (dladdr((void *)IOHIDEventCreate, &i)) printf("IOHIDEventCreate from %s\n", i.dli_fname);
    if (dladdr((void *)IOHIDEventGetTypeString, &i)) printf("IOHIDEventGetTypeString from %s\n", i.dli_fname);
    return 0;
}
