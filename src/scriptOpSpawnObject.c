// FUNC 800399c4 716 MAIN0
// MATCHING 800399c4 716
#include "scriptctx.h"
#include "TOBJ.H"
extern TObj *SCRIPT_OBJECTS[];
extern TObj *allocObjectLayer2(void);
extern TObj *allocObjectLayer4(void);
extern TObj *ObjAlloc(void);
extern void func_800EDFB8(TObj *o, int n);

/* Script opcode: creates a scene object at a position and stores it in the script's object list. */
void scriptOpSpawnObject(void)
{
    ScriptCtx *g = SCRIPT_CTX;
    int k = g->arg[1];
    int idx = g->arg[0];
    int sub = g->arg[2];
    int x = g->arg[3];
    int y = g->arg[4];
    int z = g->arg[5];
    switch (k) {
    case 2: case 9: case 10: {
        TObj *o = allocObjectLayer2();
        if (o == 0) break;
        if (k == 9) o->active = 1; else o->active = 2;
        if (k == 9) o->type = 0x19; else o->type = 0x18;
        o->animFrame = 0;
        o->subtype = sub;
        o->a.raw = x << 16;
        o->y.raw = y << 16;
        o->b.raw = z << 16;
        o->b6b = 0x80;
        o->b0c = idx;
        o->b0d = 0;
        o->b68 = 0;
        o->b9c = 0;
        o->_pad0e[0] = 0;
        o->b0f = 0;
        o->w74 = 0;
        o->w76 = 0;
        o->d94 = 0;
        switch (k) {
        case 9:
            o->b0a = 13;
            func_800EDFB8(o, 1);
            break;
        case 10:
            o->b0a = 0x10;
            o->da0 = 0;
            break;
        case 2:
            o->b0a = 2;
            break;
        }
        o->b04 = 0;
        o->step = 0;
        o->state = 0;
        SCRIPT_OBJECTS[idx] = o;
        break;
    }
    case 3: {
        TObj *o = ObjAlloc();
        if (o == 0) break;
        o->active = 1;
        o->type = 0x2e;
        o->animFrame = 0;
        o->subtype = sub;
        o->a.raw = x << 16;
        o->y.raw = y << 16;
        o->b.raw = z << 16;
        o->b6b = 0x80;
        o->b0a = 0x10;
        o->b0c = idx;
        o->b0d = 0;
        o->b68 = 0;
        o->b0f = 0;
        o->_pad0e[0] = 0;
        o->w74 = 0;
        o->w76 = 0;
        o->d94 = 0;
        o->b04 = 0;
        o->step = 0;
        o->state = 0;
        SCRIPT_OBJECTS[idx] = o;
        break;
    }
    case 4: {
        TObj *o = allocObjectLayer4();
        unsigned char c;
        if (o == 0) break;
        c = 1;
        o->active = c;
        o->type = 0x1e;
        o->animFrame = 0;
        o->subtype = sub;
        o->a.raw = x << 16;
        o->y.raw = y << 16;
        o->b.raw = z << 16;
        o->b0a = 2;
        o->b0c = idx;
        o->b0d = 0;
        o->b68 = 0;
        o->b6b = c;
        o->b0f = 0;
        o->d94 = 0;
        o->b04 = 0;
        o->step = 0;
        o->state = 0;
        SCRIPT_OBJECTS[idx] = o;
        break;
    }
    case 5: case 6: case 7: case 8:
        break;
    }
    g->pc++;
}
