// VERSION SLPS_01144 slps01144 8006B274 16
#if defined(VERSION_SLPS_01144)
extern unsigned short D_8009F13C;

/* Psy-Q libsnd voice manager: turns the damper pedal off. */
void _SsVmDamperOff_slps01144(void)
{
    D_8009F13C = 0;
}
#endif
