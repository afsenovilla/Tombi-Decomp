// VERSION SCUS_94236 scus94236 8006853C 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* Psy-Q libapi: BIOS call that removes the BIOS CD-ROM driver. */
__asm__(".set noreorder\n.set noat\n"
".globl _96_remove\n.type _96_remove,@function\n_96_remove:\n"
"	addiu	$10,$0,160\n"
"	jr	$10\n"
"	addiu	$9,$0,114\n"
".set at\n.set reorder\n");
#endif
