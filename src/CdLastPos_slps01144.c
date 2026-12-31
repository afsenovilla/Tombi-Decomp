// VERSION SLPS_01144 slps01144 800616A0 16
#if defined(VERSION_SLPS_01144)
extern char D_8009BBEC;

/* Psy-Q libcd: returns the last position sought on the disc. */
char *CdLastPos_slps01144(void)
{
    return &D_8009BBEC;
}
#endif
