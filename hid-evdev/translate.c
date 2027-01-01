/* SPDX-License-Identifier: BSD-2-Clause
 * evdev reports to IOHIDEvents.  A key is a keyboard event at once; motion, buttons and wheel are collected and dispatched at SYN_REPORT, as a HID report is: a pointer event
 * (relative counts, or the position as a fraction of the device's range with the absolute option) with the buttons, and a scroll event.  A touchpad goes through touchpad.c
 * first (finger motion, taps, two-finger scrolling, multi-finger gestures), whose output comes back here. */
#include "translate.h"
#include "pear_hid_usage.h"
#include <string.h>

void pear_dev_init(struct pear_dev *d, void (*emit)(struct pear_dev *, IOHIDEventRef), void *ctx)
{
	memset(d, 0, sizeof *d); d->emit = emit; d->ctx = ctx; d->nominal.sw = 1920; d->nominal.sh = 1080;
}
void pear_dev_set_abs(struct pear_dev *d, int axis, int min, int max) { d->has_abs = 1; d->abs_min[axis & 1] = min; d->abs_max[axis & 1] = max; }
void pear_dev_set_touchpad(struct pear_dev *d, int minx, int maxx, int miny, int maxy) { d->is_tp = 1; ws_tp_init(&d->tp, minx, maxx, miny, maxy); }

static void emit(struct pear_dev *d, IOHIDEventRef e) { if (!e) return; d->emit(d, e); CFRelease(e); }

static double fraction(struct pear_dev *d, int a)
{
	double r = (double)d->abs_max[a] - d->abs_min[a];
	return r > 0 ? ((double)d->abs_val[a] - d->abs_min[a]) / r : 0;
}

static void flush(struct pear_dev *d)
{
	uint64_t ts = mach_absolute_time();
	if (d->abs_dirty) {
		emit(d, IOHIDEventCreateRelativePointerEvent(NULL, ts, fraction(d, 0), fraction(d, 1), 0, d->buttons, d->sent, PEAR_HID_OPTION_ABSOLUTE));
		d->sent = d->buttons; d->abs_dirty = 0;
		if (d->dx || d->dy) { emit(d, IOHIDEventCreateRelativePointerEvent(NULL, ts, d->dx, d->dy, 0, d->buttons, d->sent, 0)); d->dx = d->dy = 0; }
	} else if (d->dx || d->dy || d->buttons != d->sent) {
		emit(d, IOHIDEventCreateRelativePointerEvent(NULL, ts, d->dx, d->dy, 0, d->buttons, d->sent, 0));
		d->sent = d->buttons; d->dx = d->dy = 0;
	}
	if (d->wheel || d->hwheel) { emit(d, IOHIDEventCreateScrollEvent(NULL, ts, d->hwheel, d->wheel, 0, 0)); d->wheel = d->hwheel = 0; }
}

static void take(struct pear_dev *d, int type, int code, int value)
{
	switch (type) {
	case WSI_EV_SYN:
		if (code == 0) flush(d);
		break;
	case WSI_EV_REL:
		if (code == 0) d->dx += value; else if (code == 1) d->dy += value;		/* REL_X, REL_Y */
		else if (code == 8) d->wheel += value; else if (code == 6) d->hwheel += value;	/* REL_WHEEL, REL_HWHEEL (the high resolution twins are the same motion again) */
		break;
	case WSI_EV_ABS:
		if (d->has_abs && (code == 0 || code == 1)) { d->abs_val[code] = value; d->abs_dirty = 1; }
		break;
	case WSI_EV_KEY: {
		int bit = code >= 0x110 && code <= 0x114 ? code - 0x110 : code == 0x14a || code == 0x14b ? 0 : -1;	/* BTN_LEFT..BTN_EXTRA; a touch or a stylus tip is the primary button */
		if (bit >= 0) { d->buttons = value ? d->buttons | 1u << bit : d->buttons & ~(1u << bit); break; }
		const struct pear_hid_usage *u = pear_hid_from_evdev(code);
		if (!u || value < 0 || value > 2) break;
		if (d->buttons != d->sent || d->dx || d->dy || d->abs_dirty) flush(d);		/* keep the order of the report */
		IOHIDEventRef e = IOHIDEventCreateKeyboardEvent(NULL, mach_absolute_time(), u->page, u->usage, value != 0, 0);
		if (e && value == 2) IOHIDEventSetRepeat(e, true);
		emit(d, e);
		break;
	}
	}
}

int pear_dev_tick(struct pear_dev *d, double now_ms) { return d->is_tp && ws_tp_tick(&d->tp, d, now_ms); }

/* what touchpad.c makes */
void ws_tp_scroll(ws_server *d, double dx, double dy, int phase, int momentum)
{
	IOHIDEventRef e = IOHIDEventCreateScrollEvent(NULL, mach_absolute_time(), dx, dy, 0, 0);
	if (!e) return;
	if (phase) IOHIDEventSetPhase(e, (uint8_t)phase);
	if (momentum) IOHIDEventSetScrollMomentum(e, momentum);
	emit(d, e);
}
void ws_tp_gesture(ws_server *d, int type, double value, int phase)
{
	uint64_t ts = mach_absolute_time();
	IOHIDEventRef e = type == TP_SCALE ? IOHIDEventCreateScaleEvent(NULL, ts, 0, 0, value, 0) : IOHIDEventCreateRotationEvent(NULL, ts, 0, 0, value, 0);
	if (!e) return;
	IOHIDEventSetPhase(e, (uint8_t)phase);
	emit(d, e);
}
void ws_input_feed(ws_input *in, ws_server *d, int type, int code, int value) { (void)in; take(d, type, code, value); }

void pear_dev_event(struct pear_dev *d, int type, int code, int value, double now_ms)
{
	if (d->is_tp) ws_tp_event(&d->tp, &d->nominal, d, type, code, value, now_ms);
	else take(d, type, code, value);
}
