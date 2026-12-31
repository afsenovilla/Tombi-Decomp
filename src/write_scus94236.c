// VERSION SCUS_94236 scus94236 8005B46C 16
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: writes to an open file. */
__asm__(".set noreorder\n.set noat\n"
".globl write\n.type write,@function\nwrite:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,53\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
