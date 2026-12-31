// FUNC 8001e5f4 148 MAIN0
// MATCHING 8001e5f4 148
extern int SoundFindFreeVoice(int);
extern int queueSoundCommand(int, int);
extern unsigned short VOICE_SFX_ID[];

/* Like SfxPlay2, with the commands 0x8100 and 0x800. Returns the voice, or -1. */
int SfxPlay3(int a, int b)
{
    int v;
    v = SoundFindFreeVoice(a);
    if (v == -1) return -1;
    if (queueSoundCommand((b & 0xff) | 0x8100, v) == -1) return -1;
    if (queueSoundCommand((a & 0x3ff) | 0x800, v) != -1)
        VOICE_SFX_ID[v] = a;
    return v;
}
