// VERSION SLPS_01144 x04 8012C74C 16
#if defined(VERSION_SLPS_01144)
extern unsigned char D_8009EAD1;

/* Clears a flag of the game state. */
void func_8012C74C_slps01144(void)
{
    D_8009EAD1 = 0;
}
#endif
