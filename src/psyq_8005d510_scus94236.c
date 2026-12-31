// VERSION SCUS_94236 scus94236 8005CF68 104
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* Library function without a known name, called by StopCARD to restore the patched kernel state. */
__asm__(".set noreorder\n.set noat\n"
".globl psyq_8005d510\n.type psyq_8005d510,@function\npsyq_8005d510:\n"
"	lui	$1,%hi(D_8009AFC0)\n"
"	sw	$31,%lo(D_8009AFC0)($1)\n"
"	jal	EnterCriticalSection\n"
"	sll	$0,$0,0x0\n"
"	addiu	$10,$0,176\n"
"	jalr	$10\n"
"	addiu	$9,$0,86\n"
"	lui	$10,%hi(D_8005CFD0)\n"
"	lui	$9,%hi(D_8005CFDC)\n"
"	lw	$2,24($2)\n"
"	addiu	$10,$10,%lo(D_8005CFD0)\n"
"	addiu	$9,$9,%lo(D_8005CFDC)\n"
"Lpsyq_8005d510_30:\n"
"	lw	$3,0($10)\n"
"	addiu	$10,$10,4\n"
"	addiu	$2,$2,4\n"
"	bne	$10,$9,Lpsyq_8005d510_30\n"
"	sw	$3,108($2)\n"
"	jal	FlushCache\n"
"	sll	$0,$0,0x0\n"
"	jal	ExitCriticalSection\n"
"	sll	$0,$0,0x0\n"
"	lui	$31,%hi(D_8009AFC0)\n"
"	lw	$31,%lo(D_8009AFC0)($31)\n"
"	sll	$0,$0,0x0\n"
"	jr	$31\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
