// VERSION SCUS_94236 scus94236 80068564 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: restores the kernel's default interrupt exit handler. */
__asm__(".set noreorder\n.set noat\n"
".globl ResetEntryInt\n.type ResetEntryInt,@function\nResetEntryInt:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,24\n"
".set at\n.set reorder\n");
#endif
