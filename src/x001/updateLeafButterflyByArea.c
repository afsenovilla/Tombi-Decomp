// FUNC 80114890 64 X001
// MATCHING 80114890 64
// Game has addiu sp first, then lui/lhu; ours schedules lhu before the sp adjust.
extern unsigned int GAME;
extern void fa(void);
extern void fb(void);

/* Runs the handler of the leaf butterfly of the current area. */
void updateLeafButterflyByArea(void)
{
    if ((*(unsigned short *)0x8009c960) == 1) fa();
    else fb();
}
