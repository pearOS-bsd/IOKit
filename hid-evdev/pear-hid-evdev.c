/* SPDX-License-Identifier: BSD-2-Clause
 * pear-hid-evdev: the HID drivers of a pearOS machine.  On the Mac an input device is an IOHIDEventService of the kernel, and the HID event system (hosted by the window server)
 * takes its events; here the devices are FreeBSD's /dev/input/event* and each one is a virtual service of that event system (IOHIDVirtualServiceClient, Apple's own way for a
 * service in a program).  A Mach-O program, root (the evdev nodes are root's).  When the event system (re)appears (the notification
 * com.apple.iohideventsystem.available: the window server started after us, or again), the services are made anew: those made before it are not in it.
 *	pear-hid-evdev [-v] [directory, default /dev/input] */
#include "translate.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <notify.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* FreeBSD's <dev/evdev/input.h>: the ioctl numbers are made with the same macros on both systems */
struct ev_event { int64_t sec, usec; uint16_t type, code; int32_t value; };
struct ev_absinfo { int32_t value, minimum, maximum, fuzz, flat, resolution; };
#define EVGNAME(len)	_IOC(IOC_OUT, 'E', 0x06, len)
#define EVGBIT(ev, len)	_IOC(IOC_OUT, 'E', 0x20 + (ev), len)
#define EVGABS(a)	_IOR('E', 0x40 + (a), struct ev_absinfo)

#define MAXDEV 32
struct dev { struct pear_dev d; int fd; dev_t rdev; IOHIDVirtualServiceClientRef vs; };
static struct dev devs[MAXDEV];
static IOHIDEventSystemClientRef client;
static int verbose;
static int renew;				/* set on the queue, taken by the main loop: __atomic (the open header tree has no stdatomic.h) */

static void dispatch(struct pear_dev *d, IOHIDEventRef e)
{
	struct dev *v = d->ctx;
	if (verbose) fprintf(stderr, "pear-hid-evdev: fd %d: event type %u\n", v->fd, IOHIDEventGetType(e));
	if (!IOHIDVirtualServiceClientDispatchEvent(v->vs, e)) { fprintf(stderr, "pear-hid-evdev: the event system refused an event: leaving\n"); exit(1); }
}

static int bit(const unsigned char *b, int n) { return b[n / 8] >> (n % 8) & 1; }

static CFDictionaryRef properties(const char *name, int usage_page, int usage, const char *path)
{
	CFNumberRef p = CFNumberCreate(NULL, kCFNumberIntType, &usage_page), u = CFNumberCreate(NULL, kCFNumberIntType, &usage);
	CFStringRef n = CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8), t = CFStringCreateWithCString(NULL, path, kCFStringEncodingUTF8);
	if (!n) n = CFSTR("input device");
	const void *k[] = { CFSTR("PrimaryUsagePage"), CFSTR("PrimaryUsage"), CFSTR("Product"), CFSTR("Transport"), CFSTR("pearOSDevice") };
	const void *v[] = { p, u, n, CFSTR("evdev"), t };
	return CFDictionaryCreate(NULL, k, v, 5, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);	/* kept: a few devices */
}

static void add(const char *path)
{
	struct stat st;
	if (stat(path, &st) < 0) return;
	struct dev *v = NULL;
	for (int i = 0; i < MAXDEV; i++) {
		if (devs[i].fd >= 0 && devs[i].rdev == st.st_rdev) return;
		if (devs[i].fd < 0 && !v) v = &devs[i];
	}
	if (!v) return;
	int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) return;
	char name[128] = "";
	unsigned char keys[96], rel[8], abs[8];
	memset(keys, 0, sizeof keys); memset(rel, 0, sizeof rel); memset(abs, 0, sizeof abs);
	(void)ioctl(fd, EVGNAME(sizeof name - 1), name);
	(void)ioctl(fd, EVGBIT(1, sizeof keys), keys);
	(void)ioctl(fd, EVGBIT(2, sizeof rel), rel);
	(void)ioctl(fd, EVGBIT(3, sizeof abs), abs);
	pear_dev_init(&v->d, dispatch, v);
	int page = 1, usage = 6;							/* generic desktop: keyboard */
	struct ev_absinfo ax, ay;
	if (bit(abs, 0) && bit(abs, 1) && ioctl(fd, EVGABS(0), &ax) == 0 && ioctl(fd, EVGABS(1), &ay) == 0 && ax.maximum > ax.minimum && ay.maximum > ay.minimum) {
		if (bit(keys, 0x145)) { pear_dev_set_touchpad(&v->d, ax.minimum, ax.maximum, ay.minimum, ay.maximum); page = 0x0d; usage = 5; }	/* BTN_TOOL_FINGER: a touchpad */
		else { pear_dev_set_abs(&v->d, 0, ax.minimum, ax.maximum); pear_dev_set_abs(&v->d, 1, ay.minimum, ay.maximum); usage = 2; }	/* tablet, touch screen */
	} else if (bit(rel, 0) || bit(rel, 1)) usage = 2;				/* mouse */
	CFDictionaryRef props = properties(name, page, usage, path);
	static const struct pear_vs_callbacks cb;
	v->vs = IOHIDVirtualServiceClientCreateWithCallbacks(client, props, &cb, NULL, NULL);
	CFRelease(props);
	if (!v->vs) { fprintf(stderr, "pear-hid-evdev: no HID event system (no virtual service for %s): leaving\n", path); exit(1); }
	v->fd = fd; v->rdev = st.st_rdev;
	fprintf(stderr, "pear-hid-evdev: %s \"%s\": %s\n", path, name, page == 0x0d ? "touchpad" : usage == 6 ? "keyboard" : v->d.has_abs ? "absolute pointer" : "mouse");
}

static void drop(struct dev *v)
{
	IOHIDVirtualServiceClientRemove(v->vs); CFRelease(v->vs); v->vs = NULL;
	close(v->fd); v->fd = -1;
}

static void scan(const char *dir)
{
	DIR *d = opendir(dir);
	struct dirent *de;
	if (!d) return;
	while ((de = readdir(d))) {
		if (strncmp(de->d_name, "event", 5)) continue;
		char path[512];
		snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
		add(path);
	}
	closedir(d);
}

static void connect_client(dispatch_queue_t q)
{
	client = IOHIDEventSystemClientCreateWithType(NULL, 1 /* monitor */, NULL);
	if (!client) { fprintf(stderr, "pear-hid-evdev: no event system client\n"); exit(1); }
	IOHIDEventSystemClientSetDispatchQueue(client, q);
	IOHIDEventSystemClientActivate(client);
}

static void take(struct dev *v)
{
	struct ev_event ev[64];
	for (;;) {
		ssize_t n = read(v->fd, ev, sizeof ev);
		if (n < 0 && errno == EAGAIN) return;
		if (n <= 0) { drop(v); return; }
		for (size_t i = 0; i < (size_t)n / sizeof ev[0]; i++) pear_dev_event(&v->d, ev[i].type, ev[i].code, ev[i].value, ev[i].sec * 1000.0 + ev[i].usec / 1000.0);
	}
}

int main(int argc, char **argv)
{
	const char *dir = "/dev/input";
	for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "-v")) verbose = 1; else dir = argv[i];
	for (int i = 0; i < MAXDEV; i++) devs[i].fd = -1;
	dispatch_queue_t q = dispatch_queue_create("com.pearos.hid-evdev", DISPATCH_QUEUE_SERIAL);
	int token;
	notify_register_dispatch("com.apple.iohideventsystem.available", &token, q, ^(int t) { (void)t; __atomic_store_n(&renew, 1, __ATOMIC_SEQ_CST); });
	connect_client(q);
	for (;;) {
		if (__atomic_exchange_n(&renew, 0, __ATOMIC_SEQ_CST)) {				/* the old client is left alone: Apple's code may still be using it on the queue */
			for (int i = 0; i < MAXDEV; i++) if (devs[i].fd >= 0) drop(&devs[i]);
			connect_client(q);
		}
		scan(dir);							/* hot plug: every two seconds, and after a device left */
		struct pollfd p[MAXDEV];
		int map[MAXDEV], n = 0;
		for (int i = 0; i < MAXDEV; i++) if (devs[i].fd >= 0) { p[n].fd = devs[i].fd; p[n].events = POLLIN; map[n++] = i; }
		time_t until = time(NULL) + 2;
		do {
			int momentum = 0;
			struct timespec now;
			clock_gettime(CLOCK_REALTIME, &now);		/* the clock of the events' times */
			for (int i = 0; i < n; i++) if (devs[map[i]].fd >= 0) momentum |= pear_dev_tick(&devs[map[i]].d, now.tv_sec * 1000.0 + now.tv_nsec / 1e6);
			int got = poll(p, (nfds_t)n, momentum ? 16 : 2000);
			if (got < 0 || (got == 0 && !momentum)) break;
			int gone = 0;
			for (int i = 0; i < n; i++) if (p[i].revents) { take(&devs[map[i]]); if (devs[map[i]].fd < 0) gone = 1; }
			if (gone) break;
		} while (time(NULL) < until);
	}
}
