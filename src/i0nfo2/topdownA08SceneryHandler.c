// FUNC 800f1a60 332 I0NFO2
// MATCHING 800f1a60 332
#include "TOBJ.H"
extern struct { unsigned short v; } TOPDOWN_A08_SCENERY_DEF;
extern struct { short v; } D_800FEE74;
extern struct { void **v; } D_800FEE78;
extern int SPR_DATA[];
extern void AnimLoadDuration(TObj *o);
extern void ObjListPush_1F800220(TObj *o);
extern void ObjFree(TObj *o);

/* Handler of a scenery sprite of Baccus Lake. */
void topdownA08SceneryHandler(TObj *o)
{
    switch (o->b04) {
    case 0:
        o->w1e = TOPDOWN_A08_SCENERY_DEF.v;
        o->d3c = SPR_DATA[D_800FEE74.v];
        o->animFrame = 0;
        o->b0d = 1;
        o->w08 = 0x7FC8;
        o->anim = D_800FEE78.v[o->b0c & 0x7F];
        AnimLoadDuration(o);
        o->b6b = 0x80;
        o->b0a = 0xD;
        *(signed char *)&o->b0f = -0xC;
        o->d8c = 0;
        o->category |= 0x80;
        o->b04++;
        if (o->b0c & 0x80) o->b04 = 3;
        break;
    case 1:
        o->visible = 1;
        ObjListPush_1F800220(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        ObjFree(o);
        break;
    }
}
