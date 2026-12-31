// VERSION SCUS_94236 scus94236 80068554 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: returns from an interrupt handler. */
__asm__(".set noreorder\n.set noat\n"
".globl ReturnFromException\n.type ReturnFromException,@function\nReturnFromException:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,23\n"
".set at\n.set reorder\n");
#endif
