// VERSION SLPS_01144 slps01144 800584BC 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: switches execution to another thread. */
__asm__(".set noreorder\n.set noat\n"
".globl ChangeTh\n.type ChangeTh,@function\nChangeTh:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,16\n"
".set at\n.set reorder\n");
#endif
