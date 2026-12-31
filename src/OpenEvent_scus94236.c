// VERSION SCUS_94236 scus94236 8005B3AC 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: creates an event descriptor. */
__asm__(".set noreorder\n.set noat\n"
".globl OpenEvent\n.type OpenEvent,@function\nOpenEvent:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,8\n"
".set at\n.set reorder\n");
#endif
