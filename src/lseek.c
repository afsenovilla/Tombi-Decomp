// FUNC 8005b9f4 12 MAIN0
// MATCHING 8005b9f4 12
// FLAGS -O2 -G0
// AS gnu
/* BIOS call: moves the position in an open file. */
__asm__(".set noreorder\n.set noat\n"
".globl lseek\n.type lseek,@function\nlseek:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,51\n"
".set at\n.set reorder\n");
