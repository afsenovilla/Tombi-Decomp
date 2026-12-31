// VERSION SLPS_01144 slps01144 8005849C 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: creates a thread. */
__asm__(".set noreorder\n.set noat\n"
".globl OpenTh\n.type OpenTh,@function\nOpenTh:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,14\n"
".set at\n.set reorder\n");
#endif
