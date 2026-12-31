// FUNC 80021150 356 MAIN0
// MATCHING 80021150 356
// VERSION SCUS_94236 scus94236 80023CE0 356
// VERSION SCES_01331_R0 sces01331r0 80021150 332
#if defined(VERSION_SCES_01331_R0)
// PAL Rev 0 version of PAL main0 80021150 (drawLoadingSprites.c): the Rev 1 C without the GetGraphType() checks (Rev 1 added them for the
// 24-bit display modes; GetGraphType() is 0 here)
#if defined(VERSION_SCUS_94236)
// USA version of PAL main0 80021150 (drawLoadingSprites.c): PAL C of src/drawLoadingSprites.c (1.000 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PTAG;
typedef struct {
    PTAG tag;
    int code[2];
} DRM;
extern DRM *DEBUG_NEXT_PRIM;
extern PTAG *CURRENT_OT;
extern int GetGraphType(void);
extern void func_80024008(int a, int b, int c, int d, int e);
extern void drawUiSprite(short x, short y, short c);
extern void SetDrawMode(DRM *p, int dfe, int dtd, int tpage, void *tw);

/* Draws the loading screen's turning sprite over a chequered background. */
void drawLoadingSprites(int c, short s)
{
    int i, j;
    DRM *p;
    PTAG *ot;
    if (0 != 1)
        0;
    func_80024008(0xc0, 0x80, 0, 0, s);
    for (j = 0; j < 6; j++) {
        for (i = 0; i < 7; i++) {
            if ((i + j) & 1)
                drawUiSprite(i * 0x30, j * 0x30, 1 - c);
            else
                drawUiSprite(i * 0x30, j * 0x30, c);
        }
    }
    p = DEBUG_NEXT_PRIM;
    SetDrawMode(p, 0, 0, 0, 0);
    ot = CURRENT_OT;
    p->tag.addr = ot->addr;
    ot->addr = (unsigned)p;
    DEBUG_NEXT_PRIM++;
}
#else
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PTAG;
typedef struct {
    PTAG tag;
    int code[2];
} DRM;
extern DRM *DEBUG_NEXT_PRIM;
extern PTAG *CURRENT_OT;
extern int GetGraphType(void);
extern void drawNowLoadingSprite(int a, int b, int c, int d, int e);
extern void drawUiSprite(short x, short y, short c);
extern void SetDrawMode(DRM *p, int dfe, int dtd, int tpage, void *tw);

/* Draws the loading screen's turning sprite over a chequered background. */
void drawLoadingSprites(int c, short s)
{
    int i, j;
    DRM *p;
    PTAG *ot;
    if (0 != 1)
        0;
    drawNowLoadingSprite(0xc0, 0xa0, 0, 0, s);
    for (j = 0; j < 6; j++) {
        for (i = 0; i < 7; i++) {
            if ((i + j) & 1)
                drawUiSprite(i * 0x30, j * 0x30, 1 - c);
            else
                drawUiSprite(i * 0x30, j * 0x30, c);
        }
    }
    p = DEBUG_NEXT_PRIM;
    SetDrawMode(p, 0, 0, 0, 0);
    ot = CURRENT_OT;
    p->tag.addr = ot->addr;
    ot->addr = (unsigned)p;
    DEBUG_NEXT_PRIM++;
}
#endif
#else
#if defined(VERSION_SCUS_94236)
// USA version of PAL main0 80021150 (drawLoadingSprites.c): PAL C of src/drawLoadingSprites.c (1.000 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PTAG;
typedef struct {
    PTAG tag;
    int code[2];
} DRM;
extern DRM *DEBUG_NEXT_PRIM;
extern PTAG *CURRENT_OT;
extern int GetGraphType(void);
extern void func_80024008(int a, int b, int c, int d, int e);
extern void drawUiSprite(short x, short y, short c);
extern void SetDrawMode(DRM *p, int dfe, int dtd, int tpage, void *tw);

/* Draws the loading screen's turning sprite over a chequered background. */
void drawLoadingSprites(int c, short s)
{
    int i, j;
    DRM *p;
    PTAG *ot;
    if (GetGraphType() != 1)
        GetGraphType();
    func_80024008(0xc0, 0x80, 0, 0, s);
    for (j = 0; j < 6; j++) {
        for (i = 0; i < 7; i++) {
            if ((i + j) & 1)
                drawUiSprite(i * 0x30, j * 0x30, 1 - c);
            else
                drawUiSprite(i * 0x30, j * 0x30, c);
        }
    }
    p = DEBUG_NEXT_PRIM;
    SetDrawMode(p, 0, 0, 0, 0);
    ot = CURRENT_OT;
    p->tag.addr = ot->addr;
    ot->addr = (unsigned)p;
    DEBUG_NEXT_PRIM++;
}
#else
typedef struct {
    unsigned addr : 24;
    unsigned len : 8;
} PTAG;
typedef struct {
    PTAG tag;
    int code[2];
} DRM;
extern DRM *DEBUG_NEXT_PRIM;
extern PTAG *CURRENT_OT;
extern int GetGraphType(void);
extern void drawNowLoadingSprite(int a, int b, int c, int d, int e);
extern void drawUiSprite(short x, short y, short c);
extern void SetDrawMode(DRM *p, int dfe, int dtd, int tpage, void *tw);

/* Draws the loading screen's turning sprite over a chequered background. */
void drawLoadingSprites(int c, short s)
{
    int i, j;
    DRM *p;
    PTAG *ot;
    if (GetGraphType() != 1)
        GetGraphType();
    drawNowLoadingSprite(0xc0, 0xa0, 0, 0, s);
    for (j = 0; j < 6; j++) {
        for (i = 0; i < 7; i++) {
            if ((i + j) & 1)
                drawUiSprite(i * 0x30, j * 0x30, 1 - c);
            else
                drawUiSprite(i * 0x30, j * 0x30, c);
        }
    }
    p = DEBUG_NEXT_PRIM;
    SetDrawMode(p, 0, 0, 0, 0);
    ot = CURRENT_OT;
    p->tag.addr = ot->addr;
    ot->addr = (unsigned)p;
    DEBUG_NEXT_PRIM++;
}
#endif
#endif
