// FUNC 80129be4 220 X003
// MATCHING 80129be4 220
#include "TOBJ.H"
extern void initPhoenixSpiritHintNpc(TObj *);
extern void stepPhoenixSpiritHintTalk(TObj *);
extern int ObjCullRegister(TObj *);
extern int AnimAdvance(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the characters who talk about the evil spirit of Phoenix Mountain. */
void updatePhoenixSpiritHintNpc(TObj *o)
{
    unsigned char b = o->b04;

    switch (b) {
    case 0:
        initPhoenixSpiritHintNpc(o);
        break;
    case 1:
        ObjCullRegister(o);
        stepPhoenixSpiritHintTalk(o);
        break;
    case 2:
        if ((unsigned short)o->wba == 3) {
            ObjCullRegister(o);
            AnimAdvance(o);
            if (o->visible == 0)
                o->b04 = 3;
        } else {
            o->b04 = b + 1;
        }
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
