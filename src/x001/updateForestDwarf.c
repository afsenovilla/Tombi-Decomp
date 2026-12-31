// FUNC 8013649c 704 X001
// MATCHING 8013649c 704
#include "TOBJ.H"

extern unsigned short GAME[], GAME_SELECTED_SECTION[];
extern int DAT_1f8002d0[], DAT_1f8002e4[];
extern void *D_8013DE3C[], *D_8013DDE4[];
extern void AnimLoadDuration(TObj *);
extern int AnimAdvance(TObj *);
extern int ObjCullRegister(TObj *);
extern void initForestDwarf(TObj *);
extern void stepForestDwarfWander(TObj *);
extern void wrongWayHintTalk(TObj *);
extern void forestDwarfFlee(TObj *);
extern void forestDwarfCaught(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of a forest dwarf: wanders, is caught, leaves or tells the player that they are going the wrong
 * way. */
void updateForestDwarf(TObj *o)
{
    switch (o->b04) {
    case 0:
        if (o->subtype == 0) {
        o->box0 = 8;
        o->box1 = 0x10;
        o->box3 = 0x10;
        o->box2 = 8;
        o->w1e = 1;
        o->b0d = 0;
        if (GAME[0] == 1 && GAME_SELECTED_SECTION[0] < 2) {
            o->d3c = DAT_1f8002d0[0];
            o->anim = D_8013DE3C[0];
        } else {
            o->d3c = DAT_1f8002e4[0];
            o->anim = D_8013DDE4[0];
        }
        o->category |= 0x80;
        AnimLoadDuration(o);
        o->b04++;
        } else {
            initForestDwarf(o);
        }
        break;
    case 1:
        if (ObjCullRegister(o) == 0)
            break;
        if (o->subtype == 0) {
            stepForestDwarfWander(o);
            break;
        }
        if (*(int *)GAME == 0x20001)
            o->w1e = 2;
        else
            o->w1e = 1;
        switch (o->subtype) {
        case 1:
        case 4:
            o->b04 = 2;
            o->step = 0;
            o->state = 0;
            break;
        case 2:
        case 3:
            AnimAdvance(o);
            break;
        }
        break;
    case 2:
        ObjCullRegister(o);
        if (*(int *)GAME == 0x20001)
            o->w1e = 2;
        else
            o->w1e = 1;
        switch (o->subtype) {
        case 0:
            switch (o->step) {
            case 0:
                o->step = 1;
                break;
            case 1:
                AnimAdvance(o);
                break;
            case 2:
                o->b04 = 3;
                break;
            case 3:
                wrongWayHintTalk(o);
                break;
            case 4:
                if (o->visible == 0)
                    o->b04 = 3;
                break;
            }
            break;
        case 1:
        case 2:
            forestDwarfFlee(o);
            break;
        case 3:
        case 4:
            forestDwarfCaught(o);
            break;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
