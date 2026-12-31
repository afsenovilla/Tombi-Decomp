// FUNC 80134c00 744 X001
// MATCHING 80134c00 744
// VERSION SLPS_01144 x01 801334D4 704
#if defined(VERSION_SLPS_01144)
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xd2 - 0xc0];
    short wd2;
} P;

extern short COS_TABLE[], NEG_SIN_TABLE[];
extern int Rand(void);
extern int ObjCullRegister(TObj *);
extern int isObjectInView(P *);
extern int cullObjectToDrawListMargin(P *, int);
extern void freeObjectLayer2(P *);
extern void initSegmentedCrawler(P *);
extern void segmentedCrawlerMove(P *);
extern void segmentedCrawlerFollowParent(P *);
extern void stepSegmentedCrawlerHurt(P *);

/* Handler of a segment of the crawler: movement, hits and defeat. */
void func_801334D4(P *o)
{
    switch (o->t.b04) {
    case 0:
        switch (o->t.step) {
        case 0:
            if (GV2.bc3 & 1) {
                o->t.b04 = 3;
                break;
            }
            initSegmentedCrawler(o);
            break;
        case 1:
            if (!isObjectInView(o)) {
                o->t.step = 0;
                o->t.b04++;
            }
            break;
        }
        break;
    case 1:
        if (GVARS.b42) {
            ObjCullRegister(&o->t);
            break;
        }
        ObjCullRegister(&o->t);
        if (o->t.b0c == 0) {
            if (o->t.b9e == 0) {
                switch (o->t.subtype) {
                case 0:
                case 1:
                    segmentedCrawlerMove(o);
                    break;
                case 2:
                    segmentedCrawlerMove(o);
                    break;
                case 3:
                    segmentedCrawlerMove(o);
                    break;
                }
                if ((unsigned)(o->t.d88 - 0x40) < 0x80) o->t.animFrame = 1;
                else o->t.animFrame = 0;
            } else if (o->t.b9f == 0) {
                o->wd2 = o->t.h->p.whole;
                o->t.b9f = 0xf;
            } else {
                o->t.h->p.whole = (short)(o->wd2 - 2) + (Rand() & 3);
                if (--o->t.b9f == 0) {
                    o->t.b9e = 0;
                    o->t.h->p.whole = o->wd2;
                }
            }
        } else {
            segmentedCrawlerFollowParent(o);
            o->t.h->raw = ((TObj *)o->t.d90)->h->raw;
            o->t.d->raw = ((TObj *)o->t.d90)->d->raw;
            o->t.y.raw = ((TObj *)o->t.d90)->y.raw;
            o->t.h->raw -= COS_TABLE[*(unsigned char *)&o->t.d84] << 8;
            o->t.y.raw -= NEG_SIN_TABLE[*(unsigned char *)&o->t.d84] << 8;
        }
        o->t.b69 = 0;
        break;
    case 2:
        stepSegmentedCrawlerHurt(o);
        o->t.b69 = 0;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#else
#include "gv2.h"
#include "gvars.h"
#include "TOBJ.H"
typedef struct {
    TObj t;
    char pad[0xd2 - 0xc0];
    short wd2;
} P;

extern short COS_TABLE[], NEG_SIN_TABLE[];
extern int Rand(void);
extern int ObjCullRegister(TObj *);
extern int isObjectInView(P *);
extern int cullObjectToDrawListMargin(P *, int);
extern void freeObjectLayer2(P *);
extern void initSegmentedCrawler(P *);
extern void segmentedCrawlerMove(P *);
extern void segmentedCrawlerFollowParent(P *);
extern void stepSegmentedCrawlerHurt(P *);

/* Handler of a segment of the crawler: movement, hits and defeat. */
void updateSegmentedCrawler(P *o)
{
    switch (o->t.b04) {
    case 0:
        switch (o->t.step) {
        case 0:
            if (GV2.bc3 & 1) {
                o->t.b04 = 3;
                break;
            }
            initSegmentedCrawler(o);
            break;
        case 1:
            if (!isObjectInView(o)) {
                o->t.step = 0;
                o->t.b04++;
            }
            break;
        }
        break;
    case 1:
        if (GVARS.b42) {
            ObjCullRegister(&o->t);
            break;
        }
        if (o->t.b0c == 0) {
            if (o->t.b9e == 0) {
                switch (o->t.subtype) {
                case 0:
                case 1:
                    segmentedCrawlerMove(o);
                    break;
                case 2:
                    segmentedCrawlerMove(o);
                    break;
                case 3:
                    segmentedCrawlerMove(o);
                    break;
                }
                if ((unsigned)(o->t.d88 - 0x40) < 0x80) o->t.animFrame = 1;
                else o->t.animFrame = 0;
            } else if (o->t.b9f == 0) {
                o->wd2 = o->t.h->p.whole;
                o->t.b9f = 0xf;
            } else {
                o->t.h->p.whole = (short)(o->wd2 - 2) + (Rand() & 3);
                if (--o->t.b9f == 0) {
                    o->t.b9e = 0;
                    o->t.h->p.whole = o->wd2;
                }
            }
        } else {
            segmentedCrawlerFollowParent(o);
            o->t.h->raw = ((TObj *)o->t.d90)->h->raw;
            o->t.d->raw = ((TObj *)o->t.d90)->d->raw;
            o->t.y.raw = ((TObj *)o->t.d90)->y.raw;
            o->t.h->raw -= COS_TABLE[*(unsigned char *)&o->t.d84] << 8;
            o->t.y.raw -= NEG_SIN_TABLE[*(unsigned char *)&o->t.d84] << 8;
        }
        o->t.b69 = 0;
        if (!cullObjectToDrawListMargin(o, 0xa0)) {
            if (o->t.y.p.whole >= -0x190) o->t.y.p.whole = -0x190;
        }
        break;
    case 2:
        stepSegmentedCrawlerHurt(o);
        o->t.b69 = 0;
        break;
    case 3:
        freeObjectLayer2(o);
        break;
    }
}
#endif
