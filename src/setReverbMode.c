// FUNC 8001f5b8 104 MAIN0
// MATCHING 8001f5b8 104
// VERSION SLPM_80165 slpm80165 8001EBB4 96
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 8001F5B8 (setReverbMode.c): reverb switched on last, no 80076dcc call.
typedef struct S { int a; int b; short c; short d; int e[2]; } S;
extern void SpuReserveReverbWorkArea(int);
extern void SpuSetReverbModeParam(S *);
extern void SpuSetReverb(int);
extern void SpuSetReverbDepth(S *);
extern void SpuSetReverbVoice(int, int);

/* Turns reverb on with a type and a depth, for the music voices only. */
void setReverbMode(unsigned int a, short b)
{
    S s;
    s.a = 7;
    s.b = a | 0x100;
    s.c = b;
    s.d = b;
    SpuSetReverbModeParam(&s);
    SpuSetReverbDepth(&s);
    SpuSetReverbVoice(1, 0xffff);
    SpuSetReverbVoice(0, 0xff0000);
    SpuSetReverb(1);
}
#else
typedef struct S { int a; int b; short c; short d; int e[2]; } S;
extern void SpuReserveReverbWorkArea(int);
extern void SpuSetReverbModeParam(S *);
extern void SpuSetReverb(int);
extern void SpuSetReverbDepth(S *);
extern void SpuSetReverbVoice(int, int);

/* Turns reverb on with a type and a depth, for the music voices only. */
void setReverbMode(unsigned int a, short b)
{
    S s;
    s.a = 7;
    s.b = a | 0x100;
    s.c = b;
    s.d = b;
    SpuReserveReverbWorkArea(1);
    SpuSetReverbModeParam(&s);
    SpuSetReverb(1);
    SpuSetReverbDepth(&s);
    SpuSetReverbVoice(1, 0xffff);
    SpuSetReverbVoice(0, 0xff0000);
}
#endif
