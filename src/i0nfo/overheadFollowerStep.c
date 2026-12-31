// FUNC 800edad4 888 I0NFO
// MATCHING 800edad4 888
#include "TOBJ.H"
extern void func_8001FE6C(TObj *o); /* AnimLoadDuration */
extern void func_800202B4(TObj *o); /* ObjCullRegister */
extern void **OVERHEAD_ACTOR_ANIMS[][3];
extern TObj PLAYER;
extern unsigned char D_8009CEAB;
extern unsigned char D_8009CEDB;
extern signed char GAME_PLAYER_MODE[];

/* Keeps a companion sprite beside the player, by the side they face. */
void overheadFollowerStep(TObj *o)
{
    func_800202B4(o);
    if (D_8009CEAB == 5) return;
    switch (PLAYER.animFrame & 7) {
    case 0:
        o->animFrame = 0;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD2];
        o->a.p.whole = PLAYER.a.p.whole - 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f + 1;
        break;
    case 1:
        o->animFrame = 0;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole - 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f - 2;
        break;
    case 2:
        o->animFrame = 0;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f - 2;
        break;
    case 3:
        o->animFrame = 2;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole + 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f - 2;
        break;
    case 4:
        o->animFrame = 2;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD2];
        o->a.p.whole = PLAYER.a.p.whole + 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f + 1;
        break;
    case 5:
        o->animFrame = 2;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole + 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f + 1;
        break;
    case 6:
        o->animFrame = 0;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f + 1;
        break;
    case 7:
        o->animFrame = 0;
        o->anim = OVERHEAD_ACTOR_ANIMS[o->subtype][0][0xD3];
        o->a.p.whole = PLAYER.a.p.whole - 4;
        o->y.p.whole = PLAYER.y.p.whole - 0x10;
        o->b0f = PLAYER.b0f + 1;
        break;
    }
    func_8001FE6C(o);
    o->b.raw = PLAYER.b.raw;
    o->_pad0e[0] = 3;
    if (GAME_PLAYER_MODE[0] == 3) {
        o->b04 = 3;
        o->step = 0;
        o->state = 0;
        o->substep = 0;
    }
    if (D_8009CEDB == 1) {
        D_8009CEDB = 2;
        o->b04 = 3;
        o->step = 0;
        o->state = 0;
        o->substep = 0;
    }
}
