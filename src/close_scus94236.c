// VERSION SCUS_94236 scus94236 8005B47C 16
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: closes a file. */
__asm__(".set noreorder\n.set noat\n"
".globl close\n.type close,@function\nclose:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,54\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
