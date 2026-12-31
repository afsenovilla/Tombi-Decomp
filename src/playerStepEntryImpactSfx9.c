// FUNC 801043f4 96 X000
// MATCHING 801043f4 96
// probably: player step entry: sfx 9, anim 0xD, spawnImpactEffect 2, state++; unreferenced
// VERSION SLPM_80165 x00 800FD7E8 168
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 801043F4 (playerStepEntryImpactSfx9.c): player animation change inline (PAL calls PlayerSetAnimIfChanged). Also calls spawnItemNotification(1, 6).
typedef struct { char p_[0x2c]; unsigned short animTimer, animFrame; } AnimP_;
extern AnimP_ *D_8009C330_anim;
extern void func_800EDA04(void *);
extern void AnimLoadDuration(void *);
#define PlayerSetAnimIfChanged(o, n) {                                                   \
    AnimP_ *p_ = D_8009C330_anim;                                     \
    p_->animTimer = (n);                                              \
    if (p_->animFrame != (n)) {                                       \
        func_800EDA04(o);                                             \
        AnimLoadDuration(o);                                             \
        D_8009C330_anim->animFrame = D_8009C330_anim->animTimer;      \
    }                                                                 \
}
extern void playSFX(int);
extern void spawnImpactEffect(int a, int b, int c, int d);

extern void spawnItemNotification(int, int);

/* Start of a player step with a bite effect. No caller found. */
void playerStepEntryImpactSfx9(char *o)
{
    *(short *)(o + 0x20) = 0;
    spawnItemNotification(1, 6);
    playSFX(9);
    PlayerSetAnimIfChanged(o, 0xd);
    spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
    o[6]++;
}
#else
extern void playSFX(int);
extern void PlayerSetAnimIfChanged(void *o, int a);
extern void spawnImpactEffect(int a, int b, int c, int d);

/* Start of a player step with a bite effect. No caller found. */
void playerStepEntryImpactSfx9(char *o)
{
    *(short *)(o + 0x20) = 0;
    playSFX(9);
    PlayerSetAnimIfChanged(o, 0xd);
    spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
    o[6]++;
}
#endif
