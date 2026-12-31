// VERSION BETA_980203 beta980203 80062290 40
// AS.BETA_980203 gnu
#if defined(VERSION_BETA_980203)
// Beta version: JP C of src/Square0_slps01144.c (Square0) [-O2 -G0] (tools/demo_sweep.py)
/* Psy-Q libgte: squares the three components of a vector. */
__asm__(".set noreorder\n.set noat\n"
".globl Square0\n.type Square0,@function\nSquare0:\n"
"	lwc2	$9,0($4)\n"
"	lwc2	$10,4($4)\n"
"	lwc2	$11,8($4)\n"
"	sll	$0,$0,0x0\n"
"	c2	0xa00428\n"
"	swc2	$25,0($5)\n"
"	swc2	$26,4($5)\n"
"	swc2	$27,8($5)\n"
"	jr	$31\n"
"	addu	$2,$5,$0\n"
".set at\n.set reorder\n");
#endif
