// FUNC 800ed258 1272 X000
// MATCHING 800ed258 1272
// probably: updateVillagerNpc step table D_80114C58[1]: the villager's walk along the per-subtype path PUMP_ROCK_SQUASH_SHAPES[b0c] (velY 0x4B0, 24-item counter event)
// VERSION SLPM_80165 x00 800EA564 1212
// VERSION SLPS_01144 x00 800ED484 1260
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 800ED258 (pumpRockSquash.c): no pause check, no 24-item counter event.
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[2];
    unsigned char b0a, b0b, b0c, b0d, b0e, b0f;
    short ax, aw, yx, yw, bx, bw;
    char p1c[4];
    short timer, w22;
    char p24[0x30 - 0x24];
    int d30;
    char p34[0x68 - 0x34];
    unsigned char b68, b69, b6a, b6b;
    short box0, box1, box2, box3;
    char p74[0x7e - 0x74];
    short velY, velH, velV;
    char p84[0xa0 - 0x84];
    int da0;
    char pa4[3];
    unsigned char ba7;
    int da8;
    short wac;
    char pae[0xb4 - 0xae];
    int db4;
    int db8;
    int dbc;
    char pc0[0xcc - 0xc0];
    short wcc;
} S;
typedef struct { int d0; int b8; int bc; char p0c[0xc]; short wcc; } E;
extern unsigned char DAT_8009c93e;
extern unsigned char DAT_800a60d4;
extern short PLAYER_Y;
extern int DAT_8009c978;
extern int DAT_8009c97c;
extern int DAT_8009c978A[];
extern unsigned char DAT_8009d079;
extern int *PUMP_ROCK_SQUASH_SHAPES[];
extern char MODEL_PRIM_BUFFERS[];
extern void copyModelPrimGroups(int, int);
extern void subtractScaledVertices(int, int, int);
extern short playSFX(int);
extern void queueSfxKeyOff(int);
extern void spawnLayer3Object(int, int, int, int);
extern void setEventComplete(int, int);

/* Step 1 of a pump rock: goes down under the player's weight and springs back up, with its sounds. Notes each
 * rock pushed to the bottom; all of them complete event 0x3F "The Pump Rocks". */
void pumpRockSquash(S *o)
{
    E *e;
    int *p;
    short v, t, n;
    unsigned int k;
    unsigned short w;
    short r;
    unsigned char c;

    e = (E *)&o->db4;
    switch (o->state) {
    case 0:
        o->timer = 0;
        o->w22 = 0;
        o->velV = 0;
        o->velY = 0x4b0;
        p = PUMP_ROCK_SQUASH_SHAPES[o->b0c];
        p = (int *)(*p + ((int *)*(int *volatile *)p)[1]);
        e->bc = (int)p;
        e->b8 = (int)(MODEL_PRIM_BUFFERS + o->b0c * 0x1600);
        o->da8 = e->b8;
        copyModelPrimGroups(o->da0, e->b8);
        o->state = 1;
        o->b69 = 0;
        o->b0a = 0x12;
        break;
    case 1:
        if (o->visible == 0)
            goto set4;
        if (o->velV < 0x1000) {
            copyModelPrimGroups(o->da0, e->b8);
            r = o->velV;
            w = r;
            if (r < 0x1000) {
                e->wcc = w;
                if (o->timer == 0)
                    o->wac = playSFX(0x17);
            } else {
                e->wcc = 0x1000;
            }
            t = (e->wcc * 9 >> 10) - 0x36;
            if ((o->b69 & 1) && DAT_800a60d4 == 0)
                PLAYER_Y += t + o->box2;
            o->box2 = -t;
            o->box3 = -t;
            subtractScaledVertices(e->b8, e->bc, e->wcc);
            o->timer++;
            o->velV += o->velY / o->timer;
            if (o->subtype == 0 && *(short *)((char *)o + 0x20) == 4)
                spawnLayer3Object(6, o->aw, (short)(o->yw - 10), o->bw);
        } else {
            o->state = 2;
            o->b6b = 0;
            if (o->b0e != 1 && (o->b69 & 1)) {
                k = o->subtype;
                o->b0e = 1;
                o->b0d = 0x20;
                if (k < 0x20)
                    DAT_8009c978A[0] |= 1 << k;
                else
                    DAT_8009c978A[1] |= 1 << (k - 0x20);
            }
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->d30 = o->timer;
            queueSfxKeyOff(o->wac);
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        break;
    case 2:
        if (o->b6b < 5) {
            o->b6b++;
            break;
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        o->b6b = 0;
        break;
    case 3:
        if (o->visible == 0) {
        set4:
            o->state = 4;
            break;
        }
        copyModelPrimGroups(o->da0, e->b8);
        v = o->velV;
        if (o->velV < 0)
            v = 0;
        e->wcc = v;
        t = (v * 9 >> 10) - 0x36;
        o->box2 = -t;
        o->box3 = -t;
        subtractScaledVertices(e->b8, e->bc, e->wcc);
        if (o->velV > 0) {
            o->w22++;
            if (o->timer > 2)
                n = o->timer - 2;
            else
                n = 0;
            o->velV -= o->velY / (o->w22 + 1);
            o->timer = n;
        } else {
            o->state = 4;
        }
        if (o->b69 != 0) {
            o->state = 1;
            o->b69 = 0;
            queueSfxKeyOff(o->wac);
        }
        break;
    case 4:
        o->box2 = 0x36;
        o->box3 = 0x36;
        o->step = 0;
        o->state = 0;
        o->b68 = 0;
        o->b0a = o->ba7;
        break;
    }
}
#elif defined(VERSION_SLPS_01144)
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[2];
    unsigned char b0a, b0b, b0c, b0d, b0e, b0f;
    short ax, aw, yx, yw, bx, bw;
    char p1c[4];
    short timer, w22;
    char p24[0x30 - 0x24];
    int d30;
    char p34[0x68 - 0x34];
    unsigned char b68, b69, b6a, b6b;
    short box0, box1, box2, box3;
    char p74[0x7e - 0x74];
    short velY, velH, velV;
    char p84[0xa0 - 0x84];
    int da0;
    char pa4[3];
    unsigned char ba7;
    int da8;
    short wac;
    char pae[0xb4 - 0xae];
    int db4;
    int db8;
    int dbc;
    char pc0[0xcc - 0xc0];
    short wcc;
} S;
typedef struct { int d0; int b8; int bc; char p0c[0xc]; short wcc; } E;
extern unsigned char DAT_8009c93e;
extern unsigned char DAT_800a60d4;
extern short PLAYER_Y;
extern int DAT_8009c978;
extern int DAT_8009c97c;
extern int DAT_8009c978A[];
extern unsigned char DAT_8009d079;
extern int *PUMP_ROCK_SQUASH_SHAPES[];
extern char MODEL_PRIM_BUFFERS[];
extern void copyModelPrimGroups(int, int);
extern void subtractScaledVertices(int, int, int);
extern short playSFX(int);
extern void queueSfxKeyOff(int);
extern void spawnLayer3Object(int, int, int, int);
extern void setEventComplete(int, int);

/* Step 1 of a pump rock: goes down under the player's weight and springs back up, with its sounds. Notes each
 * rock pushed to the bottom; all of them complete event 0x3F "The Pump Rocks". */
void func_800ED484(S *o)
{
    E *e;
    int *p;
    short v, t, n;
    unsigned int k;
    unsigned short w;
    short r;
    unsigned char c;

    e = (E *)&o->db4;
    switch (o->state) {
    case 0:
        o->timer = 0;
        o->w22 = 0;
        o->velV = 0;
        o->velY = 0x4b0;
        p = PUMP_ROCK_SQUASH_SHAPES[o->b0c];
        p = (int *)(*p + ((int *)*(int *volatile *)p)[1]);
        e->bc = (int)p;
        e->b8 = (int)(MODEL_PRIM_BUFFERS + o->b0c * 0x1600);
        o->da8 = e->b8;
        copyModelPrimGroups(o->da0, e->b8);
        o->state = 1;
        o->b69 = 0;
        o->b0a = 0x12;
        break;
    case 1:
        if (o->visible == 0)
            goto set4;
        if (o->velV < 0x1000) {
            copyModelPrimGroups(o->da0, e->b8);
            r = o->velV;
            w = r;
            if (r < 0x1000) {
                e->wcc = w;
                if (o->timer == 0)
                    o->wac = playSFX(0x17);
            } else {
                e->wcc = 0x1000;
            }
            t = (e->wcc * 9 >> 10) - 0x36;
            if ((o->b69 & 1) && DAT_800a60d4 == 0)
                PLAYER_Y += t + o->box2;
            o->box2 = -t;
            o->box3 = -t;
            subtractScaledVertices(e->b8, e->bc, e->wcc);
            o->timer++;
            o->velV += o->velY / o->timer;
            if (o->subtype == 0 && *(short *)((char *)o + 0x20) == 4)
                spawnLayer3Object(6, o->aw, (short)(o->yw - 10), o->bw);
        } else {
            o->state = 2;
            o->b6b = 0;
            if (o->b0e != 1 && (o->b69 & 1)) {
                k = o->subtype;
                o->b0e = 1;
                o->b0d = 0x20;
                if (k < 0x20)
                    DAT_8009c978A[0] |= 1 << k;
                else
                    DAT_8009c978A[1] |= 1 << (k - 0x20);
                c = *(volatile unsigned char *)&DAT_8009d079 + 1;
                *(volatile unsigned char *)&DAT_8009d079 = c;
                if (c == 0x18)
                    setEventComplete(0x3f, 0);
            }
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->d30 = o->timer;
            queueSfxKeyOff(o->wac);
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        break;
    case 2:
        if (o->b6b < 5) {
            o->b6b++;
            break;
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        o->b6b = 0;
        break;
    case 3:
        if (o->visible == 0) {
        set4:
            o->state = 4;
            break;
        }
        copyModelPrimGroups(o->da0, e->b8);
        v = o->velV;
        if (o->velV < 0)
            v = 0;
        e->wcc = v;
        t = (v * 9 >> 10) - 0x36;
        o->box2 = -t;
        o->box3 = -t;
        subtractScaledVertices(e->b8, e->bc, e->wcc);
        if (o->velV > 0) {
            o->w22++;
            if (o->timer > 2)
                n = o->timer - 2;
            else
                n = 0;
            o->velV -= o->velY / (o->w22 + 1);
            o->timer = n;
        } else {
            o->state = 4;
        }
        if (o->b69 != 0) {
            o->state = 1;
            o->b69 = 0;
            queueSfxKeyOff(o->wac);
        }
        break;
    case 4:
        o->box2 = 0x36;
        o->box3 = 0x36;
        o->step = 0;
        o->state = 0;
        o->b68 = 0;
        o->b0a = o->ba7;
        break;
    }
}
#else
typedef struct {
    unsigned char active, visible, type, subtype, b04, step, state, substep;
    char p08[2];
    unsigned char b0a, b0b, b0c, b0d, b0e, b0f;
    short ax, aw, yx, yw, bx, bw;
    char p1c[4];
    short timer, w22;
    char p24[0x30 - 0x24];
    int d30;
    char p34[0x68 - 0x34];
    unsigned char b68, b69, b6a, b6b;
    short box0, box1, box2, box3;
    char p74[0x7e - 0x74];
    short velY, velH, velV;
    char p84[0xa0 - 0x84];
    int da0;
    char pa4[3];
    unsigned char ba7;
    int da8;
    short wac;
    char pae[0xb4 - 0xae];
    int db4;
    int db8;
    int dbc;
    char pc0[0xcc - 0xc0];
    short wcc;
} S;
typedef struct { int d0; int b8; int bc; char p0c[0xc]; short wcc; } E;
extern unsigned char DAT_8009c93e;
extern unsigned char DAT_800a60d4;
extern short PLAYER_Y;
extern int DAT_8009c978;
extern int DAT_8009c97c;
extern int DAT_8009c978A[];
extern unsigned char DAT_8009d079;
extern int *PUMP_ROCK_SQUASH_SHAPES[];
extern char MODEL_PRIM_BUFFERS[];
extern void copyModelPrimGroups(int, int);
extern void subtractScaledVertices(int, int, int);
extern short playSFX(int);
extern void queueSfxKeyOff(int);
extern void spawnLayer3Object(int, int, int, int);
extern void setEventComplete(int, int);

/* Step 1 of a pump rock: goes down under the player's weight and springs back up, with its sounds. Notes each
 * rock pushed to the bottom; all of them complete event 0x3F "The Pump Rocks". */
void pumpRockSquash(S *o)
{
    E *e;
    int *p;
    short v, t, n;
    unsigned int k;
    unsigned short w;
    short r;
    unsigned char c;

    if (DAT_8009c93e != 0)
        return;
    e = (E *)&o->db4;
    switch (o->state) {
    case 0:
        o->timer = 0;
        o->w22 = 0;
        o->velV = 0;
        o->velY = 0x4b0;
        p = PUMP_ROCK_SQUASH_SHAPES[o->b0c];
        p = (int *)(*p + ((int *)*(int *volatile *)p)[1]);
        e->bc = (int)p;
        e->b8 = (int)(MODEL_PRIM_BUFFERS + o->b0c * 0x1600);
        o->da8 = e->b8;
        copyModelPrimGroups(o->da0, e->b8);
        o->state = 1;
        o->b69 = 0;
        o->b0a = 0x12;
        break;
    case 1:
        if (o->visible == 0)
            goto set4;
        if (o->velV < 0x1000) {
            copyModelPrimGroups(o->da0, e->b8);
            r = o->velV;
            w = r;
            if (r < 0x1000) {
                e->wcc = w;
                if (o->timer == 0)
                    o->wac = playSFX(0x17);
            } else {
                e->wcc = 0x1000;
            }
            t = (e->wcc * 9 >> 10) - 0x36;
            if ((o->b69 & 1) && DAT_800a60d4 == 0)
                PLAYER_Y += t + o->box2;
            o->box2 = -t;
            o->box3 = -t;
            subtractScaledVertices(e->b8, e->bc, e->wcc);
            o->timer++;
            o->velV += o->velY / o->timer;
            if (o->subtype == 0 && *(short *)((char *)o + 0x20) == 4)
                spawnLayer3Object(6, o->aw, (short)(o->yw - 10), o->bw);
        } else {
            o->state = 2;
            o->b6b = 0;
            if (o->b0e != 1 && (o->b69 & 1)) {
                k = o->subtype;
                o->b0e = 1;
                o->b0d = 0x20;
                if (k < 0x20)
                    DAT_8009c978A[0] |= 1 << k;
                else
                    DAT_8009c978A[1] |= 1 << (k - 0x20);
                c = *(volatile unsigned char *)&DAT_8009d079 + 1;
                *(volatile unsigned char *)&DAT_8009d079 = c;
                if (c == 0x18)
                    setEventComplete(0x3f, 0);
            }
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->d30 = o->timer;
            queueSfxKeyOff(o->wac);
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        break;
    case 2:
        if (o->b6b < 5) {
            o->b6b++;
            break;
        }
        if (o->b69 == 0) {
            o->state = 3;
            o->w22 = 0;
            o->wac = playSFX(0x1b);
            break;
        }
        o->b69 = 0;
        o->b6b = 0;
        break;
    case 3:
        if (o->visible == 0) {
        set4:
            o->state = 4;
            break;
        }
        copyModelPrimGroups(o->da0, e->b8);
        v = o->velV;
        if (o->velV < 0)
            v = 0;
        e->wcc = v;
        t = (v * 9 >> 10) - 0x36;
        o->box2 = -t;
        o->box3 = -t;
        subtractScaledVertices(e->b8, e->bc, e->wcc);
        if (o->velV > 0) {
            o->w22++;
            if (o->timer > 2)
                n = o->timer - 2;
            else
                n = 0;
            o->velV -= o->velY / (o->w22 + 1);
            o->timer = n;
        } else {
            o->state = 4;
        }
        if (o->b69 != 0) {
            o->state = 1;
            o->b69 = 0;
            queueSfxKeyOff(o->wac);
        }
        break;
    case 4:
        o->box2 = 0x36;
        o->box3 = 0x36;
        o->step = 0;
        o->state = 0;
        o->b68 = 0;
        o->b0a = o->ba7;
        break;
    }
}
#endif
