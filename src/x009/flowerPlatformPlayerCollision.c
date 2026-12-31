// FUNC 8012047c 1096 X009
// MATCHING 8012047c 1096
typedef struct { unsigned short frac, whole; } UF;
typedef struct O {
    unsigned char active, visible, type, subtype;
    char p04[0x16 - 4];
    unsigned short y;
    char p18[0x40 - 0x18];
    UF *h, *d;
    char p48[0x6c - 0x48];
    unsigned short box0;
    short box1;
    unsigned short box2;
    short box3;
    char p74[0x7c - 0x74];
    short velX, velY, velH;
    char p82[0x9c - 0x82];
    unsigned char b9c, b9d, b9e;
    char p9f[0xa6 - 0x9f];
    unsigned char ba6;
    char pa7[0xaa - 0xa7];
    unsigned char baa;
} O;

extern short LIST_COUNTER;
extern short columnPushOutOfWall(O *, short, short, int, unsigned char);
extern short columnProbeA(O *, short, short, unsigned char);
extern short tileCollideColumnAtX(O *, short, short, int);
extern void applyCollisionTileResponse(O *);

/* Collision of the player with a flower platform, on which they can stand. */
void flowerPlatformPlayerCollision(O *o, O *e)
{
    unsigned short a, b, d;
    int l, r, t;
    short f;
    short c;
    int x1, x2, d2;

    if (o->b9e) return;
    a = o->d->whole - e->d->whole + 0x2d;
    if ((unsigned short)a >= 0x5b) return;
    b = o->h->whole - e->h->whole + (o->box0 + e->box0);
    if ((unsigned short)b >= e->box1 + o->box1) return;
    d = o->y - e->y + (e->box2 + o->box2);
    if ((unsigned short)d >= e->box3 + o->box3) return;
    if (o->b9c) {
        if (o->velX >= 0) { l = 8; r = -8; } else { l = -8; r = 8; }
    } else {
        if (o->velH >= 0) { l = 8; r = -8; } else { l = -8; r = 8; }
    }
    x1 = o->h->whole + l - (t = e->h->whole - e->box0);
    a = x1;
    x2 = o->h->whole + r - t;
    f = (unsigned short)a < e->box1;
    b = x2;
    if ((unsigned short)b < e->box1) f |= 2;
    d2 = o->y - (e->y + ((unsigned short)e->box3 - e->box2));
    d = d2;
    c = o->baa == 0;
    switch (f) {
    case 0:
        return;
    case 1:
        if (c && columnPushOutOfWall(o, x1, d2 + 8, 0, e->subtype)) o->ba6 = 2;
        {
            short sx = a;
            if (columnProbeA(o, sx, d - 0xc, e->subtype)) goto hit;
            if (!tileCollideColumnAtX(o, sx, d + o->box2, e->subtype)) return;
            goto hit2;
        }
    case 2:
        if (c && columnPushOutOfWall(o, x2, d2 + 8, 1, e->subtype)) o->ba6 = 3;
        {
            short sx = b;
            if (columnProbeA(o, sx, d - 0xc, e->subtype)) goto hit;
            if (!tileCollideColumnAtX(o, sx, d + o->box2, e->subtype)) return;
            goto hit2;
        }
    case 3:
        {
            short sx, sy;
            if (c) {
                sy = d2 + 8;
                if (columnPushOutOfWall(o, x1, sy, 0, e->subtype)) o->ba6 = 2;
                else if (columnPushOutOfWall(o, x2, sy, 1, e->subtype)) o->ba6 = 3;
            }
            sx = a;
            sy = d - 0xc;
            if (columnProbeA(o, sx, sy, e->subtype) || columnProbeA(o, sx, sy, e->subtype)) {
            hit:
                if (o->velY < 0) o->velY = 0;
                LIST_COUNTER = 0;
                return;
            }
            if (tileCollideColumnAtX(o, sx, d + o->box2, e->subtype)) goto hit2;
            if (tileCollideColumnAtX(o, b, d + o->box2, e->subtype)) goto hit2;
        }
        return;
    default:
        return;
    }
hit2:
    applyCollisionTileResponse(o);
    o->h->whole += e->velX;
    LIST_COUNTER = 0;
    o->velY = 0;
}
