// FUNC 8001f690 36 MAIN0
// MATCHING 8001f690 36
extern void SpuSetKey(int, int);

/* Silences the sound effect voices (16 to 23). */
void SfxStopAll(void)
{
    SpuSetKey(0, 0xff0000);
}
