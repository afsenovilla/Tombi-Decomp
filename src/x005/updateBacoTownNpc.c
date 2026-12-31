// FUNC 801171a4 168 X005
// MATCHING 801171a4 168
#include "TOBJ.H"
extern void initBacoTownNpc(TObj *);
extern int FUN_800202b4(TObj *); /* ObjCullRegister */
extern void stepBacoTownNpcTalk(TObj *);   /* 0x80116E78, the jal of case 1 */
extern void freeObjectLayer2(TObj *);

/* Handler of a character of Baccus Village. */
void updateBacoTownNpc(TObj *o)
{
    switch (o->b04) {
    case 0:
        initBacoTownNpc(o);
        break;
    case 1:
        FUN_800202b4(o);
        stepBacoTownNpcTalk(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
