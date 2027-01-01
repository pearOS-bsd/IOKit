/* SPDX-License-Identifier: BSD-2-Clause
 * What touchpad.c needs of WindowServer's ws_input: one report goes on as evdev triplets, here into the translator (translate.c). */
#ifndef PEAR_HID_WS_INPUT_H
#define PEAR_HID_WS_INPUT_H
enum { WSI_EV_SYN = 0, WSI_EV_KEY = 1, WSI_EV_REL = 2, WSI_EV_ABS = 3 };
typedef struct { int sw, sh; } ws_input;			/* the nominal screen the pointer speed of the pad is reckoned against */
typedef struct pear_dev ws_server;
void ws_input_feed(ws_input *in, ws_server *dev, int type, int code, int value);
#endif
