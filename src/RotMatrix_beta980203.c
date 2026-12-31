// VERSION BETA_980203 beta980203 800623F8 100
// AS.BETA_980203 gnu
#if defined(VERSION_BETA_980203)
// Beta version: JP C of src/RotMatrix_slps01144.c (RotMatrix) [-O2 -G0] (tools/demo_sweep.py)
/* Psy-Q libgte: builds a rotation matrix from three angles. */
__asm__(".set noreorder\n.set noat\n"
".globl RotMatrix\n.type RotMatrix,@function\nRotMatrix:\n"
"	lh	$15,0($4)\n"
"	addu	$2,$5,$0\n"
"	bgez	$15,LRotMatrix_44\n"
"	andi	$25,$15,0xfff\n"
"	negu	$15,$15\n"
"	bgez	$15,LRotMatrix_1c\n"
"	andi	$15,$15,0xfff\n"
"LRotMatrix_1c:\n"
"	sll	$24,$15,0x2\n"
"	lui	$25,%hi(D_80097334_beta980203)\n"
"	addu	$25,$25,$24\n"
"	lw	$25,%lo(D_80097334_beta980203)($25)\n"
"	sll	$0,$0,0x0\n"
"	sll	$24,$25,0x10\n"
"	sra	$24,$24,0x10\n"
"	negu	$11,$24\n"
"	j	FGO_01_OBJ_64\n"
"	sra	$8,$25,0x10\n"
"LRotMatrix_44:\n"
"	sll	$24,$25,0x2\n"
"	lui	$25,%hi(D_80097334_beta980203)\n"
"	addu	$25,$25,$24\n"
"	lw	$25,%lo(D_80097334_beta980203)($25)\n"
"	sll	$0,$0,0x0\n"
"	sll	$24,$25,0x10\n"
"	sra	$11,$24,0x10\n"
"	sra	$8,$25,0x10\n"
".set at\n.set reorder\n");
#endif
