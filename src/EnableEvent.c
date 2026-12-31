// FUNC 8005b984 12 MAIN0
// MATCHING 8005b984 12
// FLAGS -O2 -G0
// AS gnu
/* BIOS call: lets an event be raised. */
__asm__(".set noreorder\n.set noat\n"
".globl EnableEvent\n.type EnableEvent,@function\nEnableEvent:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,12\n"
".set at\n.set reorder\n");
