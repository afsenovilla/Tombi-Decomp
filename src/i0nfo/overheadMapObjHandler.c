// FUNC 800ec234 292 I0NFO
// MATCHING 800ec234 292
// VERSION SCES_01331_R0 i0nfo 800EBD14 252
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL i0nfo 800EC234 (overheadMapObjHandler.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#include "TOBJ.H"
extern void overheadLoadMapTiles();
extern int func_8005EFE4(void);
extern void overheadBuildVisibleTileList(TObj *o);
extern void overheadRefreshMap(TObj *o);
extern void func_80018DA4(TObj *o);
extern void func_80018934(TObj *o);

/* Handler of the map of the rooms seen from above: loads it, scrolls it and draws it. */
void overheadMapObjHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        overheadLoadMapTiles();
        o->b0a = 3;
        o->w1e = (0 == 1 || 0 == 2) ? 0x20C : 0x8C;
        o->w08 = 0x7F88;
        o->d30 = 0x20;
        o->d34 = 0x20;
        o->b0f = 0;
        o->h->p.whole = 0;
        o->y.p.whole = 0;
        overheadBuildVisibleTileList(o);
        o->b6b = 0x80;
        o->b04++;
        break;
    case 1:
        overheadRefreshMap(o);
        o->visible = 1;
        func_80018DA4(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        func_80018934(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern void overheadLoadMapTiles();
extern int func_8005EFE4(void);
extern void overheadBuildVisibleTileList(TObj *o);
extern void overheadRefreshMap(TObj *o);
extern void func_80018DA4(TObj *o);
extern void func_80018934(TObj *o);

/* Handler of the map of the rooms seen from above: loads it, scrolls it and draws it. */
void overheadMapObjHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        overheadLoadMapTiles();
        o->b0a = 3;
        o->w1e = (func_8005EFE4() == 1 || func_8005EFE4() == 2) ? 0x20C : 0x8C;
        o->w08 = 0x7F88;
        o->d30 = 0x20;
        o->d34 = 0x20;
        o->b0f = 0;
        o->h->p.whole = 0;
        o->y.p.whole = 0;
        overheadBuildVisibleTileList(o);
        o->b6b = 0x80;
        o->b04++;
        break;
    case 1:
        overheadRefreshMap(o);
        o->visible = 1;
        func_80018DA4(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        func_80018934(o);
        break;
    }
}
#endif
