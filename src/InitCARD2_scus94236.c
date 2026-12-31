// VERSION SCUS_94236 scus94236 8005CD98 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: initialises the memory card driver (called by InitCARD). */
__asm__(".set noreorder\n.set noat\n"
".globl InitCARD2\n.type InitCARD2,@function\nInitCARD2:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,74\n"
".set at\n.set reorder\n");
#endif
