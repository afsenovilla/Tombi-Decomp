// VERSION SLPS_01144 slps01144 8006E0E4 16
#if defined(VERSION_SLPS_01144)
extern unsigned char D_800A1378;

/* Psy-Q libsnd: chooses whether finished voices are released automatically. */
void SsSetAutoKeyOffMode_slps01144(unsigned char a)
{
    D_800A1378 = a;
}
#endif
