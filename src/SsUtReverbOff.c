// FUNC 8007131c 32 MAIN0
// MATCHING 8007131c 32
extern void FUN_80076228(int); /* SpuSetReverb */

/* Psy-Q libsnd: turns reverb off. */
void SsUtReverbOff(void)
{
    FUN_80076228(0);
}
