// FUNC 8007133c 32 MAIN0
// MATCHING 8007133c 32
extern void SpuSetReverb(int);

/* Psy-Q libsnd: turns reverb on. */
void SsUtReverbOn(void)
{
    SpuSetReverb(1);
}
