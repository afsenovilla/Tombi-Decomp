// VERSION SLPS_01144 slps01144 8005E62C 16
#if defined(VERSION_SLPS_01144)
extern int D_8009DD60;

/* Psy-Q libgpu: opens a TIM picture for ReadTIM. */
int OpenTIM_slps01144(int a)
{
    D_8009DD60 = a;
    return 0;
}
#endif
