/* SPDX-License-Identifier: BSD-2-Clause
 * evdev reports in, the IOHIDEvents they make out (macOS: Apple's IOKit builds and reads the events). */
#include "translate.h"
#include "pear_hid_usage.h"
#include <stdio.h>
#include <string.h>

static char out[2048];
static int fails;

static void rec(struct pear_dev *d, IOHIDEventRef e)
{
	(void)d;
	uint32_t t = IOHIDEventGetType(e);
	char s[160] = "";
	if (t == PEAR_HID_KEYBOARD) snprintf(s, sizeof s, "k%ld:%02lx%s%s ", IOHIDEventGetIntegerValue(e, PEAR_HID_FIELD(t, 0)), IOHIDEventGetIntegerValue(e, PEAR_HID_FIELD(t, 1)), IOHIDEventGetIntegerValue(e, PEAR_HID_FIELD(t, 2)) ? "+" : "-", IOHIDEventIsRepeat(e) ? "r" : "");
	else if (t == PEAR_HID_POINTER) snprintf(s, sizeof s, "%s%.2f,%.2f,b%ld ", IOHIDEventIsAbsolute(e) ? "a" : "p", IOHIDEventGetFloatValue(e, PEAR_HID_FIELD(t, 0)), IOHIDEventGetFloatValue(e, PEAR_HID_FIELD(t, 1)), IOHIDEventGetIntegerValue(e, PEAR_HID_FIELD(t, 3)));
	else if (t == PEAR_HID_SCROLL) { snprintf(s, sizeof s, "s%.0f,%.0f", IOHIDEventGetFloatValue(e, PEAR_HID_FIELD(t, 0)), IOHIDEventGetFloatValue(e, PEAR_HID_FIELD(t, 1)));
		if (IOHIDEventGetPhase(e)) snprintf(s + strlen(s), sizeof s - strlen(s), "p%u", IOHIDEventGetPhase(e));
		if (IOHIDEventGetScrollMomentum(e)) snprintf(s + strlen(s), sizeof s - strlen(s), "m%u", IOHIDEventGetScrollMomentum(e));
		strlcat(s, " ", sizeof s); }
	else if (t == 5 || t == 7) snprintf(s, sizeof s, "%c%.2fp%u ", t == 5 ? 'R' : 'Z', IOHIDEventGetFloatValue(e, PEAR_HID_FIELD(t, 2)), IOHIDEventGetPhase(e));
	strlcat(out, s, sizeof out);
}

static void want(const char *what, const char *w)
{
	if (strcmp(out, w)) { printf("FAIL %s: got \"%s\" want \"%s\"\n", what, out, w); fails++; } else printf("ok %s\n", what);
	out[0] = 0;
}

static void ev(struct pear_dev *d, int type, int code, int value, double ms) { pear_dev_event(d, type, code, value, ms); }

int main(void)
{
	struct pear_dev d;
	pear_dev_init(&d, rec, NULL);
	ev(&d, 1, 30, 1, 0); ev(&d, 0, 0, 0, 0); ev(&d, 1, 30, 2, 0); ev(&d, 1, 30, 0, 0); ev(&d, 1, 125, 1, 0); ev(&d, 1, 115, 1, 0);
	want("keys", "k7:04+ k7:04+r k7:04- k7:e3+ k12:e9+ ");
	ev(&d, 2, 0, 3, 0); ev(&d, 2, 1, -2, 0); ev(&d, 1, 0x110, 1, 0); want("nothing before SYN", "");
	ev(&d, 0, 0, 0, 0); want("motion and button in one report", "p3.00,-2.00,b1 ");
	ev(&d, 1, 0x110, 0, 0); ev(&d, 0, 0, 0, 0); want("release", "p0.00,0.00,b0 ");
	ev(&d, 2, 8, -1, 0); ev(&d, 2, 11, -120, 0); ev(&d, 0, 0, 0, 0); want("wheel once", "s0,-1 ");

	pear_dev_init(&d, rec, NULL); pear_dev_set_abs(&d, 0, 0, 100); pear_dev_set_abs(&d, 1, 0, 200);
	ev(&d, 1, 0x110, 1, 0); ev(&d, 3, 0, 25, 0); ev(&d, 3, 1, 150, 0); ev(&d, 0, 0, 0, 0); want("tablet: position with the button", "a0.25,0.75,b1 ");

	pear_dev_init(&d, rec, NULL); pear_dev_set_touchpad(&d, 0, 1000, 0, 1000);
	ev(&d, 1, 0x145, 1, 0); ev(&d, 1, 0x14a, 1, 0); ev(&d, 3, 0, 500, 0); ev(&d, 3, 1, 500, 0); ev(&d, 0, 0, 0, 0);
	ev(&d, 1, 0x14a, 0, 50); ev(&d, 0, 0, 0, 50); want("touchpad tap clicks", "p0.00,0.00,b1 p0.00,0.00,b0 ");
	/* two fingers: down, scroll, lift fast: may begin, began, changed, ended, then momentum until it stops */
#define TWO(x0, y0, x1, y1, ms) do { ev(&d, 3, 0x2f, 0, ms); ev(&d, 3, 0x35, x0, ms); ev(&d, 3, 0x36, y0, ms); ev(&d, 3, 0x2f, 1, ms); ev(&d, 3, 0x35, x1, ms); ev(&d, 3, 0x36, y1, ms); ev(&d, 3, 0, x0, ms); ev(&d, 3, 1, y0, ms); ev(&d, 0, 0, 0, ms); } while (0)
	pear_dev_init(&d, rec, NULL); pear_dev_set_touchpad(&d, 0, 1000, 0, 1000);
	ev(&d, 1, 0x14d, 1, 0); ev(&d, 1, 0x14a, 1, 0);
	TWO(400, 400, 600, 400, 0); TWO(400, 400, 600, 400, 10); TWO(400, 450, 600, 450, 20); TWO(400, 500, 600, 500, 30);
	ev(&d, 1, 0x14a, 0, 40); ev(&d, 0, 0, 0, 40);
	want("two finger scroll", "s0,0p128 s0,5p1 s0,5p2 s0,0p4 ");
	int more = pear_dev_tick(&d, 60);
	if (more && strstr(out, "m2")) printf("ok momentum starts\n"); else { printf("FAIL momentum: \"%s\"\n", out); fails++; }
	for (double t = 76; t < 5000 && pear_dev_tick(&d, t); t += 16) ;
	if (strstr(out, "m1") && strstr(out, "m4")) printf("ok momentum ends\n"); else { printf("FAIL momentum end: \"%s\"\n", out); fails++; }
	out[0] = 0;
	pear_dev_init(&d, rec, NULL); pear_dev_set_touchpad(&d, 0, 1000, 0, 1000);
	ev(&d, 1, 0x14d, 1, 0); ev(&d, 1, 0x14a, 1, 0);
	TWO(400, 500, 600, 500, 0); TWO(400, 500, 600, 500, 10); TWO(375, 500, 625, 500, 20);
	ev(&d, 1, 0x14a, 0, 400); ev(&d, 0, 0, 0, 400);
	want("pinch apart magnifies", "s0,0p128 s0,0p8 Z0.00p1 Z0.25p2 Z0.00p4 ");
	printf(fails ? "%d FAILED\n" : "all passed\n", fails);
	return fails != 0;
}
