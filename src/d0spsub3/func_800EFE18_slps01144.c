// VERSION SLPS_01144 dspsub3 800EFE18 16
#if defined(VERSION_SLPS_01144)
// JP copy of PAL d0spsub 800f18d0 (subScreenCondVar6102Set.c) with the retail variable name
extern unsigned char D_800A7C42;

/* Item condition: a variable of the player is not 0. Its meaning is not certain. */
int func_800EFE18(void)
{
    return D_800A7C42 != 0;
}
#endif
