// VERSION SLPS_01144 slps01144 80061670 16
#if defined(VERSION_SLPS_01144)
extern unsigned char D_8009BBE0;

/* Psy-Q libcd: returns the status of the CD-ROM. */
unsigned char CdStatus_slps01144(void)
{
    return D_8009BBE0;
}
#endif
