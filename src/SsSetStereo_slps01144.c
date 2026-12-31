// VERSION SLPS_01144 slps01144 8006E108 16
#if defined(VERSION_SLPS_01144)
extern unsigned short D_8009F1A4;

/* Psy-Q libsnd: selects stereo output. */
void SsSetStereo_slps01144(void)
{
    D_8009F1A4 = 0;
}
#endif
