// FUNC 800f0490 1740 X009
// MATCHING 800f0490 1740
// VERSION SCES_01331_R0 x00 800EFF64 1716
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version of PAL x009 800F0490 (playerInitMode.c): PAL C of src/x009/playerInitMode.c (playerInitMode, twin score 1.065), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
#include "TOBJ.H"
typedef struct {
    unsigned char b0;
    unsigned char _p1[3];
    unsigned char b4;
    unsigned char _p5[0xf];
    short w14;
    unsigned char _p16[0x12];
    unsigned short w28;
    unsigned short w2a;
    unsigned short w2c;
    unsigned short w2e;
} PL;
typedef struct {
    TObj t;
    unsigned char _pc0[9];
    unsigned char bc9;
    unsigned char _pca[0x24];
    unsigned short wee;
    unsigned short wf0;
    unsigned short wf2;
    unsigned short wf4;
    short wf6;
    PL pl;
} TObjX;
#define X(o) ((TObjX *)(o))
typedef struct { unsigned char c, f, a, b; } E;
typedef struct { unsigned short a, b; } T2;

extern int GetGraphType(void);
extern void loadCompressedTIM(int);
extern void AnimLoadDuration(TObj *);
extern void spawnPlayerPoolType12Object(void);
extern void spawnPlayerPoolType13Object(TObj *, int, int);
extern void spawnArea9OneShotEffect(void);
extern void playerSetSpawnTimerArea0Sec3(TObj *);
extern void FUN_801228bc(TObj *);
extern void FUN_801212a0(TObj *);
extern void FUN_8011dc4c(TObj *);
extern void FUN_8011d8c4(TObj *);
extern void playerInitAreaHook(TObj *);
extern PL *PLAYER_EXT;
extern unsigned char GAME_EQUIPPED_WEAPON[];
extern unsigned char DAT_8009cff8;
extern unsigned char DAT_8009d006[];
extern unsigned char DAT_8009cf06;
extern unsigned char GAME_EQUIPPED_PANTS;
extern unsigned char DAT_8009c990;
extern unsigned char DAT_800a60fa[];
extern T2 DAT_8007a024[];
extern unsigned short DAT_800a6040[];
extern unsigned short DAT_800a60fc[];
extern unsigned char GAME_PLAYER_HEALTH, DAT_8009c970b[];
extern int SPR_DATA[];
extern char PLAYER_IDLE_ANIM[];
extern unsigned char DAT_8009cef8;
extern unsigned short GAME;
extern unsigned int DAT_8009c960i;
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern signed char GAME_PLAYER_MODE;
extern char D_80114FC4[];
extern char D_80114FDC[];
extern char D_80114FF0[];
extern char D_80115008[];
extern char D_80115020[];
extern char D_80115070[];
extern char D_80115080[];
extern char D_801150A0[];
extern char D_801150B0[];
extern char D_801150CC[];
extern char D_801150F0[];
extern char D_80115108[];
extern char D_80115110[];
extern char D_80115130[];
extern char D_8011514C[];
extern char D_80115178[];
extern char D_80115184[];
static E **DAT_80115190[20] = {
    (E **)D_80114FC4, (E **)D_80114FDC, (E **)D_80114FF0, (E **)D_80115008,
    (E **)D_80115020, (E **)D_80115070, (E **)D_80115080, (E **)D_80114FDC,
    (E **)D_801150A0, (E **)D_801150B0, (E **)D_801150CC, (E **)D_801150F0,
    (E **)D_80115020, (E **)D_80115108, (E **)D_80115110, (E **)D_80115110,
    (E **)D_80115130, (E **)D_8011514C, (E **)D_80115178, (E **)D_80115184,
};
extern unsigned char GVARS_PLAYER_LANDED, DAT_8009c93aA[];
extern unsigned char DAT_8009ce41;

#define LOADP() p = (unsigned char *)DAT_80115190[GAME]; p = ((unsigned char **)p)[GAME_SELECTED_SECTION]; p += GAME_SELECTED_SPAWN_POINT * 4

/* First steps of the player object: loads the weapon graphics and the vitality, and chooses how the player
 * enters the room. */
void playerInitMode(TObj *o)
{
    PL *pl;
    unsigned char *p;
    short c;
    unsigned short t;
    Fix16 *d;
    int a;
    char pad[0xe0];

    PLAYER_EXT = &X(o)->pl;
    switch (o->step) {
    case 0:
        pl = PLAYER_EXT;
        pl->w14 = 0;
        o->w1e = 0;
        switch (GAME_EQUIPPED_WEAPON[0]) {
        case 8: a = 1; break;
        if (GetGraphType() != 1) GetGraphType();
        case 9: a = 2; break;
        case 7: a = 0; break;
        default: a = 0; break;
        }
        loadCompressedTIM(a);
        {
            PL *q = PLAYER_EXT;
            *(unsigned char *)q = 0;
            q->w28 = 0xffff;
            q->w2a = 0xffff;
            q->w2e = 0xffff;
        }
        PLAYER_EXT->b4 = 0;
        o->visible = 1;
        *(signed char *)&o->b0f = -8;
        o->b0a = 0;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b9d = 0;
        o->subtype = 0;
        DAT_8009cff8 = 0;
        if (DAT_8009d006[0]) o->subtype = 2;
        if (DAT_8009cf06) o->subtype = 1;
        else GAME_EQUIPPED_PANTS &= 3;
        DAT_800a60fa[0] = GAME_EQUIPPED_PANTS;
        DAT_800a6040[0] = DAT_8007a024[DAT_8009c990].a;
        DAT_800a60fc[0] = DAT_8007a024[GAME_EQUIPPED_PANTS].b;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = DAT_8009c970b[0];
        o->d3c = SPR_DATA[0];
        o->anim = PLAYER_IDLE_ANIM;
        AnimLoadDuration(o);
        o->step++;
        if (DAT_8009cef8) {
            X(o)->bc9 = 1;
            spawnPlayerPoolType12Object();
        }
        switch (GAME) {
        case 0: FUN_801228bc(o); break;
        case 1: case 7: FUN_801212a0(o); break;
        case 3: FUN_8011dc4c(o); break;
        case 4: case 12: FUN_8011d8c4(o); break;
        case 9: playerInitAreaHook(o); break;
        }
        switch (GAME_PLAYER_MODE) {
        case 3:
            LOADP();
            { unsigned char t3 = p[2];
            o->b04 = 5;
            o->step = 4;
            o->state = 0;
            o->substep = 0;
            o->animFrame = t3; }
            break;
        case 4:
            LOADP();
            o->active = 1;
            { unsigned char t4 = p[2];
            o->b04 = 1;
            o->step = 99;
            o->state = 0;
            o->animFrame = t4; }
            break;
        }
        if (DAT_8009c960i == 0x2000e) {
            o->b04 = 1;
            o->state = 0;
            o->step = 0x3e;
            o->active = 1;
            o->animFrame = 0;
            o->w22 = 0;
            o->w56 = -2000;
            GVARS_PLAYER_LANDED = 1;
        }
        break;
    case 1:
        LOADP();
        c = *p; p += 2;
        o->animFrame = p[0];
        o->timer = p[1];
        if (c == 99) {
            o->b04 = 5;
            o->step = 12;
            o->state = 0;
            break;
        }
        if (c == 98) {
            if (DAT_8009ce41) break;
            o->b04 = 5;
            o->step = 4;
            o->state = 0;
            break;
        }
        if (o->animFrame & 0x80) spawnPlayerPoolType13Object(o, 0, 0);
        if (o->animFrame & 0x40) {
            o->w22 = 0x3c;
            if ((c & 0xff) == 7 || (c & 0xff) == 9) o->w22 = 1;
        }
        o->b04 = 5;
        o->animFrame &= 0xf;
        if (c == 2) {
            GVARS_PLAYER_LANDED = 1;
            o->active = 1;
        }
        o->step = c;
        o->state = 0;
        o->substep = 0;
        if (GAME == 0) playerSetSpawnTimerArea0Sec3(o);
        switch (o->step) {
        case 2:
            { unsigned short t2 = o->h->p.whole;
            X(o)->wf2 = o->y.p.whole;
            X(o)->wf6 = 0;
            o->active = 3;
            o->b04 = 0;
            o->w22 = 0x3c;
            o->step = 3;
            o->state = 0;
            o->substep = 0;
            X(o)->wee = t2; }
            DAT_8009c93aA[0] = 1;
            break;
        case 3:
            spawnArea9OneShotEffect();
            t = o->h->p.whole;
            X(o)->wf2 = o->y.p.whole;
            d = o->d;
            X(o)->wee = t;
            { int v = d->p.whole - 0x5a;
            o->active = 3;
            o->timer = 0x3c;
            o->w22 = 0x3c;
            o->b04 = 0;
            o->step = 4;
            o->state = 0;
            o->substep = 0;
            X(o)->wf6 = (v / 0x5a) * 0x5a; }
            break;
        }
        break;
    case 2:
        o->active = 3;
        LOADP();
        c = p[0];
        o->w22 = 0x3c;
        { unsigned char t5 = p[2];
        o->b04 = 1;
        o->state = 0;
        o->substep = 0;
        o->animFrame = t5 & 0xf; }
        o->step = c;
        GVARS_PLAYER_LANDED = 1;
        break;
    case 3:
        break;
    case 4:
        if (--o->timer <= 0) {
            o->b04 = 5;
            o->step = 2;
            o->state = 0;
            o->substep = 0;
        }
        break;
    }
}
#else
#include "TOBJ.H"
typedef struct {
    unsigned char b0;
    unsigned char _p1[3];
    unsigned char b4;
    unsigned char _p5[0xf];
    short w14;
    unsigned char _p16[0x12];
    unsigned short w28;
    unsigned short w2a;
    unsigned short w2c;
    unsigned short w2e;
} PL;
typedef struct {
    TObj t;
    unsigned char _pc0[9];
    unsigned char bc9;
    unsigned char _pca[0x24];
    unsigned short wee;
    unsigned short wf0;
    unsigned short wf2;
    unsigned short wf4;
    short wf6;
    PL pl;
} TObjX;
#define X(o) ((TObjX *)(o))
typedef struct { unsigned char c, f, a, b; } E;
typedef struct { unsigned short a, b; } T2;

extern int GetGraphType(void);
extern void loadCompressedTIM(int);
extern void AnimLoadDuration(TObj *);
extern void spawnPlayerPoolType12Object(void);
extern void spawnPlayerPoolType13Object(TObj *, int, int);
extern void spawnArea9OneShotEffect(void);
extern void playerSetSpawnTimerArea0Sec3(TObj *);
extern void FUN_801228bc(TObj *);
extern void FUN_801212a0(TObj *);
extern void FUN_8011dc4c(TObj *);
extern void FUN_8011d8c4(TObj *);
extern void playerInitAreaHook(TObj *);
extern PL *PLAYER_EXT;
extern unsigned char GAME_EQUIPPED_WEAPON[];
extern unsigned char DAT_8009cff8;
extern unsigned char DAT_8009d006[];
extern unsigned char DAT_8009cf06;
extern unsigned char GAME_EQUIPPED_PANTS;
extern unsigned char DAT_8009c990;
extern unsigned char DAT_800a60fa[];
extern T2 DAT_8007a024[];
extern unsigned short DAT_800a6040[];
extern unsigned short DAT_800a60fc[];
extern unsigned char GAME_PLAYER_HEALTH, DAT_8009c970b[];
extern int SPR_DATA[];
extern char PLAYER_IDLE_ANIM[];
extern unsigned char DAT_8009cef8;
extern unsigned short GAME;
extern unsigned int DAT_8009c960i;
extern unsigned short GAME_SELECTED_SECTION;
extern unsigned short GAME_SELECTED_SPAWN_POINT;
extern signed char GAME_PLAYER_MODE;
extern char D_80114FC4[];
extern char D_80114FDC[];
extern char D_80114FF0[];
extern char D_80115008[];
extern char D_80115020[];
extern char D_80115070[];
extern char D_80115080[];
extern char D_801150A0[];
extern char D_801150B0[];
extern char D_801150CC[];
extern char D_801150F0[];
extern char D_80115108[];
extern char D_80115110[];
extern char D_80115130[];
extern char D_8011514C[];
extern char D_80115178[];
extern char D_80115184[];
static E **DAT_80115190[20] = {
    (E **)D_80114FC4, (E **)D_80114FDC, (E **)D_80114FF0, (E **)D_80115008,
    (E **)D_80115020, (E **)D_80115070, (E **)D_80115080, (E **)D_80114FDC,
    (E **)D_801150A0, (E **)D_801150B0, (E **)D_801150CC, (E **)D_801150F0,
    (E **)D_80115020, (E **)D_80115108, (E **)D_80115110, (E **)D_80115110,
    (E **)D_80115130, (E **)D_8011514C, (E **)D_80115178, (E **)D_80115184,
};
extern unsigned char GVARS_PLAYER_LANDED, DAT_8009c93aA[];
extern unsigned char DAT_8009ce41;

#define LOADP() p = (unsigned char *)DAT_80115190[GAME]; p = ((unsigned char **)p)[GAME_SELECTED_SECTION]; p += GAME_SELECTED_SPAWN_POINT * 4

/* First steps of the player object: loads the weapon graphics and the vitality, and chooses how the player
 * enters the room. */
void playerInitMode(TObj *o)
{
    PL *pl;
    unsigned char *p;
    short c;
    unsigned short t;
    Fix16 *d;
    int a;
    char pad[0xe0];

    PLAYER_EXT = &X(o)->pl;
    switch (o->step) {
    case 0:
        pl = PLAYER_EXT;
        if (GetGraphType() != 1) GetGraphType();
        pl->w14 = 0;
        o->w1e = 0;
        switch (GAME_EQUIPPED_WEAPON[0]) {
        case 8: a = 1; break;
        case 9: a = 2; break;
        case 7: a = 0; break;
        default: a = 0; break;
        }
        loadCompressedTIM(a);
        {
            PL *q = PLAYER_EXT;
            *(unsigned char *)q = 0;
            q->w28 = 0xffff;
            q->w2a = 0xffff;
            q->w2e = 0xffff;
        }
        PLAYER_EXT->b4 = 0;
        o->visible = 1;
        *(signed char *)&o->b0f = -8;
        o->b0a = 0;
        o->ba5 = 0;
        o->wb0 = 0;
        o->velH = 0;
        o->velV = 0;
        o->wb2 = 0;
        o->b9d = 0;
        o->subtype = 0;
        DAT_8009cff8 = 0;
        if (DAT_8009d006[0]) o->subtype = 2;
        if (DAT_8009cf06) o->subtype = 1;
        else GAME_EQUIPPED_PANTS &= 3;
        DAT_800a60fa[0] = GAME_EQUIPPED_PANTS;
        DAT_800a6040[0] = DAT_8007a024[DAT_8009c990].a;
        DAT_800a60fc[0] = DAT_8007a024[GAME_EQUIPPED_PANTS].b;
        o->w9a = GAME_PLAYER_HEALTH;
        o->w98 = DAT_8009c970b[0];
        o->d3c = SPR_DATA[0];
        o->anim = PLAYER_IDLE_ANIM;
        AnimLoadDuration(o);
        o->step++;
        if (DAT_8009cef8) {
            X(o)->bc9 = 1;
            spawnPlayerPoolType12Object();
        }
        switch (GAME) {
        case 0: FUN_801228bc(o); break;
        case 1: case 7: FUN_801212a0(o); break;
        case 3: FUN_8011dc4c(o); break;
        case 4: case 12: FUN_8011d8c4(o); break;
        case 9: playerInitAreaHook(o); break;
        }
        switch (GAME_PLAYER_MODE) {
        case 3:
            LOADP();
            { unsigned char t3 = p[2];
            o->b04 = 5;
            o->step = 4;
            o->state = 0;
            o->substep = 0;
            o->animFrame = t3; }
            break;
        case 4:
            LOADP();
            o->active = 1;
            { unsigned char t4 = p[2];
            o->b04 = 1;
            o->step = 99;
            o->state = 0;
            o->animFrame = t4; }
            break;
        }
        if (DAT_8009c960i == 0x2000e) {
            o->b04 = 1;
            o->state = 0;
            o->step = 0x3e;
            o->active = 1;
            o->animFrame = 0;
            o->w22 = 0;
            o->w56 = -2000;
            GVARS_PLAYER_LANDED = 1;
        }
        break;
    case 1:
        LOADP();
        c = *p; p += 2;
        o->animFrame = p[0];
        o->timer = p[1];
        if (c == 99) {
            o->b04 = 5;
            o->step = 12;
            o->state = 0;
            break;
        }
        if (c == 98) {
            if (DAT_8009ce41) break;
            o->b04 = 5;
            o->step = 4;
            o->state = 0;
            break;
        }
        if (o->animFrame & 0x80) spawnPlayerPoolType13Object(o, 0, 0);
        if (o->animFrame & 0x40) {
            o->w22 = 0x3c;
            if ((c & 0xff) == 7 || (c & 0xff) == 9) o->w22 = 1;
        }
        o->b04 = 5;
        o->animFrame &= 0xf;
        if (c == 2) {
            GVARS_PLAYER_LANDED = 1;
            o->active = 1;
        }
        o->step = c;
        o->state = 0;
        o->substep = 0;
        if (GAME == 0) playerSetSpawnTimerArea0Sec3(o);
        switch (o->step) {
        case 2:
            { unsigned short t2 = o->h->p.whole;
            X(o)->wf2 = o->y.p.whole;
            X(o)->wf6 = 0;
            o->active = 3;
            o->b04 = 0;
            o->w22 = 0x3c;
            o->step = 3;
            o->state = 0;
            o->substep = 0;
            X(o)->wee = t2; }
            DAT_8009c93aA[0] = 1;
            break;
        case 3:
            spawnArea9OneShotEffect();
            t = o->h->p.whole;
            X(o)->wf2 = o->y.p.whole;
            d = o->d;
            X(o)->wee = t;
            { int v = d->p.whole - 0x5a;
            o->active = 3;
            o->timer = 0x3c;
            o->w22 = 0x3c;
            o->b04 = 0;
            o->step = 4;
            o->state = 0;
            o->substep = 0;
            X(o)->wf6 = (v / 0x5a) * 0x5a; }
            break;
        }
        break;
    case 2:
        o->active = 3;
        LOADP();
        c = p[0];
        o->w22 = 0x3c;
        { unsigned char t5 = p[2];
        o->b04 = 1;
        o->state = 0;
        o->substep = 0;
        o->animFrame = t5 & 0xf; }
        o->step = c;
        GVARS_PLAYER_LANDED = 1;
        break;
    case 3:
        break;
    case 4:
        if (--o->timer <= 0) {
            o->b04 = 5;
            o->step = 2;
            o->state = 0;
            o->substep = 0;
        }
        break;
    }
}
#endif
