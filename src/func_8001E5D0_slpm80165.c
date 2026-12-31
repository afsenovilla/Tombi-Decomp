// VERSION SLPM_80165 slpm80165 8001E5D0 232
// FLAGS -O2 -G0 -fno-strength-reduce
#if defined(VERSION_SLPM_80165)
// Demo version of playSFXWithNoteAndVolume (src/func_8001E528_slps01144.c): all 24 voices are searched, the sound id is
// written when a free voice is found, and the commands are queued even when none is free (voice -1).
extern unsigned char VOICE_KEY_STATUS[];
extern short VOICE_SFX_ID[];
extern int queueSoundCommand(int, int);

/* Plays a sound effect with a given note and volume. Returns the voice, or -1. */
int func_8001E5D0(unsigned a, unsigned b, unsigned d)
{
    int i = 0x17;
    int m = -1;
    int v;
    short *p = &VOICE_SFX_ID[0x17];
    do {
        if (!VOICE_KEY_STATUS[i] && *p == m) {
            *p = a;
            v = i;
            goto found;
        }
        i--;
        p--;
    } while (i >= 0);
    v = -1;
found:
    if (queueSoundCommand((b & 0xff) | 0x8000, v) == -1) return -1;
    if (queueSoundCommand((d & 0xff) | 0x8100, v) == -1) return -1;
    queueSoundCommand((a & 0x3ff) | 0xc00, v);
    return v;
}
#endif
