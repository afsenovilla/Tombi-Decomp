// VERSION SLPS_01144 slps01144 8005B930 16
#if defined(VERSION_SLPS_01144)
extern unsigned char D_80096880;

/* Psy-Q libgpu: returns the type of graphics chip. */
unsigned char GetGraphType_slps01144(void)
{
    return D_80096880;
}
#endif
