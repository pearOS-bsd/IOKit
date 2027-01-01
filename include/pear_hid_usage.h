/* SPDX-License-Identifier: BSD-2-Clause
 * evdev key codes (FreeBSD dev/evdev/input-event-codes.h) and the HID usages (HID Usage Tables: page 7 keyboard, page 0x0C consumer) of the same keys.  Used both ways: by the
 * driver of the evdev devices (hid-evdev, evdev to HID) and by WindowServer (HID to the Mac's virtual key codes, through the evdev code). */
#ifndef PEAR_HID_USAGE_H
#define PEAR_HID_USAGE_H
#include <stdint.h>

struct pear_hid_usage { uint16_t evdev, page, usage; };

static const struct pear_hid_usage pear_hid_usages[] = {
	/* letters */
	{30,7,0x04},{48,7,0x05},{46,7,0x06},{32,7,0x07},{18,7,0x08},{33,7,0x09},{34,7,0x0a},{35,7,0x0b},{23,7,0x0c},{36,7,0x0d},{37,7,0x0e},{38,7,0x0f},{50,7,0x10},
	{49,7,0x11},{24,7,0x12},{25,7,0x13},{16,7,0x14},{19,7,0x15},{31,7,0x16},{20,7,0x17},{22,7,0x18},{47,7,0x19},{17,7,0x1a},{45,7,0x1b},{21,7,0x1c},{44,7,0x1d},
	/* 1..0, return, escape, delete, tab, space, punctuation, caps lock */
	{2,7,0x1e},{3,7,0x1f},{4,7,0x20},{5,7,0x21},{6,7,0x22},{7,7,0x23},{8,7,0x24},{9,7,0x25},{10,7,0x26},{11,7,0x27},{28,7,0x28},{1,7,0x29},{14,7,0x2a},{15,7,0x2b},{57,7,0x2c},
	{12,7,0x2d},{13,7,0x2e},{26,7,0x2f},{27,7,0x30},{43,7,0x31},{39,7,0x33},{40,7,0x34},{41,7,0x35},{51,7,0x36},{52,7,0x37},{53,7,0x38},{58,7,0x39},
	/* F1..F12, print screen, scroll lock, pause, insert, home, page up, forward delete, end, page down, arrows */
	{59,7,0x3a},{60,7,0x3b},{61,7,0x3c},{62,7,0x3d},{63,7,0x3e},{64,7,0x3f},{65,7,0x40},{66,7,0x41},{67,7,0x42},{68,7,0x43},{87,7,0x44},{88,7,0x45},
	{99,7,0x46},{70,7,0x47},{119,7,0x48},{110,7,0x49},{102,7,0x4a},{104,7,0x4b},{111,7,0x4c},{107,7,0x4d},{109,7,0x4e},{106,7,0x4f},{105,7,0x50},{108,7,0x51},{103,7,0x52},
	/* keypad, the ISO key, menu */
	{69,7,0x53},{98,7,0x54},{55,7,0x55},{74,7,0x56},{78,7,0x57},{96,7,0x58},{79,7,0x59},{80,7,0x5a},{81,7,0x5b},{75,7,0x5c},{76,7,0x5d},{77,7,0x5e},{71,7,0x5f},{72,7,0x60},
	{73,7,0x61},{82,7,0x62},{83,7,0x63},{86,7,0x64},{127,7,0x65},{117,7,0x67},
	/* modifiers */
	{29,7,0xe0},{42,7,0xe1},{56,7,0xe2},{125,7,0xe3},{97,7,0xe4},{54,7,0xe5},{100,7,0xe6},{126,7,0xe7},
	/* consumer: mute, volume, play, next, previous, brightness */
	{113,0x0c,0xe2},{115,0x0c,0xe9},{114,0x0c,0xea},{164,0x0c,0xcd},{163,0x0c,0xb5},{165,0x0c,0xb6},{225,0x0c,0x6f},{224,0x0c,0x70},
};
#define PEAR_HID_NUSAGES (sizeof pear_hid_usages / sizeof pear_hid_usages[0])

static inline const struct pear_hid_usage *pear_hid_from_evdev(int code)
{
	for (unsigned i = 0; i < PEAR_HID_NUSAGES; i++) if (pear_hid_usages[i].evdev == code) return &pear_hid_usages[i];
	return 0;
}
/* the evdev code of a usage, -1 when there is none */
static inline int pear_hid_to_evdev(int page, int usage)
{
	for (unsigned i = 0; i < PEAR_HID_NUSAGES; i++) if (pear_hid_usages[i].page == page && pear_hid_usages[i].usage == usage) return pear_hid_usages[i].evdev;
	return -1;
}
#endif
