// VERSION SLPS_01144 slps01144 8001FE14 24
#if defined(VERSION_SLPS_01144)
extern int D_1F8002A0, CD_QUEUE_HEAD;

/* Clears the CD queue. */
int func_8001FE14_slps01144(void)
{
    D_1F8002A0 = 0;
    CD_QUEUE_HEAD = 0;
    return 0;
}
#endif
