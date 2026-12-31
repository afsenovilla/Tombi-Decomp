// FUNC 8010afc4 140 X000
// MATCHING 8010afc4 140
// probably: player step entry: clears the D_8009C330 fields and motion, anim D_80010748, state++, slope tilt; unreferenced
// VERSION SLPM_80165 x00 801064C8 124
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 8010AFC4 (playerStepEntryResetAnimNext.c): Does not reset +0x8c from the per-object table.
typedef struct D { char pad0[8]; char a; char pad1[0x20-9]; short b; char pad2[0x2c-0x22]; short c; short d; } D;
typedef struct O { char pad0[6]; unsigned char n; char pad1[0x24-7]; void *fn; char pad2[0x7c-0x28]; short s7c; short s7e; char pad3[0x8c-0x80]; int v8c; char pad4[0x9c-0x90]; char c9c; char pad5[0xa5-0x9d]; char ca5; char pad6[0xac-0xa6]; char cac; char pad7[0xb0-0xad]; short sb0; short sb2; } O;
extern D *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void AnimLoadDuration(void);
extern void PLAYER_IDLE_ANIM(void);

/* Start of a player step that leaves them standing still. No caller found. */
void playerStepEntryResetAnimNext(O *o)
{
PLAYER_EXT->a = 0;
o->ca5 = 0;
o->c9c = 0;
o->cac = 0;
o->sb2 = 0;
o->s7c = 0;
o->s7e = 0;
PLAYER_EXT->b = 0;
PLAYER_EXT->c = 0;
PLAYER_EXT->d = 0;
o->fn = PLAYER_IDLE_ANIM;
AnimLoadDuration();
o->n++;
}
#else
typedef struct D { char pad0[8]; char a; char pad1[0x20-9]; short b; char pad2[0x2c-0x22]; short c; short d; } D;
typedef struct O { char pad0[6]; unsigned char n; char pad1[0x24-7]; void *fn; char pad2[0x7c-0x28]; short s7c; short s7e; char pad3[0x8c-0x80]; int v8c; char pad4[0x9c-0x90]; char c9c; char pad5[0xa5-0x9d]; char ca5; char pad6[0xac-0xa6]; char cac; char pad7[0xb0-0xad]; short sb0; short sb2; } O;
extern D *PLAYER_EXT;
extern unsigned char SLOPE_TILT_TABLE[];
extern void AnimLoadDuration(void);
extern void PLAYER_IDLE_ANIM(void);

/* Start of a player step that leaves them standing still. No caller found. */
void playerStepEntryResetAnimNext(O *o)
{
PLAYER_EXT->a = 0;
o->ca5 = 0;
o->c9c = 0;
o->cac = 0;
o->sb2 = 0;
o->s7c = 0;
o->s7e = 0;
PLAYER_EXT->b = 0;
PLAYER_EXT->c = 0;
PLAYER_EXT->d = 0;
o->fn = PLAYER_IDLE_ANIM;
AnimLoadDuration();
o->v8c = SLOPE_TILT_TABLE[o->sb0];
o->n++;
}
#endif
