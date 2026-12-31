// FUNC 8005d20c 12 MAIN0
// MATCHING 8005d20c 12
// FLAGS -O2 -G0
// AS gnu
/* BIOS call: loads a memory card's directory. */
__asm__(".set noreorder\n.set noat\n"
".globl _card_load\n.type _card_load,@function\n_card_load:\n"
"	addiu	$10,$0,160\n"
"	jr	$10\n"
"	addiu	$9,$0,172\n"
".set at\n.set reorder\n");
