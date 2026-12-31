// VERSION SLPS_01144 slps01144 80061488 104
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* Psy-Q libcard: replaces a part of the BIOS exception handler. */
__asm__(".set noreorder\n.set noat\n"
".globl func_80061488\n.type func_80061488,@function\nfunc_80061488:\n"
"	lui	$1,%hi(D_8009DAE8)\n"
"	sw	$31,%lo(D_8009DAE8)($1)\n"
"	jal	EnterCriticalSection\n"
"	sll	$0,$0,0x0\n"
"	addiu	$10,$0,176\n"
"	jalr	$10\n"
"	addiu	$9,$0,86\n"
"	lui	$10,%hi(D_800614F0)\n"
"	lui	$9,%hi(StSetRing)\n"
"	lw	$2,24($2)\n"
"	addiu	$10,$10,%lo(D_800614F0)\n"
"	addiu	$9,$9,%lo(StSetRing)\n"
"Lfunc_80061488_30:\n"
"	lw	$3,0($10)\n"
"	addiu	$10,$10,4\n"
"	addiu	$2,$2,4\n"
"	bne	$10,$9,Lfunc_80061488_30\n"
"	sw	$3,-4($2)\n"
"	jal	FlushCache\n"
"	sll	$0,$0,0x0\n"
"	jal	ExitCriticalSection\n"
"	sll	$0,$0,0x0\n"
"	lui	$31,%hi(D_8009DAE8)\n"
"	lw	$31,%lo(D_8009DAE8)($31)\n"
"	sll	$0,$0,0x0\n"
"	jr	$31\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
