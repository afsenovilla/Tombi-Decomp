// VERSION SLPS_01144 slps01144 8005851C 96
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: writes to an open file. */
__asm__(".set noreorder\n.set noat\n"
".globl write\n.type write,@function\nwrite:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,53\n"
"	sll	$0,$0,0x0\n"
".globl close\n.type close,@function\nclose:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,54\n"
"	sll	$0,$0,0x0\n"
".globl format\n.type format,@function\nformat:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,65\n"
"	sll	$0,$0,0x0\n"
".globl firstfile\n.type firstfile,@function\nfirstfile:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,66\n"
"	sll	$0,$0,0x0\n"
".globl nextfile\n.type nextfile,@function\nnextfile:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,67\n"
"	sll	$0,$0,0x0\n"
".globl erase\n.type erase,@function\nerase:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,69\n"
"	sll	$0,$0,0x0\n"
".set at\n.set reorder\n");
#endif
