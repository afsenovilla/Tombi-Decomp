// FUNC 8001f690 36 MAIN0
// MATCHING 8001f690 36
extern void FUN_80077064(int, int); /* SpuSetKey */

/* Silences the sound effect voices (16 to 23). */
void SfxStopAll(void)
{
    FUN_80077064(0, 0xff0000);
}
