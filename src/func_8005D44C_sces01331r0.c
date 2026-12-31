// VERSION SCES_01331_R0 sces01331r0 8005D44C 48
// AS.SCES_01331_R0 gnu
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/func_8005CEA8_scus94236.c (func_8005CEA8_scus94236, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
/* Psy-Q libpad: waits a short time, running from uncached memory. */
__asm__(".set noreorder\n.set noat\n"
".globl func_8005CEA8_scus94236\n.type func_8005CEA8_scus94236,@function\nfunc_8005CEA8_scus94236:\n"
"	lui	$8,%hi(func_8005CEA8_scus94236)\n"
"	addiu	$8,$8,%lo(func_8005CEA8_scus94236)\n"
"	jalr	$8\n"
"	sll	$0,$0,0x0\n"
"	sll	$0,$0,0x0\n"
"	sll	$0,$0,0x0\n"
"	addiu	$8,$0,200\n"
"Lfunc_8005CEA8_1c:\n"
"	addiu	$8,$8,-1\n"
"	bne	$8,$0,Lfunc_8005CEA8_1c\n"
"	sll	$0,$0,0x0\n"
"	jr	$31\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
