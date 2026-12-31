// VERSION SLPS_01144 slps01144 800652FC 16
#if defined(VERSION_SLPS_01144)
extern unsigned short D_8009C00A;

/* Psy-Q libetc: tells whether the program is inside an interrupt callback. */
unsigned short CheckCallback_slps01144(void)
{
    return D_8009C00A;
}
#endif
