// FUNC 800e882c 292 D0SPSUB3
// MATCHING 800e882c 292
typedef struct { unsigned short a, b; } Pair;
extern Pair D_8007A024[];
extern int GAME_AREA00_EVENT_CONTROL;
extern unsigned char D_8009C990, D_8009CD98, D_8009CD99, D_8009CD9A, D_8009CD9C, D_8009CD9D, D_8009CD9E;
extern unsigned char D_8009CE4A, D_8009CFFB, D_8009D089, D_8009D08A, D_8009D08B, D_8009D08C, D_8009D08D;
extern unsigned char D_8009D08E, D_8009D08F, D_8009D090, D_8009D096, GAME_EQUIPPED_PANTS;
extern char D_800A603B;
extern unsigned short D_800A6040, D_800A60FC;

/* Gets the entry of a table. */
static inline Pair *gp(int i) { return &D_8007A024[i]; }
typedef struct { char p[3]; char b3; char p4[4]; unsigned short w8; } Obj;
extern Obj PLAYER;

/* Puts back the time left of the magic items and the outfit that were saved before a temporary change. */
void subScreenApplyPendingGauges(void)
{
    if (D_8009CFFB == 1) {
        D_8009CD9C = D_8009D089;
        D_8009CD98 = D_8009D08A;
        D_8009CD9D = D_8009D08B;
        D_8009CD99 = D_8009D08C;
        D_8009CD9E = D_8009D08D;
        D_8009CD9A = D_8009D08E;
        GAME_AREA00_EVENT_CONTROL = D_8009D08F;
        GAME_EQUIPPED_PANTS = D_8009D090;
        if (D_8009D096 != 0 || D_8009CE4A == 0xFF) GAME_AREA00_EVENT_CONTROL = D_8009D08F | 0x40;
        PLAYER.w8 = gp(D_8009C990)->a;
        D_800A60FC = gp(GAME_EQUIPPED_PANTS)->b;
        D_800A603B = 0;
        D_8009CFFB = 0;
    }
}
