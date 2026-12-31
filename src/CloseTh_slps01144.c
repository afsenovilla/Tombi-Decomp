// VERSION SLPS_01144 slps01144 800584AC 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: releases a thread. */
__asm__(".set noreorder\n.set noat\n"
".globl CloseTh\n.type CloseTh,@function\nCloseTh:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,15\n"
".set at\n.set reorder\n");
#endif
