/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026 Alexandru Balan
 *
 * hidtest: a client of com.apple.iohideventsystem written against the Mach calls of libSystem only.  It sends what IOKit's io_hideventsystem_open sends
 * (id 70000, with a reply port) and one more routine (id 70001), and checks the shape of the answers:
 *   open  -> a complex reply, id 70100, one port descriptor (a send right)
 *   other -> a plain reply, id 70101, size 36, return code 0
 *   hidtest [service]   exit 0 = both answers have that shape
 */
typedef unsigned int u32;
extern u32 bootstrap_port, mach_task_self_;
extern int bootstrap_look_up(u32 bp, const char *name, u32 *port);
extern int mach_msg(void *msg, int opt, u32 ssz, u32 rsz, u32 rname, u32 to, u32 notify);
extern int mach_port_allocate(u32 task, u32 right, u32 *name);
extern long write(int fd, const void *buf, unsigned long n);

static void out(const char *s) { unsigned long n = 0; while (s[n]) n++; write(1, s, n); }
static void num(unsigned long v) { char b[24]; int i = 23; b[i] = 0; do { b[--i] = '0' + v % 10; v /= 10; } while (v); out(b + i); }

/* one request with a reply port, the answer in the same buffer (send and receive in one call) */
static int ask(u32 svc, u32 rport, u32 id, u32 *m)
{
	int i;

	for (i = 0; i < 64; i++) m[i] = 0;
	m[0] = 0x1513; m[1] = 32; m[2] = svc; m[3] = rport; m[5] = id;		/* remote COPY_SEND, local MAKE_SEND_ONCE; NDR record (0, 1) after the header */
	m[7] = 1;
	return mach_msg(m, 1 | 2 | 0x100, 32, 256, rport, 5000, 0);
}

int main(int argc, char **argv)
{
	static u32 m[64];
	u32 svc = 0, rport = 0;
	int kr, bad = 0;

	if ((kr = bootstrap_look_up(bootstrap_port, argc > 1 ? argv[1] : "com.apple.iohideventsystem", &svc)) != 0) { out("look-up failed "); num((unsigned)kr); out("\n"); return 1; }
	mach_port_allocate(mach_task_self_, 1, &rport);
	kr = ask(svc, rport, 70000, m);
	out("open (70000): kr "); num((unsigned)kr); out(" id "); num(m[5]); out(" size "); num(m[1]); out(" complex "); num(m[0] >> 31);
	out(" descriptors "); num(m[6]); out(" disposition "); num((m[9] >> 16) & 255); out("\n");
	if (kr != 0 || m[5] != 70100 || !(m[0] >> 31) || m[6] != 1 || m[7] == 0) bad = 1;
	kr = ask(svc, rport, 70001, m);
	out("other (70001): kr "); num((unsigned)kr); out(" id "); num(m[5]); out(" size "); num(m[1]); out(" complex "); num(m[0] >> 31); out(" retcode "); num(m[8]); out("\n");
	if (kr != 0 || m[5] != 70101 || m[1] != 36 || (m[0] >> 31) || m[8] != 0) bad = 1;
	out(bad ? "FAILED\n" : "ALL PASSED\n");
	return bad;
}
