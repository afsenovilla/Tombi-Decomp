// VERSION SCUS_94236 scus94236 8005CC64 16
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: loads a memory card's directory. */
__asm__(".set noreorder\n.set noat\n"
".globl _card_load\n.type _card_load,@function\n_card_load:\n"
"	addiu	$10,$0,160\n"
"	jr	$10\n"
"	addiu	$9,$0,172\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
