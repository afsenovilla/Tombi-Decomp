// FUNC 80118014 168 X017
// MATCHING 80118014 168
#include "TOBJ.H"
extern void initWaterfallHintNpc(TObj *);
extern int ObjCullRegister(TObj *);
extern void stepWaterfallHintNpcTalk(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the character of the waterfall hint. */
void updateWaterfallHintNpc(TObj *o)
{
    switch (o->b04) {
    case 0:
        initWaterfallHintNpc(o);
        break;
    case 1:
        ObjCullRegister(o);
        stepWaterfallHintNpcTalk(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
