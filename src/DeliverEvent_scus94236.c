// VERSION SCUS_94236 scus94236 8006476C 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SCUS_94236)
/* BIOS call: signals an event. */
__asm__(".set noreorder\n.set noat\n"
".globl DeliverEvent\n.type DeliverEvent,@function\nDeliverEvent:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,7\n"
".set at\n.set reorder\n");
#endif
