// VERSION SLPS_01144 slps01144 80070B90 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: blocks until an event happens. */
__asm__(".set noreorder\n.set noat\n"
".globl WaitEvent\n.type WaitEvent,@function\nWaitEvent:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,10\n"
".set at\n.set reorder\n");
#endif
