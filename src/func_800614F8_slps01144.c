// VERSION SLPS_01144 slps01144 800614F8 48
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* Psy-Q libcard: patch of the BIOS exception handler, which saves the registers. */
__asm__(".set noreorder\n.set noat\n"
".globl func_800614F8\n.type func_800614F8,@function\nfunc_800614F8:\n"
"	addiu	$26,$0,256\n"
"	lw	$26,8($26)\n"
"	sll	$0,$0,0x0\n"
"	lw	$26,0($26)\n"
"	sll	$0,$0,0x0\n"
"	addi	$26,$26,8\n"
"	sw	$1,4($26)\n"
"	sw	$2,8($26)\n"
"	sw	$3,12($26)\n"
"	sw	$31,124($26)\n"
"	mfc0	$2,$13\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
