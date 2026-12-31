// FUNC 801334dc 1352 X001
// MATCHING 801334dc 1352
#include "TOBJ.H"

extern short COS_TABLE[], NEG_SIN_TABLE[];
extern char D_8013F604[];
extern char D_8013F918[];
extern char D_8013F904[];
extern char D_8013F8F0[];
extern char D_8013F800[];
extern char D_8013F814[];
extern char D_8013F828[];
extern char D_8013F83C[];
static void *D_8013F034[12] = {   /* SEGMENTED_CRAWLER_ANIMS */
    D_8013F604, D_8013F918, D_8013F904, D_8013F8F0,
    D_8013F8F0, D_8013F904, D_8013F918, D_8013F604,
    D_8013F800, D_8013F814, D_8013F828, D_8013F83C,
};
static void *D_8013F064[4] = {
    D_8013F83C, D_8013F828, D_8013F814, D_8013F800,
};
extern void AnimLoadDuration(TObj *);
extern void segmentedCrawlerWiggle(TObj *);

#define MOVE() \
    o->h->raw += (COS_TABLE[*(unsigned char *)&o->d88] * o->velH) >> 4; \
    o->y.raw += (NEG_SIN_TABLE[*(unsigned char *)&o->d88] * o->velH) >> 4; \
    o->wac = ((o->d88 + 8) & 0xff) >> 4; \
    o->anim = D_8013F034[o->wac];

/* The segmented crawler moves to and fro, second way. */
void segmentedCrawlerWander(TObj *o)
{
    TObj *p;

    switch (o->state) {
    case 0:
        o->active = 1;
        o->w7a = 0x10;
        o->w74 = 0x20;
        o->d84 = 0xc0;
        o->d88 = 0xc0;
        o->timer = 0x3c;
        o->velH = 0x100;
        o->substep = 0;
        o->d8c = 0;
        o->wac = 0xc;
        o->state++;
        o->anim = D_8013F064[0];
        AnimLoadDuration(o);
        for (p = (TObj *)o->d94; p; p = (TObj *)p->d94) {
            p->d84 = 0xc0;
            p->timer = 0x10;
            p->active = 1;
        }
        break;
    case 1:
        segmentedCrawlerWiggle(o);
        MOVE();
        break;
    case 2:
        o->d30 = 0;
        o->state++;
    case 3:
        switch (o->substep) {
        case 0:
            {
                unsigned char v = o->d30 - o->d88;
                if (v == 0) o->substep = 3;
                else if (v < 0x80) o->substep++;
                else o->substep = 2;
            }
            break;
        case 1:
            o->d88 = (o->d88 + 1) & 0xff;
            if (o->d88 == o->d30) o->substep = 3;
            break;
        case 2:
            o->d88 = (o->d88 - 1) & 0xff;
            if (o->d88 == o->d30) o->substep = 3;
            break;
        case 3:
            o->state++;
            o->substep = 0;
            break;
        }
        o->d84 = o->d88;
        MOVE();
        break;
    case 4:
        o->timer = -0x1000;
        o->state++;
    case 5:
        segmentedCrawlerWiggle(o);
        MOVE();
        if (o->h->p.whole >= 0x551) {
            o->state++;
            o->substep = 0;
        }
        break;
    case 6:
        o->d30 = 0x80;
        o->state++;
    case 7:
        switch (o->substep) {
        case 0:
            if (o->d30 == o->d88) o->substep = 2;
            else o->substep++;
            break;
        case 1:
            o->d88 = (o->d88 - 1) & 0xff;
            if (o->d88 == o->d30) o->substep = 2;
            break;
        case 2:
            o->state++;
            o->substep = 0;
            break;
        }
        o->d84 = o->d88;
        MOVE();
        break;
    case 8:
        o->d30 = 0x80;
        o->state++;
    case 9:
        switch (o->substep) {
        case 0:
            if (o->d30 == o->d88) o->substep = 2;
            else o->substep++;
            break;
        case 1:
            o->d88 = (o->d88 + 1) & 0xff;
            if (o->d88 == o->d30) o->substep = 2;
            break;
        case 2:
            o->state++;
            o->substep = 0;
            break;
        }
        o->d84 = o->d88;
        MOVE();
        break;
    case 10:
        o->timer = -0x1000;
        o->state++;
    case 11:
        segmentedCrawlerWiggle(o);
        MOVE();
        if (o->h->p.whole < 0x118) {
            o->state++;
            o->substep = 0;
        }
        break;
    case 12:
        o->d30 = 0;
        o->state++;
    case 13:
        switch (o->substep) {
        case 0:
            if (o->d30 == o->d88) o->substep = 2;
            else o->substep++;
            break;
        case 1:
            o->d88 = (o->d88 - 1) & 0xff;
            if (o->d88 == o->d30) o->substep = 2;
            break;
        case 2:
            o->state++;
            o->substep = 0;
            break;
        }
        o->d84 = o->d88;
        MOVE();
        break;
    }
}
