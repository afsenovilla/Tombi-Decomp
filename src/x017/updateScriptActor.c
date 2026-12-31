// FUNC 8011468c 516 X017
// MATCHING 8011468c 516
#include "TOBJ.H"
typedef struct {
    unsigned short b0, b1, b2, b3, w1e;
    short idx;
    void **tab;
} Ent5de4;
extern Ent5de4 SCRIPT_ACTOR_DEFS[];
extern int SPR_DATA[];
extern void FUN_8001fe94(TObj *, int); /* AnimJump */
extern void FUN_800202b4(TObj *); /* ObjCullRegister */
extern void scriptActorRun(TObj *);
extern void scriptActorLeaveScene(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of a character created by a scene script. */
void updateScriptActor(TObj *o)
{
    char pad[16];

    switch (o->b04) {
    case 0:
        o->box0 = SCRIPT_ACTOR_DEFS[o->subtype].b0;
        o->box1 = SCRIPT_ACTOR_DEFS[o->subtype].b1;
        o->box2 = SCRIPT_ACTOR_DEFS[o->subtype].b2;
        o->box3 = SCRIPT_ACTOR_DEFS[o->subtype].b3;
        o->w1e = SCRIPT_ACTOR_DEFS[o->subtype].w1e;
        o->d3c = SPR_DATA[SCRIPT_ACTOR_DEFS[o->subtype].idx];
        o->anim = SCRIPT_ACTOR_DEFS[o->subtype].tab[o->w74];
        FUN_8001fe94(o, o->w76);
        o->b0a = 2;
        o->d8c = 0;
        o->b0d = 0;
        switch (o->subtype) {
        case 9:
            o->b0d = 1;
            o->w08 = 0x7fc8;
            o->b0a = 0;
            break;
        case 10:
            o->b0d = 1;
            o->w08 = 0x7809;
            break;
        }
        o->category |= 0x80;
        o->b04++;
        break;
    case 1:
        FUN_800202b4(o);
        scriptActorRun(o);
        break;
    case 2:
        FUN_800202b4(o);
        if (o->step == 0)
            scriptActorLeaveScene(o);
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
