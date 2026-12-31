// VERSION SLPS_01144 slps01144 800633D0 16
#if defined(VERSION_SLPS_01144)
extern int D_8009BE78;

/* Psy-Q libcd: sets the number of parameters of the CD-ROM test command. */
void CD_set_test_parmnum_slps01144(int a)
{
    D_8009BE78 = a;
}
#endif
