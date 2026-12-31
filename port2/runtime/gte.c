/* Software GTE (COP2): the register file and the commands the game uses (RTPS, RTPT, NCLIP, AVSZ3, AVSZ4, NCCS,
 * NCCT, MVMVA for the library helpers).  The gte_* macros of the game sources are translated by
 * port/tools/gen_port.py into port_gte_mtc2/mfc2/ctc2/cfc2/op calls on this file.
 * Precision follows the documented hardware behaviour (psx-spx "GTE"), with the UNR divider replaced by an
 * exact rounded division; good enough for gameplay, refine against an emulator for pixel-exact output. */
#include "port_runtime.h"

typedef int s32; typedef unsigned int u32; typedef short s16; typedef unsigned short u16; typedef long long s64;

/* (not static: the 3DS build's game code reads and writes the registers in line, include/port_prelude.h) */
s32 port_gte_D[32];   /* data registers */
s32 port_gte_C[32];   /* control registers */
u32 port_gte_FLAG;
#define D port_gte_D
#define C port_gte_C
#define FLAG port_gte_FLAG

#define VX(n) ((s16)(D[(n) * 2] & 0xFFFF))
#define VY(n) ((s16)((u32)D[(n) * 2] >> 16))
#define VZ(n) ((s16)(D[(n) * 2 + 1] & 0xFFFF))
#define IR0 D[8]
#define IR1 D[9]
#define IR2 D[10]
#define IR3 D[11]
#define MAC0 D[24]
#define MAC1 D[25]
#define MAC2 D[26]
#define MAC3 D[27]
#define M16LO(r) ((s16)(C[r] & 0xFFFF))
#define M16HI(r) ((s16)((u32)C[r] >> 16))

/* Reads a matrix from the control registers. */
static void mat(int base, s16 m[3][3]) {
    m[0][0] = M16LO(base); m[0][1] = M16HI(base); m[0][2] = M16LO(base + 1);
    m[1][0] = M16HI(base + 1); m[1][1] = M16LO(base + 2); m[1][2] = M16HI(base + 2);
    m[2][0] = M16LO(base + 3); m[2][1] = M16HI(base + 3); m[2][2] = M16LO(base + 4);
}

/* Keeps a value inside its limits and notes it in the flags. */
static s32 clampf(s64 v, s32 lo, s32 hi, u32 flag) {
    if (v < lo) { FLAG |= flag; return lo; }
    if (v > hi) { FLAG |= flag; return hi; }
    return (s32)v;
}
/* Copies the results to the 16-bit registers, kept inside their limits. */
static void set_ir(int lm) {
    s32 lo = lm ? 0 : -0x8000;
    IR1 = clampf(MAC1, lo, 0x7FFF, 1u << 24);
    IR2 = clampf(MAC2, lo, 0x7FFF, 1u << 23);
    IR3 = clampf(MAC3, lo, 0x7FFF, 1u << 22);
}

/* --widescreen top-down rooms (runtime/ws_topdown.c): screen X added to RTPS / RTPT while the scene's objects are
   drawn, so the frame keeps inside the map picture at its edges; 0 otherwise (identity) */
int port_gte_dx, port_gte_dy;   /* (dy: --zoom-out on a top-down map, runtime/ws_topdown.c) */

/* Keeps a 32-bit value inside its limits and notes it in the flags. */
static inline s32 clamp32(s32 v, s32 lo, s32 hi, u32 flag) {
    if (v < lo) { FLAG |= flag; return lo; }
    if (v > hi) { FLAG |= flag; return hi; }
    return v;
}
/* floor((a + b + c) / 4096) of three 32-bit products, in 32 bits (their sum does not fit) */
static inline s32 sum3_12(s32 a, s32 b, s32 c) {
    return (a >> 12) + (b >> 12) + (c >> 12) + (((a & 0xFFF) + (b & 0xFFF) + (c & 0xFFF)) >> 12);
}
/* (the rotation's products are 16 x 16 bits: 32-bit multiplies, and the translation, a multiple of 4096 once shifted,
   is added after the sum's own shift: the same values as the 64-bit sums, a third of the game's time on an Old 3DS) */
#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_ARCH) && __ARM_ARCH >= 6 && !defined(GTE_PLAIN)
/* ARMv6 (the 3DS's ARM11): the rotation's three rows as 64-bit sums of 16 x 16 products, two of them in one SMLALD
   (the matrix and the vector are the registers' packed halves), the third in one SMLALxy; then the sum's floor / 4096,
   which is what sum3_12 makes of the same three products (port2/tools/gte_arm_test.c checks them equal, in qemu) */
#define GTE_ARM 1
/* Two products added to a 64-bit sum, with one ARM instruction. */
static inline __attribute__((always_inline)) s64 gte_smlald(s64 acc, u32 a, u32 b) {
    u32 lo = (u32)acc, hi = (u32)((unsigned long long)acc >> 32);
    __asm__("smlald %0, %1, %2, %3" : "+r"(lo), "+r"(hi) : "r"(a), "r"(b));
    return (s64)(((unsigned long long)hi << 32) | lo);
}
static inline __attribute__((always_inline)) s64 gte_smlalbb(s64 acc, u32 a, u32 b) {   /* + a.lo16 * b.lo16 */
    u32 lo = (u32)acc, hi = (u32)((unsigned long long)acc >> 32);
    __asm__("smlalbb %0, %1, %2, %3" : "+r"(lo), "+r"(hi) : "r"(a), "r"(b));
    return (s64)(((unsigned long long)hi << 32) | lo);
}
static inline __attribute__((always_inline)) s64 gte_smlaltb(s64 acc, u32 a, u32 b) {   /* + a.hi16 * b.lo16 */
    u32 lo = (u32)acc, hi = (u32)((unsigned long long)acc >> 32);
    __asm__("smlaltb %0, %1, %2, %3" : "+r"(lo), "+r"(hi) : "r"(a), "r"(b));
    return (s64)(((unsigned long long)hi << 32) | lo);
}
static inline __attribute__((always_inline)) s64 gte_smull(s32 a, s32 b) {   /* (gcc made three multiplies of it) */
    u32 lo, hi;
    __asm__("smull %0, %1, %2, %3" : "=&r"(lo), "=&r"(hi) : "r"(a), "r"(b));
    return (s64)(((unsigned long long)hi << 32) | lo);
}
#define GTE_MUL(a, b) gte_smull((a), (s32)(b))
#else
#define GTE_MUL(a, b) ((s64)(a) * (s32)(b))
#endif
/* slot: -1 RTPS (the SZ / SXY FIFOs shift), 0..2 RTPT's vertex n written straight to its place in them (the caller
   moved SZ3 to SZ0 first): the state after the three is the one three shifts leave, without the stores in between;
   MAC1..3 / IR1..3 are stored by the last one alone (each vertex overwrites them; their flags are kept for all) */
static inline __attribute__((always_inline)) void rtp(int n, int last, int slot) {   /* (in line: RTPT's three share the matrix and the screen registers they load) */
#ifdef GTE_ARM
    const u32 xy = (u32)D[n * 2], zz = (u32)D[n * 2 + 1];
    s64 m1 = (s64)C[5] + (gte_smlalbb(gte_smlald(0, (u32)C[0], xy), (u32)C[1], zz) >> 12);
    s64 m2 = (s64)C[6] + (gte_smlaltb(gte_smlald(0, ((u32)C[1] >> 16) | ((u32)C[2] << 16), xy), (u32)C[2], zz) >> 12);
    s64 m3 = (s64)C[7] + (gte_smlalbb(gte_smlald(0, (u32)C[3], xy), (u32)C[4], zz) >> 12);
#else
    s32 x = VX(n), y = VY(n), z = VZ(n);
    s64 m1 = (s64)C[5] + sum3_12(M16LO(0) * x, M16HI(0) * y, M16LO(1) * z);
    s64 m2 = (s64)C[6] + sum3_12(M16HI(1) * x, M16LO(2) * y, M16HI(2) * z);
    s64 m3 = (s64)C[7] + sum3_12(M16LO(3) * x, M16HI(3) * y, M16LO(4) * z);
#endif
    const s32 ir1 = clamp32((s32)m1, -0x8000, 0x7FFF, 1u << 24);
    const s32 ir2 = clamp32((s32)m2, -0x8000, 0x7FFF, 1u << 23);
    const s32 ir3 = clamp32((s32)m3, -0x8000, 0x7FFF, 1u << 22);
    if (last) { MAC1 = (s32)m1; MAC2 = (s32)m2; MAC3 = (s32)m3; IR1 = ir1; IR2 = ir2; IR3 = ir3; }
    /* SZ FIFO */
    const u32 sz = (u32)clampf(m3, 0, 0xFFFF, 1u << 18);
    if (slot < 0) { D[16] = D[17]; D[17] = D[18]; D[18] = D[19]; D[19] = (s32)sz; }
    else D[17 + slot] = (s32)sz;
    u32 h = (u16)C[26];
    u32 q;
    if (sz * 2 <= h) { q = 0x1FFFF; FLAG |= 1u << 17; }
    else {
        /* (h << 17) / sz with 32-bit divisions (h < 2 sz, both 16 bits: the quotient has 18): a 64-bit division is a
           long library call on the 3DS's ARM11, once a vertex */
#ifdef GTE_ARM
        /* (the ARM11 has no divide instruction, its VFP a double one: the quotient of two integers under 2^32 and
           2^16 as a double is the exact one rounded, never across an integer (it is at least 1 / sz away), so its
           truncation is the integer quotient) */
        /* (single precision: a third of the double division's cycles on the VFP11; the float quotient is within 1 of
           the exact one (each rounding 2^-24 relative, the quotient under 2^17), one step on the remainder makes it
           the integer quotient) */
        u32 n = h << 16, a = (u32)((float)n / (float)sz);
        s32 r0 = (s32)(n - a * sz);
        if (r0 < 0) a--; else if ((u32)r0 >= sz) a++;
#else
        u32 a = (h << 16) / sz;
#endif
        u32 rem = (h << 16) - a * sz, d = 2 * a + (2 * rem >= sz);
        q = (d + 1) >> 1;
        if (q > 0x1FFFF) { q = 0x1FFFF; FLAG |= 1u << 17; }
    }
    s64 sx = (((s64)C[24] + GTE_MUL(ir1, q)) >> 16) + port_gte_dx;
    s64 sy = (((s64)C[25] + GTE_MUL(ir2, q)) >> 16) + port_gte_dy;
    s32 SX = clampf(sx, -0x400, 0x3FF, 1u << 14), SY = clampf(sy, -0x400, 0x3FF, 1u << 13);
    const s32 sxy = (SX & 0xFFFF) | ((u32)SY << 16);
    if (slot < 0) { D[12] = D[13]; D[13] = D[14]; D[14] = sxy; D[15] = sxy; }
    else { D[12 + slot] = sxy; if (last) D[15] = sxy; }
    { extern int port_stereo_on; extern void port_stereo_note(int, int, unsigned); if (port_stereo_on) port_stereo_note(SX, SY, sz); }
    if (last) {
        s64 m0 = GTE_MUL((s16)C[27], q) + C[28];
        MAC0 = (s32)m0;
        IR0 = clampf(m0 >> 12, 0, 0x1000, 1u << 12);
    }
}

/* (NCCS / NCCT and MVMVA in 32 bits, as rtp: every product is 16 x 16 bits, a sum of three is shifted by parts
   (sum3_12), and what was a 64-bit value cut to 32 bits is the same sum made modulo 2^32) */
static inline void set_ir0(void) {   /* set_ir(1) */
    IR1 = clamp32(MAC1, 0, 0x7FFF, 1u << 24);
    IR2 = clamp32(MAC2, 0, 0x7FFF, 1u << 23);
    IR3 = clamp32(MAC3, 0, 0x7FFF, 1u << 22);
}
#ifdef GTE_ARM
/* the 3 x 3 matrix at control register `b` (packed halves, as the light and colour matrices are) times the vector
   (lo: x, hi: y) and z: each row's floor(sum / 4096), the same as sum3_12 */
#define GTE_ROWS(b, xy, zz, r1, r2, r3) do { \
    r1 = (s32)(gte_smlalbb(gte_smlald(0, (u32)C[b], xy), (u32)C[(b) + 1], zz) >> 12); \
    r2 = (s32)(gte_smlaltb(gte_smlald(0, ((u32)C[(b) + 1] >> 16) | ((u32)C[(b) + 2] << 16), xy), (u32)C[(b) + 2], zz) >> 12); \
    r3 = (s32)(gte_smlalbb(gte_smlald(0, (u32)C[(b) + 3], xy), (u32)C[(b) + 4], zz) >> 12); } while (0)
#endif
/* Works out the lit colour of one point. */
static void ncc(int n) {
#ifdef GTE_ARM
    { s32 r1, r2, r3; GTE_ROWS(8, (u32)D[n * 2], (u32)D[n * 2 + 1], r1, r2, r3); MAC1 = r1; MAC2 = r2; MAC3 = r3; }
    set_ir0();
    { s32 r1, r2, r3; GTE_ROWS(16, (u32)IR1 | ((u32)IR2 << 16), (u32)IR3, r1, r2, r3);   /* (IR 0 .. 0x7FFF) */
      MAC1 = (s32)((u32)C[13] + (u32)r1); MAC2 = (s32)((u32)C[14] + (u32)r2); MAC3 = (s32)((u32)C[15] + (u32)r3); }
#else
    s32 x = VX(n), y = VY(n), z = VZ(n);
    MAC1 = sum3_12(M16LO(8) * x, M16HI(8) * y, M16LO(9) * z);
    MAC2 = sum3_12(M16HI(9) * x, M16LO(10) * y, M16HI(10) * z);
    MAC3 = sum3_12(M16LO(11) * x, M16HI(11) * y, M16LO(12) * z);
    set_ir0();
    s32 a = IR1, b = IR2, d = IR3;   /* (0 .. 0x7FFF) */
    MAC1 = (s32)((u32)C[13] + (u32)sum3_12(M16LO(16) * a, M16HI(16) * b, M16LO(17) * d));
    MAC2 = (s32)((u32)C[14] + (u32)sum3_12(M16HI(17) * a, M16LO(18) * b, M16HI(18) * d));
    MAC3 = (s32)((u32)C[15] + (u32)sum3_12(M16LO(19) * a, M16HI(19) * b, M16LO(20) * d));
#endif
    set_ir0();
    u32 rgbc = (u32)D[6];
    MAC1 = (s32)((rgbc & 0xFF) * (u32)IR1) >> 8;            /* (colour x IR << 4 >> 12: under 2^23) */
    MAC2 = (s32)(((rgbc >> 8) & 0xFF) * (u32)IR2) >> 8;
    MAC3 = (s32)(((rgbc >> 16) & 0xFF) * (u32)IR3) >> 8;
    set_ir0();
    u32 R = clamp32(MAC1 >> 4, 0, 255, 1u << 21), G = clamp32(MAC2 >> 4, 0, 255, 1u << 20), B = clamp32(MAC3 >> 4, 0, 255, 1u << 19);
    D[20] = D[21]; D[21] = D[22];
    D[22] = R | (G << 8) | (B << 16) | (rgbc & 0xFF000000u);
}

/* Multiplies a chosen matrix by a chosen vector and adds a vector. */
static void mvmva(u32 op) {
    int sf = (op >> 19) & 1, mx = (op >> 17) & 3, v = (op >> 15) & 3, cv = (op >> 13) & 3, lm = (op >> 10) & 1;
    s16 m[3][3]; mat(mx == 0 ? 0 : mx == 1 ? 8 : 16, m);
    s32 x, y, z;
    if (v == 3) { x = (s16)IR1; y = (s16)IR2; z = (s16)IR3; } else { x = VX(v); y = VY(v); z = VZ(v); }
    u32 t1 = 0, t2 = 0, t3 = 0;
    if (cv == 0) { t1 = (u32)C[5]; t2 = (u32)C[6]; t3 = (u32)C[7]; } else if (cv == 1) { t1 = (u32)C[13]; t2 = (u32)C[14]; t3 = (u32)C[15]; }
    else if (cv == 2) { t1 = (u32)C[21]; t2 = (u32)C[22]; t3 = (u32)C[23]; }
    if (sf) {
        MAC1 = (s32)(t1 + (u32)sum3_12(m[0][0] * x, m[0][1] * y, m[0][2] * z));
        MAC2 = (s32)(t2 + (u32)sum3_12(m[1][0] * x, m[1][1] * y, m[1][2] * z));
        MAC3 = (s32)(t3 + (u32)sum3_12(m[2][0] * x, m[2][1] * y, m[2][2] * z));
    } else {
        MAC1 = (s32)((t1 << 12) + (u32)(m[0][0] * x) + (u32)(m[0][1] * y) + (u32)(m[0][2] * z));
        MAC2 = (s32)((t2 << 12) + (u32)(m[1][0] * x) + (u32)(m[1][1] * y) + (u32)(m[1][2] * z));
        MAC3 = (s32)((t3 << 12) + (u32)(m[2][0] * x) + (u32)(m[2][1] * y) + (u32)(m[2][2] * z));
    }
    set_ir(lm);
}

/* Runs a command of the geometry engine. */
void port_gte_op(unsigned long op) {
    FLAG = 0;
    switch (op & 0x3F) {
    case 0x01: rtp(0, 1, -1); break;                                 /* RTPS */
    case 0x30: D[16] = D[19]; rtp(0, 0, 0); rtp(1, 0, 1); rtp(2, 1, 2); break;   /* RTPT */
    case 0x06: {                                                     /* NCLIP */
        /* (modulo 2^32, what the 64-bit sum cut to 32 bits was) */
        s32 x0 = (s16)D[12], y0 = (s16)(D[12] >> 16), x1 = (s16)D[13], y1 = (s16)(D[13] >> 16);
        s32 x2 = (s16)D[14], y2 = (s16)(D[14] >> 16);
        MAC0 = (s32)((u32)(x0 * y1) + (u32)(x1 * y2) + (u32)(x2 * y0) - (u32)(x0 * y2) - (u32)(x1 * y0) - (u32)(x2 * y1));
        break;
    }
    case 0x2D: {                                                     /* AVSZ3 */
        s64 m = (s64)(s16)C[29] * ((u16)D[17] + (u16)D[18] + (u16)D[19]);
        MAC0 = (s32)m; D[7] = clampf(m >> 12, 0, 0xFFFF, 1u << 18);
        break;
    }
    case 0x2E: {                                                     /* AVSZ4 */
        s64 m = (s64)(s16)C[30] * ((u16)D[16] + (u16)D[17] + (u16)D[18] + (u16)D[19]);
        MAC0 = (s32)m; D[7] = clampf(m >> 12, 0, 0xFFFF, 1u << 18);
        break;
    }
    case 0x1B: ncc(0); break;                                        /* NCCS */
    case 0x3F: ncc(0); ncc(1); ncc(2); break;                        /* NCCT */
    case 0x12: mvmva((u32)op); break;                                /* MVMVA */
    default: port_printf("[port] GTE op %08lx not implemented\n", op);
    }
    if (FLAG & 0x7F87E000u) FLAG |= 0x80000000u;
}

/* the commands one by one (include/port_gte_inline.h: the 3DS's game code calls these straight, the command being a
   constant there, instead of port_gte_op's switch) */
static inline void flag_fold(void) { if (FLAG & 0x7F87E000u) FLAG |= 0x80000000u; }
/* Projects one point. */
void port_gte_rtps(void) { FLAG = 0; rtp(0, 1, -1); flag_fold(); }
/* Projects three points. */
void port_gte_rtpt(void) { FLAG = 0; D[16] = D[19]; rtp(0, 0, 0); rtp(1, 0, 1); rtp(2, 1, 2); flag_fold(); }
/* Works out the lit colour of one point. */
void port_gte_nccs(void) { FLAG = 0; ncc(0); flag_fold(); }
/* Works out the lit colour of three points. */
void port_gte_ncct(void) { FLAG = 0; ncc(0); ncc(1); ncc(2); flag_fold(); }

/* Writes a data register of the geometry engine. */
void port_gte_mtc2(int r, unsigned long v) {
    switch (r) {
    case 15: D[12] = D[13]; D[13] = D[14]; D[14] = (s32)v; D[15] = (s32)v; break;  /* SXYP pushes */
    case 7: case 16: case 17: case 18: case 19: D[r] = (s32)(v & 0xFFFF); break;
    case 8: case 9: case 10: case 11: D[r] = (s16)v; break;
    case 28: D[28] = (s32)(v & 0x7FFF);
        IR1 = (v & 0x1F) << 7; IR2 = ((v >> 5) & 0x1F) << 7; IR3 = ((v >> 10) & 0x1F) << 7; break;
    case 30: { D[30] = (s32)v; s32 x = (s32)v; u32 u = x < 0 ? ~(u32)x : (u32)x; int n = 0;
        while (n < 32 && !(u & 0x80000000u)) { u <<= 1; n++; } D[31] = n; break; }
    case 29: case 31: break;
    default: D[r] = (s32)v;
    }
}

/* Reads a data register of the geometry engine. */
unsigned long port_gte_mfc2(int r) {
    switch (r) {
    case 1: case 3: case 5: case 8: case 9: case 10: case 11: return (unsigned long)(s32)(s16)D[r];
    case 7: case 16: case 17: case 18: case 19: return (u16)D[r];
    case 15: return (u32)D[14];
    case 28: case 29: {
        s32 r5 = IR1 >> 7, g5 = IR2 >> 7, b5 = IR3 >> 7;
        r5 = r5 < 0 ? 0 : r5 > 31 ? 31 : r5; g5 = g5 < 0 ? 0 : g5 > 31 ? 31 : g5; b5 = b5 < 0 ? 0 : b5 > 31 ? 31 : b5;
        return (u32)(r5 | (g5 << 5) | (b5 << 10));
    }
    default: return (u32)D[r];
    }
}

/* Writes a control register of the geometry engine. */
void port_gte_ctc2(int r, unsigned long v) {
    if (r == 31) { FLAG = v & 0x7FFFF000u; if (FLAG & 0x7F87E000u) FLAG |= 0x80000000u; return; }
    if (r == 4 || r == 12 || r == 20 || r == 26 || r == 27 || r == 29 || r == 30) v = (unsigned long)(s32)(s16)v;
    if (r == 26) v &= 0xFFFF;
    C[r] = (s32)v;
}

/* Reads a control register of the geometry engine. */
unsigned long port_gte_cfc2(int r) { return r == 31 ? FLAG : (u32)C[r]; }

/* Stops on a geometry instruction that was not translated. */
void port_gte_unsupported(const char *ins) { port_fatal("GTE macro instruction not translated: %s", ins); }

/* the rewind action (runtime/rewind.c): the registers (the game keeps matrices and offsets in them across frames) */
void port_gte_rw(void) {
    port_rw_add(port_gte_D, sizeof port_gte_D, PORT_RW_PLAIN, "GTE data");
    port_rw_add(port_gte_C, sizeof port_gte_C, PORT_RW_PLAIN, "GTE control");
    port_rw_add(&port_gte_FLAG, sizeof port_gte_FLAG, PORT_RW_PLAIN, "GTE flag");
}
