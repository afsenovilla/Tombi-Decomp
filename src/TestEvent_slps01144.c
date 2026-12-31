// VERSION SLPS_01144 slps01144 8005847C 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: tells whether an event has happened, and clears it. */
__asm__(".set noreorder\n.set noat\n"
".globl TestEvent\n.type TestEvent,@function\nTestEvent:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,11\n"
".set at\n.set reorder\n");
#endif
