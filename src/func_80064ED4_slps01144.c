// VERSION SLPS_01144 slps01144 80064ED4 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: StartPAD, starts to read the controllers. */
__asm__(".set noreorder\n.set noat\n"
".globl func_80064ED4\n.type func_80064ED4,@function\nfunc_80064ED4:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,19\n"
".set at\n.set reorder\n");
#endif
