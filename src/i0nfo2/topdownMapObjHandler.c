// FUNC 800eda90 504 I0NFO2
// MATCHING 800eda90 504
// VERSION SCES_01331_R0 i0nfo2 800ED564 464
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL i0nfo2 800EDA90 (topdownMapObjHandler.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
typedef struct { char pad[0x176]; short s176; short pad178; unsigned short s17a; } SpadXY;
#define SPXY ((SpadXY *)0x1F800000)
extern void DrawSync(int);
extern int GetGraphType(void);
extern void ObjListPush_1F80022C(TObj *o);
extern void freeObjectLayer7(TObj *o);
extern void topdownLoadMapTiles(void);
extern void topdownUploadMapStrip(int, int);
extern void topdownBuildVisibleTileList(TObj *);
extern unsigned char D_800A60A3;
extern int TOPDOWN_MAP_STRIP_BUFFER;

/* Handler of the map of the rooms seen from above: loads it, scrolls it and draws it. */
void topdownMapObjHandler(TObj *o)
{
    unsigned char s = o->b04;
    switch (s) {
    case 0:
        topdownLoadMapTiles();
        o->b0a = 3;
        o->w1e = (0 == 1 || 0 == 2) ? 0x20C : 0x8C;
        o->w08 = 0x7F88;
        o->d30 = 0x20;
        o->d34 = 0x20;
        o->b0f = 0;
        o->h->p.whole = 0;
        o->y.p.whole = 0;
        topdownBuildVisibleTileList(o);
        o->b6b = 0x80;
        o->b04++;
        break;
    case 1:
        o->d30 = SPXY->s176 + 0xA1;
        o->d34 = (short)SPXY->s17a - 0xEF;
        S16(o->h, 2) = 0x1F - (((unsigned short)SPXY->s176 + 0xA0) & 0x1F);
        o->y.p.whole = 0x1F - ((SPXY->s17a - 0xF0) & 0x1F);
        topdownBuildVisibleTileList(o);
        topdownUploadMapStrip(0, TOPDOWN_MAP_STRIP_BUFFER);
        DrawSync(0);
        topdownUploadMapStrip(1, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(2, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(3, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(4, TOPDOWN_MAP_STRIP_BUFFER);
        if (D_800A60A3 == 0) {
            o->b6b = 0x80;
        } else {
            o->b6b = 0;
        }
        o->visible = 1;
        ObjListPush_1F80022C(o);
        break;
    case 2:
        o->b04 = s + 1;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
#else
#include "TOBJ.H"
#include "raw7.h"
#include "spad.h"
typedef struct { char pad[0x176]; short s176; short pad178; unsigned short s17a; } SpadXY;
#define SPXY ((SpadXY *)0x1F800000)
extern void DrawSync(int);
extern int GetGraphType(void);
extern void ObjListPush_1F80022C(TObj *o);
extern void freeObjectLayer7(TObj *o);
extern void topdownLoadMapTiles(void);
extern void topdownUploadMapStrip(int, int);
extern void topdownBuildVisibleTileList(TObj *);
extern unsigned char D_800A60A3;
extern int TOPDOWN_MAP_STRIP_BUFFER;

/* Handler of the map of the rooms seen from above: loads it, scrolls it and draws it. */
void topdownMapObjHandler(TObj *o)
{
    unsigned char s = o->b04;
    switch (s) {
    case 0:
        topdownLoadMapTiles();
        o->b0a = 3;
        o->w1e = (GetGraphType() == 1 || GetGraphType() == 2) ? 0x20C : 0x8C;
        o->w08 = 0x7F88;
        o->d30 = 0x20;
        o->d34 = 0x20;
        o->b0f = 0;
        o->h->p.whole = 0;
        o->y.p.whole = 0;
        topdownBuildVisibleTileList(o);
        o->b6b = 0x80;
        o->b04++;
        break;
    case 1:
        o->d30 = SPXY->s176 + 0xA1;
        o->d34 = (short)SPXY->s17a - 0xEF;
        S16(o->h, 2) = 0x1F - (((unsigned short)SPXY->s176 + 0xA0) & 0x1F);
        o->y.p.whole = 0x1F - ((SPXY->s17a - 0xF0) & 0x1F);
        topdownBuildVisibleTileList(o);
        topdownUploadMapStrip(0, TOPDOWN_MAP_STRIP_BUFFER);
        DrawSync(0);
        topdownUploadMapStrip(1, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(2, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(3, TOPDOWN_MAP_STRIP_BUFFER);
        topdownUploadMapStrip(4, TOPDOWN_MAP_STRIP_BUFFER);
        if (D_800A60A3 == 0) {
            o->b6b = 0x80;
        } else {
            o->b6b = 0;
        }
        o->visible = 1;
        ObjListPush_1F80022C(o);
        break;
    case 2:
        o->b04 = s + 1;
        break;
    case 3:
        freeObjectLayer7(o);
        break;
    }
}
#endif
