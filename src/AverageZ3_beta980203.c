// VERSION BETA_980203 beta980203 800622B8 32
// AS.BETA_980203 gnu
#if defined(VERSION_BETA_980203)
// Beta version: JP C of src/AverageZ3_slps01144.c (AverageZ3) [-O2 -G0] (tools/demo_sweep.py)
/* Psy-Q libgte: average depth of 3 projected points, as an ordering table index. */
__asm__(".set noreorder\n.set noat\n"
".globl AverageZ3\n.type AverageZ3,@function\nAverageZ3:\n"
"	mtc2	$4,$17\n"
"	mtc2	$5,$18\n"
"	mtc2	$6,$19\n"
"	sll	$0,$0,0x0\n"
"	c2	0x158002d\n"
"	mfc2	$2,$7\n"
"	jr	$31\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
