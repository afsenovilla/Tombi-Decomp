// VERSION SLPS_01144 slps01144 800658F8 12
// FLAGS -O2 -G0
// AS gnu
#if defined(VERSION_SLPS_01144)
/* BIOS call: installs the handler the kernel jumps to on an unhandled interrupt. */
__asm__(".set noreorder\n.set noat\n"
".globl HookEntryInt\n.type HookEntryInt,@function\nHookEntryInt:\n"
"	addiu	$10,$0,176\n"
"	jr	$10\n"
"	addiu	$9,$0,25\n"
".set at\n.set reorder\n");
#endif
