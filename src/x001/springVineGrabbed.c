// FUNC 8011a85c 1696 X001
// MATCHING 8011a85c 1696
#include "player.h"
#include "TOBJ.H"
#include "gamestate.h"

extern short COS_TABLE[];
extern char D_8013C474[];
extern void playSFX(int);
extern int springVineSwayStep(TObj *o);
extern void spawnSpringVineLeafBurst(int x, int y, int z);
extern TObj *spawnForestDwarfAt(short k, short d, short n, short x, short y, short z);
extern TObj *spawnLayer2ObjectUnlessFlagged(void *);

#define BURST() \
    spawnSpringVineLeafBurst(o->h->p.whole, o->y.p.whole, o->d->p.whole); \
    o->b6b = 1; \
    if (((unsigned short*)&GAME.selectedSection)[0] == 0) playSFX(0x44); else playSFX(0x49);

/* The spring vine with the player on it: stretches, springs back and swings. */
void springVineGrabbed(TObj *o)
{

    switch (o->state) {
    case 0:
        o->y.raw = o->d34;
        o->h->raw = o->d30;
        o->w74 = 0;
        o->velH = 0;
        o->velV = 0;
        o->velX = 0;
        o->velY = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->velV = 0x340;
        if (*(short *)((char *)o + 0x74) == 0) {
            o->d84 = 0;
            o->y.raw = o->d34;
            if (((short*)&PLAYER.obj.velX)[0] == 0) {
                o->animFrame = 4;
            } else {
                if ((o->animFrame >> 1) & 1) {
                    o->w74 = 0x200;
                    o->velH = 0x200;
                    o->velX = -0x10;
                } else {
                    o->w74 = -0x200;
                    o->velH = -0x200;
                    o->velX = 0x10;
                }
                o->ba6 = 0x20;
                o->timer = 2;
            }
        }
        o->state++;
        o->b6b = 0;
        if (((unsigned short*)&GAME.selectedSection)[0] == 0) playSFX(0x42);
        else playSFX(0x47);
        break;
    case 1:
        if (!o->b6a) goto next;
        if ((o->animFrame >> 1) != 2 && springVineSwayStep(o)) o->animFrame = 4;
        {
            unsigned char v = ((unsigned char *)&o->d88)[1];
            if (v > 0x80) o->y.raw += (COS_TABLE[v] * (o->velV - 0x100)) >> 4;
            else o->y.raw += (COS_TABLE[v] * o->velV) >> 4;
            o->d88 += 0x280;
            v = (unsigned)o->d88 >> 8;
            if (v == 0) {
                o->y.raw = o->d34;
                if (((unsigned short*)&GAME.selectedSection)[0] == 0) playSFX(0x43);
                else playSFX(0x48);
            }
        }
        break;
    case 2:
        {TObj *e = (TObj *)o->d94;
        o->d88 = 0;
        o->velV = ((o->d34 - e->y.raw) / 15) >> 8;
        o->velX = ((o->d30 - o->h->raw) >> 8) / 64;
        o->w74 = 0;
        o->active = 2;
        o->state++;
        break;}
    case 3:
        o->y.raw -= (COS_TABLE[((unsigned char *)&o->d88)[1]] * o->velV) >> 4;
        if (o->b6a) o->y.raw -= (COS_TABLE[((unsigned char *)&o->d88)[1]] * o->velV) >> 4;
        o->h->raw += o->velX << 8;
        o->d88 += 0x200;
        if (o->w76 < ((o->d88 >> 8) & 0xff)) {
            switch (o->b0c) {
            case 0:
                break;
            case 1:
                if (o->w98 == 0) {
                    TObj *e = spawnLayer2ObjectUnlessFlagged(D_8013C474);
                    if (!e) {
                        o->w98 = 1;
                        break;
                    }
                    e->active = 5;
                    e->b0f = 3;
                    e->animFrame = 0;
                    e->h->raw = o->h->raw;
                    e->y.raw = o->y.raw;
                    e->d->raw = o->d->raw;
                    o->w98 = 1;
                    BURST();
                }
                break;
            case 3:
            case 4:
                if (o->w98 == 0) {
                    o->d90 = (int)spawnForestDwarfAt(0, 0, o->b0c, o->a.p.whole, o->y.p.whole, o->b.p.whole);
                    o->w98 = 1;
                    if (o->d90) {
                        BURST();
                    }
                }
                break;
            }
        }
        if ((short)((unsigned char *)&o->d88)[1] >= 0x41) {
            if (!o->b6b) {
                BURST();
            }
            o->active = 1;
            o->velH = 0;
            o->velX = 0;
            o->w74 = 0;
            o->d84 = 0;
            o->h->raw = o->d30;
            if (o->y.raw >= o->d34) {
                o->state++;
                o->y.raw = o->d34;
                o->h->raw = o->d30;
                o->velH = 0;
                o->velV = 0;
                o->velX = 0;
                o->velY = 0;
                o->d84 = 0;
                o->d88 = 0;
                o->w74 = 0;
                o->velV = 0x200;
            }
        }
        break;
    case 4:
        o->d88 += 0x400;
        {
            int v = o->d88 >> 8;
            if (v & 0x80) {
            next:
                o->state++;
                break;
            }
            o->y.raw -= (COS_TABLE[v & 0xff] * o->velV) >> 4;
        }
        if (o->b69) o->b69 = 0;
        if (o->b6a) o->state = 0;
        break;
    case 5:
        o->y.raw = o->d34;
        o->h->raw = o->d30;
        o->velH = 0;
        o->velV = 0;
        o->velX = 0;
        o->velY = 0;
        o->d84 = 0;
        o->d88 = 0;
        o->w74 = 0;
        o->step = 0;
        o->state = 0;
        o->b68 = 0;
        break;
    }
}
