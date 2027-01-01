// SPDX-License-Identifier: BSD-2-Clause
// iokit_user_client_trap: mach trap 100, eight arguments (what upstream/IOKitUser/IOTrap.s expands to on x86_64: class MACH in the number,
// the fourth argument in %r10, the seventh and eighth on the stack, where the caller left them)
	.text
	.globl	_iokit_user_client_trap
	.p2align 4
_iokit_user_client_trap:
	movl	$0x1000064, %eax
	movq	%rcx, %r10
	syscall
	retq
	.subsections_via_symbols
