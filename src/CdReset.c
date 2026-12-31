// FUNC 80064d64 108 MAIN0
// MATCHING 80064d64 108
// Ported from psx_tomba (psyq/libcd/sys.c, CdReset); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "psyq/libcd.h"

extern int D_80095F64[];
extern CdlCB CD_CBSYNC;
extern s32 CD_DEBUG;
extern CdlCB CD_CBREADY;
extern u8 CD_STATUS;
extern CdlLOC CD_POS;
extern const char* CD_COMSTR[];
extern const char* CD_INTSTR[];
extern u8 CD_COM;
extern u8 CD_MODE;

int CdStatus(void);

int CdMode(void);

int CdLastCom(void);

CdlLOC* CdLastPos(void);

/* Psy-Q libcd: resets the CD-ROM library. */
int CdReset(int mode)
{
    if (mode == CdlModeAP) {
        CD_initintr();
        return 1;
    }
    if (CD_init()) {
        return 0;
    }
    if (mode == CdlModeDA && CD_initvol()) {
        return 0;
    }
    return 1;
}

void CdFlush(void);

s32 CdSetDebug(s32 level);

char* CdComstr(u_char com);

char* CdIntstr(u_char intr);

int CdSync(int mode, u_char* result);

int CdReady(int mode, u_char* result);

CdlCB CdSyncCallback(CdlCB func);

CdlCB CdReadyCallback(CdlCB func);

/* Repeats the CD command up to four times until it is accepted. */
static inline int loop(u_char com, u_char* param, u_char* result, int arg3) {
    int i;
    CdlCB cbprev = CD_CBSYNC;
    for (i = 3; i != -1; --i) {
        CD_CBSYNC = 0;

        if (com != 1 && (CD_STATUS & CdlStatShellOpen) != 0) {
            CD_cw(CdlNop, 0, 0, 0);
        }

        if (param == 0 || D_80095F64[com] == 0 ||
            CD_cw(CdlSetloc, param, result, 0) == 0) {
            CD_CBSYNC = cbprev;
            if (CD_cw(com, param, result, arg3) == 0) {
                return 0;
            }
        }
    }

    CD_CBSYNC = cbprev;
    return -1;
}

int CdControl(u_char com, u_char* param, u_char* result);

int CdControlF(u_char com, u_char* param);

int CdControlB(u_char com, u_char* param, u_char* result);

int CdMix(CdlATV* vol);

int CdGetSector(void* madr, int size);
void(*CdDataCallback(void (*func)()));

int CdDataSync(int mode);

CdlLOC* CdIntToPos(int i, CdlLOC* p);

int CdPosToInt(CdlLOC* p);
