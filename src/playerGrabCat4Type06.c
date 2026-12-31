// FUNC 80126a64 236 X000
// MATCHING 80126a64 236
// VERSION SLPM_80165 x00 8011CB74 236
// VERSION SLPS_01144 x00 80125774 236
// VERSION BETA_980203 x00 8012A274 236
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80126A64 (playerGrabCat4Type06.c): fields at +0xd4/+0xd6 (PAL +0xe8/+0xea).
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xd4 - 0xc0];
    unsigned short e8;
    unsigned short ea;
} P80126A64;

/* Makes the player grab the edge of a category 4 type 6 object if their hands reach it. */
void playerGrabCat4Type06(P80126A64 *o, TObj *p)
{
    if (p->b0c == 0 && p->subtype != 2
        && (unsigned short)(o->t.d->p.whole - p->d->p.whole + 45) < 91
        && (unsigned short)(p->box0 + (o->e8 - p->h->p.whole)) < 19
        && (unsigned short)(p->box2 + (o->ea - p->y.p.whole + 2)) <= p->box3
        && !(o->t.animFrame & 1)) {
        short b;
        o->t.b9e = 2;
        b = p->box0;
        o->t.wba = 0x14;
        o->t.velY = 0;
        *(short *)0x1F80019E = 0;
        *(TObj **)0x1F8003C0 = p;
        o->t.wb8 = -b;
    }
}
#elif defined(VERSION_SLPS_01144)
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xe8 - 0xd0];
    unsigned short e8;
    unsigned short ea;
} P80126A64;

/* Makes the player grab the edge of a category 4 type 6 object if their hands reach it. */
void playerGrabCat4Type06(P80126A64 *o, TObj *p)
{
    if (p->b0c == 0 && p->subtype != 2
        && (unsigned short)(o->t.d->p.whole - p->d->p.whole + 45) < 91
        && (unsigned short)(p->box0 + (o->e8 - p->h->p.whole)) < 19
        && (unsigned short)(p->box2 + (o->ea - p->y.p.whole + 2)) <= p->box3
        && !(o->t.animFrame & 1)) {
        short b;
        o->t.b9e = 2;
        b = p->box0;
        o->t.wba = 0x14;
        o->t.velY = 0;
        *(short *)0x1F80019E = 0;
        *(TObj **)0x1F8003C0 = p;
        o->t.wb8 = -b;
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80126A64 (playerGrabCat4Type06.c): PAL C of src/playerGrabCat4Type06.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xdc - 0xc0];
    unsigned short e8;
    unsigned short ea;
} P80126A64;

/* Makes the player grab the edge of a category 4 type 6 object if their hands reach it. */
void playerGrabCat4Type06(P80126A64 *o, TObj *p)
{
    if (p->b0c == 0 && p->subtype != 2
        && (unsigned short)(o->t.d->p.whole - p->d->p.whole + 45) < 91
        && (unsigned short)(p->box0 + (o->e8 - p->h->p.whole)) < 19
        && (unsigned short)(p->box2 + (o->ea - p->y.p.whole + 2)) <= p->box3
        && !(o->t.animFrame & 1)) {
        short b;
        o->t.b9e = 2;
        b = p->box0;
        o->t.wba = 0x14;
        o->t.velY = 0;
        *(short *)0x1F80019E = 0;
        *(TObj **)0x1F8003C0 = p;
        o->t.wb8 = -b;
    }
}
#else
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xe8 - 0xc0];
    unsigned short e8;
    unsigned short ea;
} P80126A64;

/* Makes the player grab the edge of a category 4 type 6 object if their hands reach it. */
void playerGrabCat4Type06(P80126A64 *o, TObj *p)
{
    if (p->b0c == 0 && p->subtype != 2
        && (unsigned short)(o->t.d->p.whole - p->d->p.whole + 45) < 91
        && (unsigned short)(p->box0 + (o->e8 - p->h->p.whole)) < 19
        && (unsigned short)(p->box2 + (o->ea - p->y.p.whole + 2)) <= p->box3
        && !(o->t.animFrame & 1)) {
        short b;
        o->t.b9e = 2;
        b = p->box0;
        o->t.wba = 0x14;
        o->t.velY = 0;
        *(short *)0x1F80019E = 0;
        *(TObj **)0x1F8003C0 = p;
        o->t.wb8 = -b;
    }
}
#endif
