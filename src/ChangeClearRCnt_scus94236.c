// VERSION SCUS_94236 scus94236 80067E14 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: chooses whether the kernel acknowledges a root counter's interrupt by itself. */
__asm__(".set noreorder\n.set noat\n"
".globl ChangeClearRCnt\n.type ChangeClearRCnt,@function\nChangeClearRCnt:\n"
"	addiu	$10,$0,192\n"
"	jr	$10\n"
"	addiu	$9,$0,10\n"
".set at\n.set reorder\n");
#endif
