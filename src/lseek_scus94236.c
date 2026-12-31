// VERSION SCUS_94236 scus94236 8005B44C 16
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: moves the position in an open file. */
__asm__(".set noreorder\n.set noat\n"
".globl lseek\n.type lseek,@function\nlseek:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,51\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
