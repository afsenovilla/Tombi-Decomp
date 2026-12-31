// VERSION SLPS_01144 slps01144 80065D70 16
#if defined(VERSION_SLPS_01144)
extern int D_8009D0F4;

/* Returns the video mode stored by SetVideoMode (NTSC or PAL). */
int GetVideoMode_slps01144(void)
{
    return D_8009D0F4;
}
#endif
