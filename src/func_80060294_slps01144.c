// VERSION SLPS_01144 slps01144 80060294 8
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* Returns 0. */
__asm__(".set noreorder\n.set noat\n"
".globl func_80060294\n.type func_80060294,@function\nfunc_80060294:\n"
"	jr	$31\n"
"	addiu	$2,$0,0\n"
".set at\n.set reorder\n");
#endif
