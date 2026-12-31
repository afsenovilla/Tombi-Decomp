// FUNC 8011fb4c 632 X009
// MATCHING 8011fb4c 632
// VERSION SLPS_01144 slps01144 80022CF0 580
// FLAGS.SLPS_01144 -O2 -G0 -fno-strength-reduce
#if defined(VERSION_SLPS_01144)
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned short uv0, clut;
    unsigned short x1, y1;
    unsigned short uv1, tpage;
    unsigned short x2, y2;
    unsigned short uv2, pad1;
    unsigned short x3, y3;
    unsigned short uv3, pad2;
} PolyFT4;

typedef struct {
    unsigned long c0;
    unsigned long uv0clut;
    unsigned long uv1tpage;
    unsigned short uv2, pad;
    unsigned short uv3, pad3;
    short v[12];
    short v3[4];
} Face;

extern PolyFT4 *NEXT_PRIM;
extern long LZ_FILE_CTRL;
extern unsigned long *CURRENT_OT;

#define gte_ldv3c(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 8( %0 );lwc2 $3, 12( %0 );lwc2 $4, 16( %0 );lwc2 $5, 20( %0 )" : : "r"(r0))
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_nclip() __asm__ volatile ("nop;nop;.word 0x4b400006")
#define gte_stopz(r0) __asm__ volatile ("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_ft4(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_avsz4() __asm__ volatile ("nop;nop;.word 0x4b68002e")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")

/* Draws the textured quads of a model of area 9. */
long *func_80022CF0(long *f, unsigned long *ot)
{
    long otz;
    int n;
    PolyFT4 *p;
    unsigned long len;
    unsigned long t;
    unsigned long *cp;
    unsigned short *up;

    n = *f++;
    if (n != 0) {
        len = 0x9000000;
        cp = (unsigned long *)f;
        up = (unsigned short *)f + 8;
        do {
            gte_ldv3c((char *)f + 20);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    p = NEXT_PRIM;
                    gte_stsxy3_ft4(p);
                    gte_ldv0((char *)f + 44);
                    gte_rtps();
                    gte_stflg(&LZ_FILE_CTRL);
                    if (LZ_FILE_CTRL >= 0) {
                        gte_avsz4();
                        gte_stotz(&otz);
                        gte_stsxy((char *)p + 32);
                        if ((p->y0 < 0xf1 || p->y1 < 0xf1 || p->y2 < 0xf1 || p->y3 < 0xf1) &&
                            (p->x0 < 0x141 || p->x1 < 0x141 || p->x2 < 0x141 || p->x3 < 0x141)) {
                            *(unsigned long *)((char *)p + 4) = *cp;
                            *(unsigned long *)((char *)p + 12) = *(unsigned long *)((char *)up - 12);
                            *(unsigned long *)((char *)p + 20) = *(unsigned long *)((char *)up - 8);
                            *(unsigned short *)((char *)p + 28) = *(unsigned short *)((char *)up - 4);
                            *(unsigned short *)((char *)p + 36) = *up;
                            otz = (otz << 2) + (long)ot;
                            if ((unsigned long)(otz - (long)CURRENT_OT) < 0xca0) {
                                t = *(unsigned long *)otz;
                                *(unsigned long *)otz = (unsigned long)p;
                                p->tag = t | len;
                                NEXT_PRIM = NEXT_PRIM + 1;
                            }
                        }
                    }
                }
            }
            f += 13;
            up += 26;
            cp += 13;

        } while (--n != 0);
    }
    return f;
}
#else
typedef struct {
    unsigned long tag;
    unsigned long c0;
    unsigned short x0, y0;
    unsigned short uv0, clut;
    unsigned short x1, y1;
    unsigned short uv1, tpage;
    unsigned short x2, y2;
    unsigned short uv2, pad1;
    unsigned short x3, y3;
    unsigned short uv3, pad2;
} PolyFT4;

typedef struct {
    unsigned short clut, tpage;
    unsigned long c0;
    unsigned short p8[3];
    unsigned short uv0;
    unsigned short p10[3];
    unsigned short uv1;
    unsigned short p18[3];
    unsigned short uv2;
    unsigned short p20[3];
    unsigned short uv3;
} Face;

extern PolyFT4 *NEXT_PRIM;
extern long LZ_FILE_CTRL;
extern unsigned long *CURRENT_OT;

#define gte_ldv3c(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 );lwc2 $2, 8( %0 );lwc2 $3, 12( %0 );lwc2 $4, 16( %0 );lwc2 $5, 20( %0 )" : : "r"(r0))
#define gte_ldv0(r0) __asm__ volatile ("lwc2 $0, 0( %0 );lwc2 $1, 4( %0 )" : : "r"(r0))
#define gte_rtpt() __asm__ volatile ("nop;nop;.word 0x4a280030")
#define gte_rtps() __asm__ volatile ("nop;nop;.word 0x4a180001")
#define gte_stflg(r0) __asm__ volatile ("cfc2 $12, $31;nop;sw $12, 0( %0 )" : : "r"(r0) : "$12", "memory")
#define gte_nclip() __asm__ volatile ("nop;nop;.word 0x4b400006")
#define gte_stopz(r0) __asm__ volatile ("swc2 $24, 0( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy3_ft4(r0) __asm__ volatile ("swc2 $12, 8( %0 );swc2 $13, 16( %0 );swc2 $14, 24( %0 )" : : "r"(r0) : "memory")
#define gte_stsxy(r0) __asm__ volatile ("swc2 $14, 0( %0 )" : : "r"(r0) : "memory")
#define gte_avsz4() __asm__ volatile ("nop;nop;.word 0x4b68002e")
#define gte_stotz(r0) __asm__ volatile ("swc2 $7, 0( %0 )" : : "r"(r0) : "memory")

/* Draws the textured quads of a model of area 9. */
long *drawArea9ModelFT4(long *f, unsigned long *ot)
{
    long otz;
    int n;
    PolyFT4 *p;
    unsigned long len;
    unsigned long t;

    n = *f++;
    if (n != 0) {
        len = 0x9000000;
        do {
            gte_ldv3c((char *)f + 8);
            gte_rtpt();
            gte_stflg(&LZ_FILE_CTRL);
            if (LZ_FILE_CTRL >= 0) {
                gte_nclip();
                gte_stopz(&LZ_FILE_CTRL);
                if (LZ_FILE_CTRL > 0) {
                    p = NEXT_PRIM;
                    gte_stsxy3_ft4(p);
                    gte_ldv0((char *)f + 0x20);
                    gte_rtps();
                    gte_stflg(&LZ_FILE_CTRL);
                    if ((LZ_FILE_CTRL & 0x7f810000) == 0) {
                        gte_avsz4();
                        gte_stotz(&otz);
                        gte_stsxy(&p->x3);
                        if ((p->y0 < 0xf1 || p->y1 < 0xf1 || p->y2 < 0xf1 || p->y3 < 0xf1) &&
                            (p->x0 < 0x141 || p->x1 < 0x141 || p->x2 < 0x141 || p->x3 < 0x141)) {
                            p->c0 = ((Face *)f)->c0;
                            p->clut = ((Face *)f)->clut;
                            p->tpage = ((Face *)f)->tpage;
                            p->uv0 = ((Face *)f)->uv0;
                            p->uv1 = ((Face *)f)->uv1;
                            p->uv2 = ((Face *)f)->uv2;
                            *(unsigned short *)((char *)p + 0x24) = ((Face *)f)->uv3;
                            otz = (otz << 2) + (long)ot;
                            if ((unsigned long)(otz - (long)CURRENT_OT) < 4)
                                otz = (long)CURRENT_OT + 16;
                            else if ((unsigned long)(otz - (long)CURRENT_OT) >= 0xca0)
                                goto next;
                            t = *(unsigned long *)otz;
                            *(unsigned long *)otz = (unsigned long)p;
                            p->tag = t | len;
                            NEXT_PRIM = NEXT_PRIM + 1;
                        }
                    }
                }
            }
        next:
            f += 10;
        } while (--n != 0);
    }
    return f;
}
#endif
