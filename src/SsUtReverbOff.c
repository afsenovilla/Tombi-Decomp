// FUNC 8007131c 32 MAIN0
// MATCHING 8007131c 32
extern void SpuSetReverb(int);

/* Psy-Q libsnd: turns reverb off. */
void SsUtReverbOff(void)
{
    SpuSetReverb(0);
}
