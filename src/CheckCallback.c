// FUNC 80068520 16 MAIN0
// MATCHING 80068520 16
// VERSION SCUS_94236 scus94236 80067F78 16
// VERSION SCES_01331_R0 sces01331r0 8006851C 16
// Ported from psx_tomba (psyq/libetc/intr.c, CheckCallback); MIT licence of the original project.
#if defined(VERSION_SCUS_94236)
// USA version of PAL main0 80068520 (CheckCallback.c): JP C of src/CheckCallback_slps01144.c (CheckCallback_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern unsigned short D_8009641A;

/* Psy-Q libetc: tells whether the program is inside an interrupt callback. */
unsigned short CheckCallback(void)
{
    return D_8009641A;
}
#elif defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version of PAL main0 80068520 (CheckCallback.c): JP C of src/CheckCallback_slps01144.c (CheckCallback_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
extern unsigned short D_8009C00A;

/* Psy-Q libetc: tells whether the program is inside an interrupt callback. */
unsigned short CheckCallback(void)
{
    return D_8009C00A;
}
#else
#define SKIP_ASM
#include "common.h"

#define JB_SP 1
extern int setjmp(jmp_buf);
long long startIntrDMA();
void* startIntrVSync();
void trapIntr();
static void memclr(s32* mem, int len);
void memclr(s32* mem, int len);

typedef int jmp_buf[12];
struct Intr {
    u16 unk0;
    u16 isCbContext;
    s16 D_800B5FFC[24];
    s32 D_800B602C;
    jmp_buf env;
    s32 stack[0x400];
};
extern struct Intr intr_env;
extern int VSyncCallback(void (*f)());
struct intr {
    const char* ver;
    void (*cb)();
    void (*set)(int arg0, void (*cb)(void));
    int (*start)();
    int (*stop)();
    int (*unk14)(int, void (*f)());
    int (*restart)();
    short* unk1C;
};
extern struct intr* D_800974A0;
int VSyncCallback(void (*func)());
extern volatile u16* D_800974A8;
extern volatile s32* D_800974AC;
void HookEntryInt(jmp_buf env);
extern volatile u16* D_800974A4;

int ResetCallback(void);

void InterruptCallback(int arg0, void (*cb)(void));

void DMACallback(void);

int VSyncCallback(void (*func)());

int VSyncCallbacks(int n, void (*func)());

int StopCallback(void);

int RestartCallback(void);

/* Psy-Q libetc: tells whether the program is inside an interrupt callback. */
int CheckCallback() { return intr_env.isCbContext; }

int GetIntrMask();

int SetIntrMask(int mask);

void* startIntr(void);

INCLUDE_RODATA("asm/scus_942.36/nonmatchings/psyq/libetc/intr", D_800161F8);

INCLUDE_ASM("asm/scus_942.36/nonmatchings/psyq/libetc/intr", trapIntr);

INCLUDE_ASM("asm/scus_942.36/nonmatchings/psyq/libetc/intr", setIntr);

u16* stopIntr(void);

u16* restartIntr(void);

void memclr(s32* mem, int len);

INCLUDE_ASM("asm/scus_942.36/nonmatchings/psyq/libetc/intr", func_80068534);

INCLUDE_ASM("asm/scus_942.36/nonmatchings/psyq/libetc/intr", _96_remove);

INCLUDE_RODATA("asm/scus_942.36/nonmatchings/psyq/libetc/intr", D_80016264);

INCLUDE_RODATA("asm/scus_942.36/nonmatchings/psyq/libetc/intr", D_80016280);

INCLUDE_RODATA("asm/scus_942.36/nonmatchings/psyq/libetc/intr", jtbl_80016290);
#endif
