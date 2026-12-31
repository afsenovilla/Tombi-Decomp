// VERSION SLPS_01144 slps01144 80020E00 12
#if defined(VERSION_SLPS_01144)
/* Puts the object's current timer at its start value. */
void func_80020E00_slps01144(unsigned short *p)
{
    p[22] = p[16];
}
#endif
