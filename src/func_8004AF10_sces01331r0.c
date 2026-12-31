// VERSION SCES_01331_R0 sces01331r0 8004AF10 1496
// FLAGS -O2 -G0
// HEADERS tomba26
#if defined(VERSION_SCES_01331_R0)
// Ported from psx_tomba (main/game/objpool.c, func_8004AF10); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"
extern u16  D_8009C452;
extern u8 D_8009CAE9;
#include "game/area_module.h"
#define SETANIM(o, a, b) \
    switch ((o)->unk6A - 1) { \
    case 0: func_800E7DF8(&PLAYER.obj, a, b); break; \
    case 1: func_800E8A30(&PLAYER.obj, a, b); break; \
    case 2: func_800E8758(&PLAYER.obj, a, b); break; \
    }
#define SETANIM(o, a, b) \
    switch ((o)->unk6A - 1) { \
    case 0: func_800E7DF8(&PLAYER.obj, a, b); break; \
    case 1: func_800E8A30(&PLAYER.obj, a, b); break; \
    case 2: func_800E8758(&PLAYER.obj, a, b); break; \
    }
// INCLUDE_ASM("nonmatchings/main/game/objpool", func_8004AF10);
extern void *D_80015028[];
extern void *D_80015040[];
extern void *D_80015054[];
extern void *D_8001506C[];

/* Handler of an object with other pictures and colours in each area. Its exact kind is not certain. */
void func_8004AF10_sces01331r0(GameObject *obj)
{
    Player *pl = &PLAYER;
    s32 f;

    switch (obj->state) {
    case 0:
        if (obj->id == 0) {
            obj->state = 3;
            break;
        }
        obj->unk6A = 0;
        switch (GAME.selectedArea) {
        case 0:
            obj->tpage = 0xE;
            *(void ***)&obj->unkA8 = D_80015040;
            break;
        case 1:
            switch ((s32)D_8009C452) {
            case 0:
            case 1:
                obj->tpage = 0xB;
                break;
            case 2:
            case 3:
            case 4:
                obj->tpage = 6;
                break;
            }
            *(void ***)&obj->unkA8 = D_80015040;
            break;
        case 2:
            switch ((s32)D_8009C452) {
            case 0:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_8001506C;
                obj->unk6A = 1;
                break;
            case 3:
                obj->tpage = 0x10;
                *(void ***)&obj->unkA8 = D_80015054;
                obj->unk6A = 3;
                break;
            case 4:
            case 5:
                obj->tpage = 0x11;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 1:
            case 2:
                obj->tpage = 0xE;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            }
            break;
        case 3:
            switch ((s32)D_8009C452) {
            case 0:
            case 4:
                obj->tpage = 0xD;
                break;
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
                obj->tpage = 5;
                break;
            }
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 4:
            obj->tpage = 0x10;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 5:
            switch ((s32)D_8009C452) {
            case 0:
            case 2:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_8001506C;
                obj->unk6A = 2;
                break;
            case 1:
            case 3:
                obj->tpage = 0xB;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            }
            break;
        case 6:
            obj->tpage = 0xF;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 8:
            switch ((s32)D_8009C452) {
            case 0:
            case 2:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_8001506C;
                obj->unk6A = 2;
                break;
            case 1:
            case 3:
                obj->tpage = 0xE;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            }
            break;
        case 9:
            switch ((s32)D_8009C452) {
            case 0:
                obj->tpage = 0xC;
                *(void ***)&obj->unkA8 = D_80015040;
                break;
            case 1:
                obj->tpage = 0x12;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 2:
                obj->tpage = 0x11;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 3:
                obj->tpage = 0xB;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 4:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 5:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            }
            break;
        case 10:
            switch ((s32)D_8009C452) {
            case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
                obj->tpage = 7;
                break;
            case 8:
                obj->tpage = 0xC;
                break;
            }
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 11:
            obj->tpage = 0xD;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 13:
            obj->tpage = 0xD;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 14:
            obj->tpage = 0xA;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 16:
            switch ((s32)D_8009C452) {
            case 4: case 5: case 6:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            }
            break;
        case 17:
            obj->tpage = 0xB;
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 18:
            switch ((s32)D_8009C452) {
            case 1:
                obj->tpage = 0xA;
                break;
            case 2:
                obj->tpage = 9;
                break;
            }
            *(void ***)&obj->unkA8 = D_80015028;
            break;
        case 19:
            switch ((s32)D_8009C452) {
            case 0:
                obj->tpage = 0xF;
                *(void ***)&obj->unkA8 = D_8001506C;
                obj->unk6A = 1;
                break;
            case 1:
                obj->tpage = 0xE;
                *(void ***)&obj->unkA8 = D_80015028;
                break;
            case 2:
                obj->tpage = 0x12;
                *(void ***)&obj->unkA8 = D_80015054;
                obj->unk6A = 2;
                break;
            }
            break;
        }
        obj->category |= 0x80;
        obj->state++;
        f = pl->obj.priority;
        obj->drawType = DRAW_SPRITE_ROTATED;
        obj->animFrame = 0;
        obj->rotX = 0;
        obj->rotY = 0;
        obj->rotZ = 0;
        setHitbox(obj, 0x10, 0x10, 0x20, 0x20);
        obj->drawFlags = 0x81;
        obj->priority = f + 1;
        obj->clut = GetClut(0x80, 0x1F9);
        obj->spriteBank = SPR_DATA[15];
        obj->unkAC = 3;
        obj->anim = (*(void ***)&obj->unkA8)[3];
        readAnimFrameCount(obj);
        if (obj->id == 1) {
            obj->x.p.whole = pl->obj.x.p.whole;
            obj->y.p.whole = pl->obj.y.p.whole;
            obj->z.p.whole = pl->obj.z.p.whole;
        }
        if (*(s32 *)&GAME == 0x1000D) {
            obj->state = 4;
        }
        break;
    case 1:
        cullAndQueueDraw(obj);
        if (obj->id == 0) {
            tickAnimation(obj);
            break;
        }
        switch (obj->unk6A) {
        case 0:
            switch (D_8009CAE9) {
            case 0:
                func_80057C74(obj);
                break;
            case 1:
                func_800580BC(obj);
                break;
            }
            break;
        case 1:
        case 2:
        case 3:
            switch (D_8009CAE9) {
            case 0:
                func_80058464(obj);
                break;
            case 1:
                func_80058960(obj);
                break;
            }
            break;
        }
        break;
    case 2:
    case 3:
        freeActorObject(obj);
        break;
    case 4:
        func_80115E54(obj);
        break;
    }
}
#endif
