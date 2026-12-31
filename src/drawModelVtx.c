// FUNC 800242b8 1976 MAIN0
// MATCHING 800242b8 1976
// VERSION SCUS_94236 scus94236 80026E48 1976
#if defined(VERSION_SCUS_94236)
// USA version of PAL main0 800242B8 (drawModelVtx.c): PAL C of src/drawModelVtx.c (0.976 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned short x1, y1;
    unsigned short x2, y2;
} PolyF3;
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned long c1;
    unsigned short x1, y1;
    unsigned long c2;
    unsigned short x2, y2;
} PolyG3;

extern char *NEXT_PRIM[];
extern long LZ_FILE_CTRL;
extern char *D_1F80008C[];
extern char *volatile MODEL_VERTEX_PTR;
extern unsigned long *CURRENT_OT;
extern char *modelDrawFT3(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawFT4(void *o, char *f, char *vtx, unsigned long *ot);
extern char *modelDrawGT3(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawGT4(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawF4Lit(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawG4Lit(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawF4(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawG4(void *o, char *f, char *vtx, unsigned long *ot);

#define gte_ldv3c(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 8( %0 );lwc2 $3, 12( %0 );lwc2 $4, 16( %0 );lwc2 $5, 20( %0 )" : : "r"(r0))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_nclip() __asm__ volatile ("nop;nop;.word 0x4b400006")
#define gte_stopz(r0) __asm__ volatile ("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_f3(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 12( %0 );swc2 $14, 16( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_g3(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_avsz3() __asm__ volatile ("nop;nop;.word 0x4b58002d")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define gte_ldrgb(r0) __asm__ volatile ("lwc2 $6, 0( %0 )" : : "r"(r0))
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_nccs() __asm__ volatile ("nop;nop;.word 0x4b08041b")
#define gte_ncct() __asm__ volatile ("nop;nop;.word 0x4b18043f")
#define gte_strgb(r0) __asm__ volatile ("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
#define gte_strgb3_g3(r0) __asm__ volatile ("swc2 $20, 4( %0 );swc2 $21, 12( %0 );swc2 $22, 20( %0 )" : : "r"(r0) : "memory")

/* Draws the flat triangles of the model. */
static __inline__ char *drawF3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyF3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x4000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 4);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_f3(p);
                    if ((p->y0 < 0xe0 || p->y1 < 0xe0 || p->y2 < 0xe0) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            p->c0 = f[0];
                            NEXT_PRIM[0] = NEXT_PRIM[0] + sizeof(PolyF3);
                        }
                    }
                }
            }
            f += 10;
            vtx += 0x28;
        } while (--n != 0);
    }
    D_1F80008C[0] = vtx;
    return (char *)f;
}

/* Draws the textured triangles of the model. */
static __inline__ char *drawFT3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyG3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x6000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 0xc);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_g3(p);
                    if ((p->y0 < 0xe0 || p->y1 < 0xe0 || p->y2 < 0xe0) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            p->c0 = f[0];
                            p->c1 = f[1];
                            p->c2 = f[2];
                            NEXT_PRIM[0] = NEXT_PRIM[0] + 0x1c;
                        }
                    }
                }
            }
            f += 16;
            vtx += 0x40;
        } while (--n != 0);
    }
    MODEL_VERTEX_PTR = vtx;
    return (char *)f;
}

/* Draws the flat triangles of the model with light. */
static __inline__ char *litF3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyF3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x4000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 4);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_f3(p);
                    if ((p->y0 < 0xe0 || p->y1 < 0xe0 || p->y2 < 0xe0) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            gte_ldrgb((char *)f + 0x24);
                            gte_ldv0((char *)f + 0x1c);
                            gte_nccs();
                            gte_strgb(&p->c0);
                            NEXT_PRIM[0] = NEXT_PRIM[0] + sizeof(PolyF3);
                        }
                    }
                }
            }
            f += 10;
            vtx += 0x28;
        } while (--n != 0);
    }
    D_1F80008C[0] = vtx;
    return (char *)f;
}

/* Draws the shaded triangles of the model with light. */
static __inline__ char *litG3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyG3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x6000000;
        do {
            gte_ldv3c(vtx + 0xc);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    p = (void *)NEXT_PRIM[0];
                    gte_stsxy3_g3(p);
                    if ((p->y0 < 0xe0 || p->y1 < 0xe0 || p->y2 < 0xe0) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            gte_ldrgb((char *)f + 0x3c);
                            gte_ldv3c((char *)f + 0x24);
                            gte_ncct();
                            gte_strgb3_g3(p);
                            NEXT_PRIM[0] = NEXT_PRIM[0] + 0x1c;
                        }
                    }
                }
            }
            f += 16;
            vtx += 0x40;
        } while (--n != 0);
    }
    MODEL_VERTEX_PTR = vtx;
    return (char *)f;
}

/* Like drawModel, with the vertices taken from a separate block (for deformed models). */
void drawModelVtx(char *f, unsigned long *ot, void *o, char *x, unsigned char lit)
{
    char **v = D_1F80008C;

    f = modelDrawFT3(f, x, ot);
    f = modelDrawFT4(o, f, *v, ot);
    f = modelDrawGT3(f, *v, ot);
    f = modelDrawGT4(f, *v, ot);
    if (lit) {
        char **w;
        f = litF3((long *)f, *v, ot);
        w = D_1F80008C;
        f = modelDrawF4Lit(f, *w, ot);
        f = litG3((long *)f, *w, ot);
        modelDrawG4Lit(f, MODEL_VERTEX_PTR, ot);
    } else {
        char **w;
        f = drawF3((long *)f, *v, ot);
        w = D_1F80008C;
        f = modelDrawF4(f, *w, ot);
        f = drawFT3((long *)f, *w, ot);
        modelDrawG4(o, f, MODEL_VERTEX_PTR, ot);
    }
}
#else
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned short x1, y1;
    unsigned short x2, y2;
} PolyF3;
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned long c1;
    unsigned short x1, y1;
    unsigned long c2;
    unsigned short x2, y2;
} PolyG3;

extern char *NEXT_PRIM[];
extern long LZ_FILE_CTRL;
extern char *D_1F80008C[];
extern char *volatile MODEL_VERTEX_PTR;
extern unsigned long *CURRENT_OT;
extern char *modelDrawFT3(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawFT4(void *o, char *f, char *vtx, unsigned long *ot);
extern char *modelDrawGT3(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawGT4(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawF4Lit(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawG4Lit(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawF4(char *f, char *vtx, unsigned long *ot);
extern char *modelDrawG4(void *o, char *f, char *vtx, unsigned long *ot);

#define gte_ldv3c(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 8( %0 );lwc2 $3, 12( %0 );lwc2 $4, 16( %0 );lwc2 $5, 20( %0 )" : : "r"(r0))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_nclip() __asm__ volatile ("nop;nop;.word 0x4b400006")
#define gte_stopz(r0) __asm__ volatile ("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_f3(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 12( %0 );swc2 $14, 16( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_g3(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_avsz3() __asm__ volatile ("nop;nop;.word 0x4b58002d")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")
#define gte_ldrgb(r0) __asm__ volatile ("lwc2 $6, 0( %0 )" : : "r"(r0))
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_nccs() __asm__ volatile ("nop;nop;.word 0x4b08041b")
#define gte_ncct() __asm__ volatile ("nop;nop;.word 0x4b18043f")
#define gte_strgb(r0) __asm__ volatile ("swc2 $22, 0( %0 )" : : "r"(r0) : "memory")
#define gte_strgb3_g3(r0) __asm__ volatile ("swc2 $20, 4( %0 );swc2 $21, 12( %0 );swc2 $22, 20( %0 )" : : "r"(r0) : "memory")

/* Draws the flat triangles of the model. */
static __inline__ char *drawF3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyF3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x4000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 4);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_f3(p);
                    if ((p->y0 < 0x100 || p->y1 < 0x100 || p->y2 < 0x100) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            p->c0 = f[0];
                            NEXT_PRIM[0] = NEXT_PRIM[0] + sizeof(PolyF3);
                        }
                    }
                }
            }
            f += 10;
            vtx += 0x28;
        } while (--n != 0);
    }
    D_1F80008C[0] = vtx;
    return (char *)f;
}

/* Draws the textured triangles of the model. */
static __inline__ char *drawFT3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyG3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x6000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 0xc);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_g3(p);
                    if ((p->y0 < 0x100 || p->y1 < 0x100 || p->y2 < 0x100) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            p->c0 = f[0];
                            p->c1 = f[1];
                            p->c2 = f[2];
                            NEXT_PRIM[0] = NEXT_PRIM[0] + 0x1c;
                        }
                    }
                }
            }
            f += 16;
            vtx += 0x40;
        } while (--n != 0);
    }
    MODEL_VERTEX_PTR = vtx;
    return (char *)f;
}

/* Draws the flat triangles of the model with light. */
static __inline__ char *litF3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyF3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x4000000;
        do {
            p = (void *)NEXT_PRIM[0];
            gte_ldv3c(vtx + 4);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    gte_stsxy3_f3(p);
                    if ((p->y0 < 0x100 || p->y1 < 0x100 || p->y2 < 0x100) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            gte_ldrgb((char *)f + 0x24);
                            gte_ldv0((char *)f + 0x1c);
                            gte_nccs();
                            gte_strgb(&p->c0);
                            NEXT_PRIM[0] = NEXT_PRIM[0] + sizeof(PolyF3);
                        }
                    }
                }
            }
            f += 10;
            vtx += 0x28;
        } while (--n != 0);
    }
    D_1F80008C[0] = vtx;
    return (char *)f;
}

/* Draws the shaded triangles of the model with light. */
static __inline__ char *litG3(long *f, char *vtx, unsigned long *ot)
{
    long otz;
    int n;
    PolyG3 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x6000000;
        do {
            gte_ldv3c(vtx + 0xc);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    p = (void *)NEXT_PRIM[0];
                    gte_stsxy3_g3(p);
                    if ((p->y0 < 0x100 || p->y1 < 0x100 || p->y2 < 0x100) &&
                        (p->x0 < 0x140 || p->x1 < 0x140 || p->x2 < 0x140)) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        otz = (otz << 2) + (long)ot;
                        if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            gte_ldrgb((char *)f + 0x3c);
                            gte_ldv3c((char *)f + 0x24);
                            gte_ncct();
                            gte_strgb3_g3(p);
                            NEXT_PRIM[0] = NEXT_PRIM[0] + 0x1c;
                        }
                    }
                }
            }
            f += 16;
            vtx += 0x40;
        } while (--n != 0);
    }
    MODEL_VERTEX_PTR = vtx;
    return (char *)f;
}

/* Like drawModel, with the vertices taken from a separate block (for deformed models). */
void drawModelVtx(char *f, unsigned long *ot, void *o, char *x, unsigned char lit)
{
    char **v = D_1F80008C;

    f = modelDrawFT3(f, x, ot);
    f = modelDrawFT4(o, f, *v, ot);
    f = modelDrawGT3(f, *v, ot);
    f = modelDrawGT4(f, *v, ot);
    if (lit) {
        char **w;
        f = litF3((long *)f, *v, ot);
        w = D_1F80008C;
        f = modelDrawF4Lit(f, *w, ot);
        f = litG3((long *)f, *w, ot);
        modelDrawG4Lit(f, MODEL_VERTEX_PTR, ot);
    } else {
        char **w;
        f = drawF3((long *)f, *v, ot);
        w = D_1F80008C;
        f = modelDrawF4(f, *w, ot);
        f = drawFT3((long *)f, *w, ot);
        modelDrawG4(o, f, MODEL_VERTEX_PTR, ot);
    }
}
#endif
