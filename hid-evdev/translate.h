/* SPDX-License-Identifier: BSD-2-Clause
 * The reports of one evdev device as IOHIDEvents (translate.c). */
#ifndef PEAR_HID_TRANSLATE_H
#define PEAR_HID_TRANSLATE_H
#include "hid_private.h"
#include "ws_input.h"
#include "ws_touchpad.h"

struct pear_dev {
	void (*emit)(struct pear_dev *, IOHIDEventRef);	/* takes a reference of its own if it keeps the event */
	void *ctx;
	int is_tp, has_abs;
	int abs_min[2], abs_max[2], abs_val[2], abs_dirty;
	int dx, dy, wheel, hwheel;
	uint32_t buttons, sent;				/* held now, and as last dispatched */
	ws_tp tp;
	ws_input nominal;
};

void pear_dev_init(struct pear_dev *, void (*emit)(struct pear_dev *, IOHIDEventRef), void *ctx);
void pear_dev_set_abs(struct pear_dev *, int axis, int min, int max);
void pear_dev_set_touchpad(struct pear_dev *, int minx, int maxx, int miny, int maxy);
void pear_dev_event(struct pear_dev *, int type, int code, int value, double now_ms);	/* one struct input_event */
int pear_dev_tick(struct pear_dev *, double now_ms);		/* a touchpad's momentum: call every 16 ms while it returns 1 */
#endif
