// FUNC 80129524 168 X004
// MATCHING 80129524 168
#include "TOBJ.H"
extern void initMermaid(TObj *);
extern int ObjCullRegister(TObj *);
extern void stepMermaidTalk(TObj *);
extern void freeObjectLayer2(TObj *);

/* Handler of the mermaid. */
void updateMermaid(TObj *o)
{
    switch (o->b04) {
    case 0:
        initMermaid(o);
        break;
    case 1:
        ObjCullRegister(o);
        stepMermaidTalk(o);
        break;
    case 2:
        o->b04++;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
