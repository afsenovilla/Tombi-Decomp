// VERSION SLPS_01144 slps01144 8006B284 20
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 800745B8 (SsSetMono.c): 1 -> 2.
extern short D_8009D5FC;

/* Psy-Q libsnd voice manager: turns the damper pedal on. */
void SsSetMono(void)
{
    D_8009D5FC = 2;
}
#endif
