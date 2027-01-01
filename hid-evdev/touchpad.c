/* SPDX-License-Identifier: BSD-2-Clause
 * The touchpad gestures of ws_touchpad.h.  Same file as WindowServer's src/touchpad.c (the FreeBSD WindowServer's evdev input): on the Mac the gestures are recognised
 * below the window server, by the trackpad's driver, so they belong here. */
#include <math.h>
#include <string.h>
#include "ws_touchpad.h"

enum { ABS_X_ = 0, ABS_Y_ = 1, BTN_LEFT_ = 0x110, BTN_RIGHT_ = 0x111, BTN_TOUCH_ = 0x14a, BTN_TOOL_FINGER_ = 0x145, BTN_TOOL_QUINTTAP_ = 0x148, BTN_TOOL_DOUBLETAP_ = 0x14d, BTN_TOOL_TRIPLETAP_ = 0x14e, BTN_TOOL_QUADTAP_ = 0x14f, ABS_MT_SLOT_ = 0x2f, ABS_MT_X_ = 0x35, ABS_MT_Y_ = 0x36, ABS_MT_ID_ = 0x39,
       KEY_LEFTCTRL_ = 29, KEY_F4_ = 62, KEY_F11_ = 87, KEY_UP_ = 103, KEY_LEFT_ = 105, KEY_RIGHT_ = 106, KEY_DOWN_ = 108 };

void ws_tp_init(ws_tp *tp, int minx, int maxx, int miny, int maxy)
{
	memset(tp, 0, sizeof *tp); tp->minx = minx; tp->maxx = maxx > minx ? maxx : minx + 1; tp->miny = miny; tp->maxy = maxy > miny ? maxy : miny + 1; tp->natural = 1; tp->speed = 0.5;
}

static void click(ws_input *in, ws_server *srv, int button)
{
	ws_input_feed(in, srv, WSI_EV_KEY, button, 1); ws_input_feed(in, srv, WSI_EV_SYN, 0, 0);	/* the buttons are told at EV_SYN: press and release need a report each, or nothing is seen */
	ws_input_feed(in, srv, WSI_EV_KEY, button, 0); ws_input_feed(in, srv, WSI_EV_SYN, 0, 0);
}

/* a key chord, as if typed: modifier down, key down, key up, modifier up (mod 0 = the key alone) */
static void chord(ws_input *in, ws_server *srv, int mod, int key)
{
	if (mod) ws_input_feed(in, srv, WSI_EV_KEY, mod, 1);
	ws_input_feed(in, srv, WSI_EV_KEY, key, 1); ws_input_feed(in, srv, WSI_EV_KEY, key, 0);
	if (mod) ws_input_feed(in, srv, WSI_EV_KEY, mod, 0);
}

/* the centre of the fingers and their mean distance from it (0 when the pad reports only the first finger) */
static int centre(ws_tp *tp, double *cx, double *cy, double *spread)
{
	int n = 0; double sx = 0, sy = 0; for (int i = 0; i < 5; i++) if (tp->mt[i].active) { sx += tp->mt[i].x; sy += tp->mt[i].y; n++; }
	if (n >= 2) { *cx = sx / n; *cy = sy / n; double d = 0; for (int i = 0; i < 5; i++) if (tp->mt[i].active) d += hypot(tp->mt[i].x - *cx, tp->mt[i].y - *cy); *spread = d / n; return n; }
	*cx = tp->x; *cy = tp->y; *spread = 0; return 0;
}

static void gesture(ws_tp *tp, ws_input *in, ws_server *srv)
{
	double cx, cy, sp; int n = centre(tp, &cx, &cy, &sp);
	if (!tp->g_ref) { tp->g_ref = 1; tp->g_cx = cx; tp->g_cy = cy; tp->g_spread = sp; return; }
	if (tp->g_done) return;
	double rx = (double)(tp->maxx - tp->minx), ry = (double)(tp->maxy - tp->miny), dx = (cx - tp->g_cx) / rx, dy = (cy - tp->g_cy) / ry;
	if (tp->fingers >= 4 && n >= 4 && tp->g_spread > 0) {
		if (sp < 0.7 * tp->g_spread) { chord(in, srv, 0, KEY_F4_); tp->g_done = 1; return; }                        /* pinch: Launchpad */
		if (sp > 1.4 * tp->g_spread) { chord(in, srv, 0, KEY_F11_); tp->g_done = 1; return; }                       /* spread: Show Desktop */
	}
	if (fabs(dx) < 0.12 && fabs(dy) < 0.12) return;
	if (fabs(dx) >= fabs(dy)) chord(in, srv, KEY_LEFTCTRL_, dx < 0 ? KEY_RIGHT_ : KEY_LEFT_);                         /* fingers to the left: the next Space */
	else chord(in, srv, KEY_LEFTCTRL_, dy < 0 ? KEY_UP_ : KEY_DOWN_);                                              /* up: Mission Control, down: App Expose */
	tp->g_done = 1;
}

static void momentum_end(ws_tp *tp, ws_server *srv)
{
	if (tp->momentum) { tp->momentum = 0; ws_tp_scroll(srv, 0, 0, 0, TP_MOM_END); }
}

/* the two fingers left the pad, or became three: what they were doing ends */
static void two_end(ws_tp *tp, ws_server *srv, double now_ms)
{
	if (tp->two == TP_SCROLL && tp->began) {
		ws_tp_scroll(srv, 0, 0, TP_ENDED, 0);
		if (now_ms - tp->t_scroll < 60 && hypot(tp->vx, tp->vy) > 0.02) { tp->momentum = TP_MOM_START; tp->t_mom = now_ms; }		/* a flick: it goes on */
	} else if (tp->two == TP_ZOOM) ws_tp_gesture(srv, TP_SCALE, 0, TP_ENDED);
	else if (tp->two == TP_ROTATE) ws_tp_gesture(srv, TP_ROTATION, 0, TP_ENDED);
	else if (tp->two_ref) ws_tp_scroll(srv, 0, 0, TP_CANCELLED, 0);
	tp->two = TP_NONE; tp->two_ref = tp->began = 0;
}

int ws_tp_tick(ws_tp *tp, ws_server *srv, double now_ms)
{
	if (!tp->momentum) return 0;
	double dt = now_ms - tp->t_mom;
	if (dt < 15) return 1;
	if (dt > 100) dt = 16;
	tp->t_mom = now_ms;
	double k = pow(0.95, dt / 16);
	tp->vx *= k; tp->vy *= k;
	if (hypot(tp->vx, tp->vy) * 16 < 0.05) { momentum_end(tp, srv); return 0; }
	ws_tp_scroll(srv, tp->vx * dt, tp->vy * dt, 0, tp->momentum);
	tp->momentum = TP_MOM_CONTINUE;
	return 1;
}

/* two fingers at a report: which of scrolling, magnifying and rotating they do is decided by what moves first, and stays until they lift */
static void two_fingers(ws_tp *tp, ws_server *srv, double dx, double dy, double now_ms)
{
	double rx = (double)(tp->maxx - tp->minx), ry = (double)(tp->maxy - tp->miny);
	int a = -1, b = -1;
	for (int i = 0; i < 5; i++) if (tp->mt[i].active) { if (a < 0) a = i; else if (b < 0) b = i; }
	double d = 0, ang = 0, cx = tp->x, cy = tp->y;
	if (b >= 0) {
		double ex = tp->mt[b].x - tp->mt[a].x, ey = tp->mt[b].y - tp->mt[a].y;
		d = hypot(ex, ey); ang = atan2(-ey, ex); cx = (tp->mt[a].x + tp->mt[b].x) / 2.0; cy = (tp->mt[a].y + tp->mt[b].y) / 2.0;
	}
	if (!tp->two_ref) {
		tp->two_ref = 1; tp->two = TP_NONE; tp->d0 = tp->pd = d; tp->a0 = tp->pa = ang; tp->cx0 = tp->pcx = cx; tp->cy0 = tp->pcy = cy; tp->vx = tp->vy = 0; tp->t_scroll = now_ms;
		ws_tp_scroll(srv, 0, 0, TP_MAYBEGIN, 0);
		return;
	}
	if (b >= 0) { dx = cx - tp->pcx; dy = cy - tp->pcy; }		/* a pad without slots reports the first finger only: its motion scrolls */
	double turn = remainder(ang - tp->pa, 2 * M_PI);
	if (tp->two == TP_NONE) {
		double moved = hypot((cx - tp->cx0) / rx, (cy - tp->cy0) / ry);
		if (b >= 0 && tp->d0 > 0 && fabs(d - tp->d0) / tp->d0 > 0.08 && moved < 0.05) { tp->two = TP_ZOOM; ws_tp_scroll(srv, 0, 0, TP_CANCELLED, 0); ws_tp_gesture(srv, TP_SCALE, 0, TP_BEGAN); }
		else if (b >= 0 && fabs(remainder(ang - tp->a0, 2 * M_PI)) > 0.12 && moved < 0.05) { tp->two = TP_ROTATE; ws_tp_scroll(srv, 0, 0, TP_CANCELLED, 0); ws_tp_gesture(srv, TP_ROTATION, 0, TP_BEGAN); }
		else if (moved > 0.015 || (b < 0 && (dx || dy))) tp->two = TP_SCROLL;
	}
	if (tp->two == TP_ZOOM && tp->pd > 0 && d != tp->pd) ws_tp_gesture(srv, TP_SCALE, (d - tp->pd) / tp->pd, TP_CHANGED);
	else if (tp->two == TP_ROTATE && turn) ws_tp_gesture(srv, TP_ROTATION, turn, TP_CHANGED);
	else if (tp->two == TP_SCROLL && fabs(dx) < 0.3 * rx && fabs(dy) < 0.3 * ry && (dx || dy)) {
		double lx = (tp->natural ? -dx : dx) / rx * 100, ly = (tp->natural ? dy : -dy) / ry * 100;		/* the pad's height is a thousand points; natural: the content follows the fingers */
		double dt = now_ms - tp->t_scroll; if (dt < 4) dt = 4; if (dt > 100) dt = 100;
		tp->vx = 0.5 * tp->vx + 0.5 * lx / dt; tp->vy = 0.5 * tp->vy + 0.5 * ly / dt; tp->t_scroll = now_ms;
		ws_tp_scroll(srv, lx, ly, tp->began ? TP_CHANGED : TP_BEGAN, 0);
		tp->began = 1;
	}
	tp->pd = d; tp->pa = ang; tp->pcx = cx; tp->pcy = cy;
}

static void count_fingers(ws_tp *tp, int code, int value)
{
	int n = code == BTN_TOOL_FINGER_ ? 1 : code == BTN_TOOL_DOUBLETAP_ ? 2 : code == BTN_TOOL_TRIPLETAP_ ? 3 : code == BTN_TOOL_QUADTAP_ ? 4 : 5;
	if (value) tp->fingers = n; else if (tp->fingers == n) tp->fingers = 0;
	if (tp->fingers > tp->maxf) tp->maxf = tp->fingers;
	tp->have_last = 0; tp->g_ref = 0;                                       /* the reference point changes with the number of fingers */
}

void ws_tp_event(ws_tp *tp, ws_input *in, ws_server *srv, int type, int code, int value, double now_ms)
{
	if (type == WSI_EV_ABS && code >= ABS_MT_SLOT_ && code <= ABS_MT_ID_) {                    /* multi-touch slots: positions of up to five fingers */
		if (code == ABS_MT_SLOT_) tp->mt_slot = value >= 0 && value < 5 ? value : 4;
		else if (code == ABS_MT_X_) { tp->mt[tp->mt_slot].x = value; tp->mt[tp->mt_slot].active = 1; }
		else if (code == ABS_MT_Y_) { tp->mt[tp->mt_slot].y = value; tp->mt[tp->mt_slot].active = 1; }
		else if (code == ABS_MT_ID_ && value < 0) tp->mt[tp->mt_slot].active = 0;
		tp->dirty = 1; return;
	}
	if (type == WSI_EV_ABS) { if (code == ABS_X_) { tp->x = value; tp->dirty = 1; tp->have_pos |= 1; } else if (code == ABS_Y_) { tp->y = value; tp->dirty = 1; tp->have_pos |= 2; } return; }
	if (type == WSI_EV_KEY) {
		if (code == BTN_TOUCH_) {
			if (value) momentum_end(tp, srv);			/* a touch stops the momentum */
			if (value && !tp->touching) { tp->touching = 1; tp->t_down = now_ms; tp->total = 0; tp->maxf = tp->fingers; tp->have_last = 0; tp->rx = tp->ry = tp->sx = tp->sy = 0; }
			else if (!value && tp->touching) {
				two_end(tp, srv, now_ms);
				tp->touching = 0; tp->have_last = 0; tp->g_ref = tp->g_done = 0; for (int i = 0; i < 5; i++) tp->mt[i].active = 0;
				double rx = (double)(tp->maxx - tp->minx), ry = (double)(tp->maxy - tp->miny);
				if (now_ms - tp->t_down < 220 && tp->total < 0.025 * (rx + ry) / 2) click(in, srv, tp->maxf >= 2 ? BTN_RIGHT_ : BTN_LEFT_);       /* a tap */
				tp->fingers = 0; tp->maxf = 0;
			}
		} else if (code == BTN_TOOL_FINGER_ || code == BTN_TOOL_QUINTTAP_ || (code >= BTN_TOOL_DOUBLETAP_ && code <= BTN_TOOL_QUADTAP_)) count_fingers(tp, code, value);
		else if (code == BTN_LEFT_) {                                                             /* the pad's button */
			if (value) { tp->left_as_right = tp->fingers >= 2; ws_input_feed(in, srv, WSI_EV_KEY, tp->left_as_right ? BTN_RIGHT_ : BTN_LEFT_, 1); }
			else { ws_input_feed(in, srv, WSI_EV_KEY, tp->left_as_right ? BTN_RIGHT_ : BTN_LEFT_, 0); tp->left_as_right = 0; }
		} else ws_input_feed(in, srv, type, code, value);                                         /* the other buttons as they are */
		return;
	}
	if (type != WSI_EV_SYN) return;
	if (tp->dirty && tp->touching && tp->have_pos == 3) {
		if (tp->have_last) {
			double rx = (double)(tp->maxx - tp->minx), ry = (double)(tp->maxy - tp->miny), dx = tp->x - tp->lx, dy = tp->y - tp->ly;
			if (fabs(dx) < 0.3 * rx && fabs(dy) < 0.3 * ry) {                                 /* a jump (a finger lifted and another put down) is not motion */
				tp->total += (fabs(dx) + fabs(dy)) / 2;
				if (tp->fingers >= 3) gesture(tp, in, srv);
				else if (tp->fingers == 2) {
					two_fingers(tp, srv, dx, dy, now_ms);
				} else if (tp->fingers == 1) {                                                  /* pointer: the pad's width is `speed` screen widths */
					double kx = tp->speed * in->sw / rx;
					tp->rx += dx * kx; tp->ry += dy * kx; int mx = (int)tp->rx, my = (int)tp->ry; tp->rx -= mx; tp->ry -= my;
					if (mx) ws_input_feed(in, srv, WSI_EV_REL, 0, mx); if (my) ws_input_feed(in, srv, WSI_EV_REL, 1, my);
				}
			}
		}
		tp->lx = tp->x; tp->ly = tp->y; tp->have_last = 1; tp->dirty = 0;
	}
	if (tp->two_ref && tp->fingers != 2) two_end(tp, srv, now_ms);
	ws_input_feed(in, srv, WSI_EV_SYN, 0, 0);
}
