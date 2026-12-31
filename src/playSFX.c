// FUNC 8001e4f0 112 MAIN0
// MATCHING 8001e4f0 112
// VERSION BETA_980203 beta980203 8001F678 180
// Ported from psx_tomba (sound.c, playSFX); MIT licence of the original project.
// Debt: register asm on id (upstream too). Without it slot (5 refs/10 insns) outranks id (3/11) for s0; tried id as param, copy after the call, separate mask temp, pointer store, return slot, u32 id (all 20).
// FLAGS.BETA_980203 -O2 -G0 -fno-strength-reduce
#if defined(VERSION_BETA_980203)
// Beta version of PAL main0 8001E4F0 (playSFX.c): JP C of src/func_8001E2D4_slps01144.c (playSFX) (1.000 masked) [-O2 -G0 -fno-strength-reduce] (tools/demo_sweep.py)
extern int queueSoundCommand(int, int);
extern unsigned short VOICE_SFX_ID[];
extern unsigned char VOICE_KEY_STATUS[];
extern short D_800A583E[];

/* Looks for a free voice among those of the sound effects. Returns -1 if there is none. */
static inline int findVoice(void)
{
    int i = 0x17;
    int m = -1;
    short *p = D_800A583E;
    do {
        if (!VOICE_KEY_STATUS[i] && *p == m) return i;
        i--;
        p--;
    } while (i >= 0x10);
    return -1;
}

/* Plays a sound effect on a free voice. Returns the voice, or -1. */
int playSFX(unsigned a)
{
    int v = findVoice();
    if (v == -1) return -1;
    {
    unsigned b;
    asm("" : "=r"(b) : "0"(a));
    if (queueSoundCommand(a & 0x3ff, v) != -1) VOICE_SFX_ID[v] = b;
    }
    return v;
}
#else
#define SKIP_ASM
#include "common.h"
#include "game.h"
#define SOUND_QUEUE_SIZE 0x80
#define BGM_VOICE_MASK (SPU_00CH | SPU_01CH | SPU_02CH | SPU_03CH | SPU_04CH | SPU_05CH | SPU_06CH | SPU_07CH | SPU_08CH | SPU_09CH | SPU_10CH | SPU_11CH | SPU_12CH | SPU_13CH | SPU_14CH | SPU_15CH)
#define SFX_VOICE_MASK (SPU_16CH | SPU_17CH | SPU_18CH | SPU_19CH | SPU_20CH | SPU_21CH | SPU_22CH | SPU_23CH)

enum {
    SND_CMD_KEY_ON            = 0x0000,
    SND_CMD_KEY_OFF           = 0x1000,
    SND_CMD_OVERRIDE          = 0x8000,
    SND_CMD_BGM_FADE          = 0x9000,
    SND_CMD_PITCH_SLIDE       = 0xA000,
    SND_CMD_TYPE_MASK         = 0xF000,
    SND_CMD_PARAM_MASK        = 0x0F00,
    SND_CMD_VALUE_MASK        = 0x00FF,
    SND_SFX_ID_MASK           = 0x03FF,
    SND_KEYON_NOTE_OVERRIDE   = 0x0400,
    SND_KEYON_VOLUME_OVERRIDE = 0x0800,
    SND_OVERRIDE_NOTE         = 0x0000,
    SND_OVERRIDE_VOLUME       = 0x0100,
    SND_FADE_INTERVAL         = 0x0000,
    SND_FADE_STEP             = 0x0100,
    SND_FADE_TARGET           = 0x0200,
    SND_SLIDE_INTERVAL        = 0x0000,
    SND_SLIDE_STEP            = 0x0100,
    SND_SLIDE_DURATION        = 0x0200,
    SND_SLIDE_START           = 0x0300
};

typedef struct {
    u8 vab;
    u8 prog;
    u8 tone;
    u8 note;
    u8 volume;
    u8 priority;
    u8 pad[2];
} SfxDef;

typedef struct {
    u16 id;
    s16 arg;
} SfxQueueEntry;

typedef struct {
    u8 seq;
    u8 vab;
    u8 fadeIn;
    u8 unk3;
} BgmDef;

extern SfxQueueEntry SOUND_QUEUE[];
extern BgmDef BGM_TRACK_DEFS[];
extern s16 BGM_TRACK_VOLUME[];

s32 getSfxVabOffset(u16 id);

extern BgmDef AREA_BGM_DEFS[];

/* Plays a sound effect on a free voice. Returns the voice, or -1. */
s32 playSFX(s32 arg)
{
    register s32 id asm("$16") = arg;
    s32 slot = allocSfxVoice(id);

    if (slot == -1) {
        return -1;
    }
    if (queueSoundCommand(id & SND_SFX_ID_MASK, slot) != -1) {
        VOICE_SFX_ID[slot] = id;
    }
    return slot;
}
#endif
