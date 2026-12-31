// FUNC 8001f6b4 364 MAIN0
// MATCHING 8001f6b4 364
// VERSION SLPM_80165 slpm80165 8001EC84 348
// VERSION SLPS_01144 slps01144 8001F3E0 356
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8001F6B4 (SoundInit.c): 2 sequence slots (PAL 4), no pitch slide or jingle state.
#include "globals.h"
typedef struct { int mask; short pad0; short pad1; short mvl, mvr; short pad2[4]; short cdvl, cdvr; short pad3[2]; int cdmix; } SC;
extern void SoundShutdown(void);
extern void SsInitHot(void);
extern void SsSetTableSize(void *, int, int);
extern void SsSetTickMode(int);
extern void SsSetAutoKeyOffMode(int);
extern void SpuSetKey(int, int);
extern void SsSetReservedVoice(int);
extern void SpuSetCommonAttr(void *);
extern void SsStart(void);
extern char DAT_800a2270[];
extern int SOUND_SPU_COMMON_ATTR;
extern short DAT_8009bce4, DAT_8009bce6, DAT_8009bcf0, DAT_8009bcf2;
extern int DAT_8009bcf8;
extern short VOICE_SFX_ID[];
extern short VAB_IDS[];

/* Starts the sound library, reserves the voices and resets the command queue, the music and the effect
 * state. */
void SoundInit(void)
{
    int i;
    short m;
    int *s;
    short *q, *p;
    if (SOUND_INITIALIZED != 0)
        SoundShutdown();
    SsInitHot();
    SsSetTableSize(DAT_800a2270, 2, 1);
    SsSetTickMode(1);
    SsSetAutoKeyOffMode(0);
    SpuSetKey(0, 0xffffff);
    SsSetReservedVoice(0x10);
    s = &SOUND_SPU_COMMON_ATTR;
    *s = 0x2c3;
    DAT_8009bce4 = 0x3fff;
    DAT_8009bce6 = 0x3fff;
    DAT_8009bcf0 = 0x7fff;
    DAT_8009bcf2 = 0x7fff;
    DAT_8009bcf8 = 1;
    SpuSetCommonAttr(s);
    SsStart();
    i = 0;
    SOUND_QUEUE_TAIL = 0;
    SOUND_QUEUE_HEAD = 0;
    SOUND_QUEUE_COUNT = 0;
    BGM_VOLUME = 0;
    BGM_FADE_ACTIVE = 0;
    do {
        VOICE_PRIORITY[i] = 0xf;
        VOICE_SFX_ID[i] = -1;
        i++;
    } while (i < 0x18);
    m = -1;
    i = 7;
    do {
        VAB_IDS[i] = m;
        i--;
    } while (i >= 0);
    BGM_SEQ_ID = -1;
    SOUND_INITIALIZED = 1;
}
#elif defined(VERSION_SLPS_01144)
#include "globals.h"
typedef struct { int mask; short pad0; short pad1; short mvl, mvr; short pad2[4]; short cdvl, cdvr; short pad3[2]; int cdmix; } SC;
extern void SoundShutdown(void);
extern void SsInitHot(void);
extern void SsSetTableSize(void *, int, int);
extern void SsSetTickMode(int);
extern void SsSetAutoKeyOffMode(int);
extern void SpuSetKey(int, int);
extern void SsSetReservedVoice(int);
extern void SpuSetCommonAttr(void *);
extern void SsStart(void);
extern char DAT_800a2270[];
extern int SOUND_SPU_COMMON_ATTR;
extern short DAT_8009bce4, DAT_8009bce6, DAT_8009bcf0, DAT_8009bcf2;
extern int DAT_8009bcf8;
extern short VOICE_SFX_ID[];
extern short VAB_IDS[];

/* Starts the sound library, reserves the voices and resets the command queue, the music and the effect
 * state. */
void func_8001F3E0(void)
{
    int i;
    short m;
    int *s;
    short *q, *p;
    if (SOUND_INITIALIZED != 0)
        SoundShutdown();
    SsInitHot();
    SsSetTableSize(DAT_800a2270, 4, 1);
    SsSetTickMode(1);
    SsSetAutoKeyOffMode(0);
    SpuSetKey(0, 0xffffff);
    SsSetReservedVoice(0x10);
    s = &SOUND_SPU_COMMON_ATTR;
    *s = 0x2c3;
    DAT_8009bce4 = 0x3fff;
    DAT_8009bce6 = 0x3fff;
    DAT_8009bcf0 = 0x7fff;
    DAT_8009bcf2 = 0x7fff;
    DAT_8009bcf8 = 1;
    SpuSetCommonAttr(s);
    SsStart();
    i = 0;
    SOUND_QUEUE_HEAD = 0;
    SOUND_QUEUE_COUNT = 0;
    BGM_VOLUME = 0;
    BGM_FADE_ACTIVE = 0;
    PITCH_SLIDE_ACTIVE = 0;
    do {
        VOICE_PRIORITY[i] = 0xf;
        VOICE_SFX_ID[i] = -1;
        i++;
    } while (i < 0x18);
    m = -1;
    i = 7;
    do {
        VAB_IDS[i] = m;
        i--;
    } while (i >= 0);
    BGM_SEQ_ID = -1;
    JINGLE_SEQ_ID = -1;
    SOUND_INITIALIZED = 1;
}
#else
#include "globals.h"
typedef struct { int mask; short pad0; short pad1; short mvl, mvr; short pad2[4]; short cdvl, cdvr; short pad3[2]; int cdmix; } SC;
extern void SoundShutdown(void);
extern void SsInitHot(void);
extern void SsSetTableSize(void *, int, int);
extern void SsSetTickMode(int);
extern void SsSetAutoKeyOffMode(int);
extern void SpuSetKey(int, int);
extern void SsSetReservedVoice(int);
extern void SpuSetCommonAttr(void *);
extern void SsStart(void);
extern char DAT_800a2270[];
extern int SOUND_SPU_COMMON_ATTR;
extern short DAT_8009bce4, DAT_8009bce6, DAT_8009bcf0, DAT_8009bcf2;
extern int DAT_8009bcf8;
extern short VOICE_SFX_ID[];
extern short VAB_IDS[];

/* Starts the sound library, reserves the voices and resets the command queue, the music and the effect
 * state. */
void SoundInit(void)
{
    int i;
    short m;
    int *s;
    short *q, *p;
    if (SOUND_INITIALIZED != 0)
        SoundShutdown();
    SsInitHot();
    SsSetTableSize(DAT_800a2270, 4, 1);
    SsSetTickMode(1);
    SsSetAutoKeyOffMode(0);
    SpuSetKey(0, 0xffffff);
    SsSetReservedVoice(0x10);
    s = &SOUND_SPU_COMMON_ATTR;
    *s = 0x2c3;
    DAT_8009bce4 = 0x3fff;
    DAT_8009bce6 = 0x3fff;
    DAT_8009bcf0 = 0x7fff;
    DAT_8009bcf2 = 0x7fff;
    DAT_8009bcf8 = 1;
    SpuSetCommonAttr(s);
    SsStart();
    i = 0;
    SOUND_QUEUE_TAIL = 0;
    SOUND_QUEUE_HEAD = 0;
    SOUND_QUEUE_COUNT = 0;
    BGM_VOLUME = 0;
    BGM_FADE_ACTIVE = 0;
    PITCH_SLIDE_ACTIVE = 0;
    do {
        VOICE_PRIORITY[i] = 0xf;
        VOICE_SFX_ID[i] = -1;
        i++;
    } while (i < 0x18);
    m = -1;
    i = 7;
    do {
        VAB_IDS[i] = m;
        i--;
    } while (i >= 0);
    BGM_SEQ_ID = -1;
    JINGLE_SEQ_ID = -1;
    SOUND_INITIALIZED = 1;
}
#endif
