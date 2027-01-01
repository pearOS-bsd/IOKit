#ifndef WS_TOUCHPAD_H
#define WS_TOUCHPAD_H
/* A touchpad (an evdev device with absolute axes AND BTN_TOOL_FINGER) is a pointing device, not a tablet: the finger moves the pointer relatively (the position the pad reports is only used as the distance moved), a short touch is a click (a tap), a tap with two fingers
 * a right click, two fingers moving scroll (natural direction, as the Mac's default; with the phases and the momentum of a Mac trackpad), pinching or turning them magnifies or rotates, the pad's own button (clickpad) is the left button (the right one with two fingers on the pad). A tablet or a touch screen (no BTN_TOOL_FINGER) keeps its absolute behaviour. */
#include "ws_input.h"

typedef struct {
	int minx, maxx, miny, maxy;            /* the ranges of ABS_X / ABS_Y */
	int touching, fingers, maxf;           /* BTN_TOUCH, the number of fingers (BTN_TOOL_FINGER..QUINTTAP), the most in this touch */
	int x, y, have_pos, lx, ly, have_last; /* the position, the position of the previous report */
	int dirty;                             /* a position arrived since the last SYN */
	double t_down; double total;           /* when the touch began (ms), the distance moved in it (in units of the range) */
	double rx, ry, sx, sy;                 /* sub-pixel remainders of the motion and of the scroll */
	int natural;                           /* scroll direction: 1 natural (default), 0 the wheel's */
	double speed;                          /* the pointer moves this many screen widths for the pad's full width (default .5) */
	int left_as_right;                     /* BTN_LEFT pressed with two fingers on the pad: reported as the right button until it is released */
	/* multi-touch (slots) and the Mac's multi-finger gestures: three fingers swipe = Ctrl+arrows (Spaces, Mission Control, App Expose), four fingers pinch = F4 (Launchpad) / spread = F11 (Show Desktop) */
	int mt_slot; struct { int x, y, active; } mt[5];
	int g_ref, g_done; double g_cx, g_cy, g_spread;
	/* two fingers: what they are doing (TP_NONE until it shows), the distance and angle between them, the scroll's speed and the momentum after it */
	int two, two_ref, began; double d0, a0, pd, pa, pcx, pcy, cx0, cy0;
	double vx, vy, t_scroll;		/* lines a millisecond */
	int momentum; double t_mom;
} ws_tp;
enum { TP_NONE, TP_SCROLL, TP_ZOOM, TP_ROTATE };
/* IOHIDEvent phases, momentum and types */
enum { TP_BEGAN = 1, TP_CHANGED = 2, TP_ENDED = 4, TP_CANCELLED = 8, TP_MAYBEGIN = 128 };
enum { TP_MOM_CONTINUE = 1, TP_MOM_START = 2, TP_MOM_END = 4 };
enum { TP_ROTATION = 5, TP_SCALE = 7 };

void ws_tp_init(ws_tp *tp, int minx, int maxx, int miny, int maxy);
void ws_tp_event(ws_tp *tp, ws_input *in, ws_server *srv, int type, int code, int value, double now_ms);
/* momentum: call every 16 ms while it returns 1 */
int ws_tp_tick(ws_tp *tp, ws_server *srv, double now_ms);
/* what the touchpad makes besides evdev triplets (translate.c): a scroll in lines (ten points), a magnification or a rotation in radians */
void ws_tp_scroll(ws_server *srv, double dx, double dy, int phase, int momentum);
void ws_tp_gesture(ws_server *srv, int type, double value, int phase);
#endif
