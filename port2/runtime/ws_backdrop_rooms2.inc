/* runtime/ws_backdrop.c: more room generators (included after ws_backdrop_rooms.inc; docs/PORT.md "More rooms with
 * picture strips").  The same rules: every texel from the user's picture at run time, integers only, position
 * hashes, a structure depends on where it is and not on the strip width; the tables hold coordinates only. */

/* ================================================================== a 2-D quilter (rq_quilt)
 * Fills rows [y0, y1) of the canvas (cv, vb_ow columns, X = 1.. outwards) block by block: block columns from the join
 * outwards, each top to bottom, so a wider strip starts with the same blocks.  A block (BW x BH, plus OV columns of
 * overlap inwards and OT rows above) is a window of the source image rq_src (any position whose texels all pass
 * rq_ok, on a grid of 2), the one whose overlap with what is already there (the picture's columns at the join, given
 * by rq_ctx, or the canvas) differs least; among those within 1/8 of the best one by a position hash; windows near
 * where they go (a copy of the picture next to itself) or near the last ones used are penalised.  Pasted along
 * minimum-error cuts (vertical through the column overlap, horizontal through the row overlap); the texels are never
 * mirrored (a window keeps its left / right order).  rq_map gets each canvas texel's source (y * PW + x). */
static Rgb (*rq_src)[PW];                                /* the source (any space: raw texels or texels over light) */
static int (*rq_ok)(int x, int y);                      /* may a source texel be copied */
/* the picture's texel at the join in rq_src's space (0: none) */
static int (*rq_ctx)(int side, int x, int y, Rgb *c);
static u8 *rq_have;                                      /* canvas texels filled */
static int *rq_map;
/* Reads a known pixel: from the picture, or from the part of the strip done so far. */
static int rq_get(int side, int wx, int y, Rgb *c)
{
    if (y < 0 || y >= PH) return 0;
    if (wx >= 0 && wx < PW) return rq_ctx(side, wx, y, c);
    if (!vb_in(side, wx, y) || !rq_have[(size_t)y * vb_ow + vb_X(side, wx) - 1]) return 0;
    *c = *vb_px(side, wx, y);
    return 1;
}
/* source box [sx0, sx1) x [sy0, sy1); dy: windows at most dy rows off (-1: anywhere) */
typedef struct { short y0, y1, BW, BH, OV, OT, sx0, sx1, sy0, sy1, dy; } RqBand;
static int (*rq_quilt__cand);
static int (*rq_quilt__em)[VB_MAXW];
static int (*rq_quilt__errs);
static int (*rq_quilt__ev)[VB_MAXW];
/* Fills a band of the strip with overlapping pieces of the picture, joined along the path of least difference. */
static void rq_quilt(int side, const RqBand *b, int seed)
{
    int W = b->BW + b->OV,
        nbk = 0,
        used[4] = { -999, -999, -999, -999 };
    static int ncand;
    int (*const cand) = rq_quilt__cand;
    static int path[VB_MAXH], tcut[VB_MAXW];
    int (*const em)[VB_MAXW] = rq_quilt__em;
    int (*const errs) = rq_quilt__errs;
    ncand = 0;
    for (int sy = b->sy0; sy + b->BH + b->OT <= b->sy1; sy += 2)
        for (int sx = b->sx0; sx + W <= b->sx1; sx += 2) {
            int ok = 1;
            for (int y = 0; y < b->BH + b->OT && ok; y++)
                for (int j = 0; j < W; j++)
                    if (!rq_ok(sx + j, sy + y)) {
                        ok = 0;
                        break;
                    }
            if (ok) cand[ncand++] = sy * PW + sx;
        }
    if (!ncand) return;
    VbTgt *tg = (VbTgt *)malloc(sizeof *tg * VB_MAXH * VB_MAXW);   /* (speed: the target texels, the same for every
                                                                      candidate; the same sums) */
    for (int X0 = 1; X0 <= vb_ow; X0 += b->BW)
        for (int yb = b->y0; yb < b->y1; yb += b->BH) {
            int H = b->BH + b->OT,
                ytop = yb - b->OT,
                bh = yb + b->BH > b->y1 ? b->y1 - yb : b->BH;
            /* the window's picture columns: [wx0, wx0 + W), the new ones the BW outer ones */
            int wx0 = side ? PW - 1 + X0 - b->OV : -(X0 + b->BW - 1),
                mn = 1 << 30,
                nc = 0,
                k,
                pick = -1,
                nt = 0;
            if (tg && H <= VB_MAXH && W <= VB_MAXW)
                for (int y = 0; y < H; y++)
                    for (int j = 0; j < W; j++) {
                        int ov = side ? j < b->OV : j >= b->BW;
                        Rgb o;
                        if (!ov && y >= b->OT) continue;
                        if (!rq_get(side, wx0 + j, ytop + y, &o)) continue;
                        tg[nt].y = (short)y;
                        tg[nt].j = (short)j;
                        tg[nt].o = o;
                        nt++;
                    }
            else nt = -1;
            for (int c = 0; c < ncand; c++) {
                int sx = cand[c] % PW,
                    sy = cand[c] / PW,
                    n = 0;
                long long e = 0;
                if (b->dy >= 0 && (sy - ytop > b->dy || ytop - sy > b->dy)) {
                    errs[c] = -1;
                    continue;
                }
                if (nt >= 0) {
                    for (int i = 0; i < nt; i++) e += vb_d2(tg[i].o, rq_src[sy + tg[i].y][sx + tg[i].j]);
                    n = nt;
                } else
                    for (int y = 0; y < H; y++)
                        for (int j = 0; j < W; j++) {
                            int ov = side ? j < b->OV : j >= b->BW;
                            Rgb o, s;
                            if (!ov && y >= b->OT) continue;
                            if (!rq_get(side, wx0 + j, ytop + y, &o)) continue;
                            s = rq_src[sy + y][sx + j];
                            e += vb_d2(o, s);
                            n++;
                        }
                e = n ? e * 64 / n : 0;
                {
                    int d = sx - wx0;
                    if (d < 0) d = -d;
                    if (d < 64) e += e / 2 + 2000;           /* (no copy of the picture next to itself) */
                    for (int u = 0; u < 4; u++) {
                        int dx = sx - used[u] % PW,
                            dy = sy - used[u] / PW;
                        if (dx < 0) dx = -dx;
                        if (dy < 0) dy = -dy;
                        if (used[u] >= 0 && dx < W && dy < H) e += e / 2 + 2000;
                    }
                }
                errs[c] = (int)(e > (1 << 29) ? (1 << 29) : e);
                if (errs[c] < mn) mn = errs[c];
            }
            for (int c = 0; c < ncand; c++) if (errs[c] >= 0 && errs[c] <= mn + mn / 8) nc++;
            if (!nc) {
                nbk++;
                continue;
            }
            k = (int)(hash3(side * 977 + nbk, X0, seed) % (u32)nc);
            for (int c = 0; c < ncand && pick < 0; c++)
                if (errs[c] >= 0 && errs[c] <= mn + mn / 8 && k-- == 0)
                    pick = c;
            {
                int sx = cand[pick] % PW,
                    sy = cand[pick] / PW,
                    j0 = side ? 0 : b->BW,
                    vc[VB_MAXH];
                used[nbk % 4] = cand[pick];
                for (int y = 0; y < H; y++)
                    for (int j = 0; j < W; j++) {
                        Rgb o;
                        em[y][j] = rq_get(side, wx0 + j, ytop + y, &o) ? vb_d2(o, rq_src[sy + y][sx + j]) : 0;
                    }
                {
                    int (*const ev)[VB_MAXW] = rq_quilt__ev;
                    for (int y = 0; y < H; y++) for (int j = 0; j < b->OV; j++) ev[y][j] = em[y][j0 + j];
                    vb_cutpath(ev, H, b->OV, 1, path);
                    for (int y = 0; y < H; y++) vc[y] = j0 + path[y];
                }
                for (int j = 0; j < W; j++) tcut[j] = 0;
                if (b->OT > 0) vb_cutpath(em, b->OT, W, 0, tcut);
                for (int y = 0; y < b->OT + bh; y++)
                    for (int j = 0; j < W; j++) {
                        int tx = wx0 + j,
                            yy = ytop + y;
                        Rgb o;
                        if ((tx >= 0 && tx < PW) || yy < 0 || yy >= PH || !vb_in(side, tx, yy)) continue;
                        /* (the old side of the cut) */
                        if (side ? j < vc[y] : j > vc[y]) { if (rq_get(side, tx, yy, &o)) continue; }
                        if (y < tcut[j] && rq_get(side, tx, yy, &o)) continue;
                        {
                            size_t i = (size_t)yy * vb_ow + vb_X(side, tx) - 1;
                            cv[i] = rq_src[sy + y][sx + j];
                            rq_have[i] = 1;
                            if (rq_map) rq_map[i] = (sy + y) * PW + sx + j;
                        }
                    }
            }
            nbk++;
        }
    free(tg);
}

/* ================================================================== the rows --zoom-out shows over and under a
 * quilted room (zq_quilt)
 * The same quilter turned a quarter: the HL_ZT rows over the frame's first row and the HL_ZB under its last one, all
 * the frame's columns (the strips' too), block rows from the frame outwards, each left to right.  A block's window
 * overlaps OT rows of what is already there on the frame's side (the frame's own rows, given by zq_ctx in rq_src's
 * space, or the row of blocks before) and OV columns of the block on its left; picked and cut as rq_quilt does (the
 * frame's rows are never written).  The rows are kept with the strips in the cache (hl_xs / hl_xc, the Iron Castle
 * hall's arrays: the same shape). */
static Rgb *zq_cv;                                       /* HL_ZR rows of zq_w columns, frame column -zq_pad first */
static u8 *zq_hv;
static int zq_w, zq_pad;
static int (*zq_ctx)(int x, int y, Rgb *c);              /* the frame's texel at column x, row y (0: none) */
static void zq_close(void)
{
    free(zq_cv);
    free(zq_hv);
    zq_cv = 0;
    zq_hv = 0;
}
/* Reserves the canvas for the rows above and below the picture; returns 0 without memory. */
static int zq_open(int pad)
{
    zq_pad = pad;
    zq_w = PW + 2 * pad;
    zq_cv = calloc((size_t)HL_ZR * zq_w, sizeof *zq_cv);
    zq_hv = calloc((size_t)HL_ZR * zq_w, 1);
    if (zq_cv && zq_hv) return 1;
    zq_close();
    return 0;
}
static int zq_at(int x, int y)                           /* the canvas index of frame column x, row y, or -1 */
{
    if (x < -zq_pad || x >= PW + zq_pad || y < -HL_ZT || y >= PH + HL_ZB || (y >= 0 && y < PH)) return -1;
    return (y < 0 ? y + HL_ZT : y - PH + HL_ZT) * zq_w + x + zq_pad;
}
/* Reads a known pixel of the zoomed out image: the picture, its strips or the rows done so far. */
static int zq_get(int x, int y, Rgb *c)
{
    int i;
    if (y >= 0 && y < PH) return x >= -zq_pad && x < PW + zq_pad ? zq_ctx(x, y, c) : 0;
    i = zq_at(x, y);
    if (i < 0 || !zq_hv[i]) return 0;
    *c = zq_cv[i];
    return 1;
}
/* (the blocks whose first column is in [xa, xb)) */
static void zq_quilt(int up, const RqBand *b, int seed, int xa, int xb)
{
    int W = b->BW + b->OV,
        H = b->BH + b->OT,
        lim = up ? HL_ZT : HL_ZB,
        nbk = 0,
        ncand = 0,
        used[32];
    int (*const cand) = rq_quilt__cand;
    static int path[VB_MAXH], tcut[VB_MAXW];
    int (*const em)[VB_MAXW] = rq_quilt__em;
    int (*const ev)[VB_MAXW] = rq_quilt__ev;
    int (*const errs) = rq_quilt__errs;
    VbTgt *tg;
    if (H > VB_MAXH || W > VB_MAXW) return;
    for (int u = 0; u < 32; u++) used[u] = -1;
    for (int sy = b->sy0; sy + H <= b->sy1; sy += 2)
        for (int sx = b->sx0; sx + W <= b->sx1; sx += 2) {
            int ok = 1;
            for (int y = 0; y < H && ok; y++)
                for (int j = 0; j < W; j++)
                    if (!rq_ok(sx + j, sy + y)) {
                        ok = 0;
                        break;
                    }
            if (ok) cand[ncand++] = sy * PW + sx;
        }
    if (!ncand) return;
    tg = (VbTgt *)malloc(sizeof *tg * H * W);
    if (!tg) return;
    for (int tier = 0; tier * b->BH < lim; tier++) {
        /* the window's rows: [wy0, wy0 + H), the overlap its OT rows on the frame's side */
        int wy0 = up ? -(tier + 1) * b->BH : PH + tier * b->BH - b->OT;
        for (int X0 = -zq_pad; X0 < PW + zq_pad; X0 += b->BW) {
            int wx0 = X0 - b->OV,
                mn = 1 << 30,
                nc = 0,
                k,
                pick = -1,
                nt = 0,
                sx, sy,
                vc[VB_MAXH];
            if (X0 < xa || X0 >= xb) continue;
            for (int y = 0; y < H; y++)
                for (int j = 0; j < W; j++) {
                    Rgb o;
                    if (j >= b->OV && (up ? y < b->BH : y >= b->OT)) continue;
                    if (!zq_get(wx0 + j, wy0 + y, &o)) continue;
                    tg[nt].y = (short)y;
                    tg[nt].j = (short)j;
                    tg[nt].o = o;
                    nt++;
                }
            for (int c = 0; c < ncand; c++) {
                long long e = 0;
                int dx, dy;
                sx = cand[c] % PW;
                sy = cand[c] / PW;
                for (int i = 0; i < nt; i++) e += vb_d2(tg[i].o, rq_src[sy + tg[i].y][sx + tg[i].j]);
                e = nt ? e * 64 / nt : 0;
                dx = abs(sx - wx0);
                dy = abs(sy - wy0);
                if (dx < 64 && dy < 64) e += e / 2 + 2000;   /* (no copy of the picture next to itself) */
                /* (the last windows again: the four before as rq_quilt, the 32 before when nearly the same one - a
                   band is many blocks from few windows, and a few bland ones would come back in turns) */
                for (int u = 0; u < 32; u++) {
                    if (used[u] < 0) continue;
                    dx = abs(sx - used[u] % PW);
                    dy = abs(sy - used[u] / PW);
                    if (dx < W / 2 && dy < H / 2) e += e + 4000;
                    else if (u < 4 && dx < W && dy < H) e += e / 2 + 2000;
                }
                errs[c] = (int)(e > (1 << 29) ? (1 << 29) : e);
                if (errs[c] < mn) mn = errs[c];
            }
            for (int c = 0; c < ncand; c++) if (errs[c] <= mn + mn / 8) nc++;
            k = (int)(hash3(up * 977 + nbk, X0, seed) % (u32)nc);
            for (int c = 0; c < ncand && pick < 0; c++)
                if (errs[c] <= mn + mn / 8 && k-- == 0)
                    pick = c;
            sx = cand[pick] % PW;
            sy = cand[pick] / PW;
            for (int u = 31; u > 0; u--) used[u] = used[u - 1];   /* (the newest first) */
            used[0] = cand[pick];
            nbk++;
            for (int y = 0; y < H; y++)
                for (int j = 0; j < W; j++) {
                    Rgb o;
                    em[y][j] = zq_get(wx0 + j, wy0 + y, &o) ? vb_d2(o, rq_src[sy + y][sx + j]) : 0;
                }
            for (int y = 0; y < H; y++) for (int j = 0; j < b->OV; j++) ev[y][j] = em[y][j];
            vb_cutpath(ev, H, b->OV, 1, path);
            for (int y = 0; y < H; y++) vc[y] = path[y];
            /* (the cut through the row overlap: its rows counted from the frame's side) */
            for (int q = 0; q < b->OT; q++) for (int j = 0; j < W; j++) ev[q][j] = em[up ? H - 1 - q : q][j];
            vb_cutpath(ev, b->OT, W, 0, tcut);
            for (int y = 0; y < H; y++)
                for (int j = 0; j < W; j++) {
                    int i = zq_at(wx0 + j, wy0 + y),
                        q = up ? H - 1 - y : y;
                    Rgb o;
                    if (i < 0) continue;
                    if ((j < vc[y] || q < tcut[j]) && zq_get(wx0 + j, wy0 + y, &o)) continue;   /* (the old side) */
                    zq_cv[i] = rq_src[sy + y][sx + j];
                    zq_hv[i] = 1;
                }
        }
    }
    free(tg);
}

/* --- a quilted room's rows from start to end (zr_*): the light wanted at every place (zr_l: every frame column, from
   the HL_ZT rows over the frame to the HL_ZB under it), the wall quilted over its light (zq_quilt, the room's
   calls), lit, matched to the frame next to it (zr_lit), the room's own things over it, and stored (zr_store). */
static short *zr_l;
#define ZR_L(x, y) zr_l[(size_t)((y) + HL_ZT) * zq_w + (x) + zq_pad]
static short (*zr_lf)[PW];                               /* the picture wall's light (0: none) */
static Rgb (*zr_alb)[PW];                                /* its texels over that light (x 128) */
static int (*zr_excl)(int x, int y);                     /* no wall at frame column x, row y (any place): the stair, a sconce */
static int zr_raw(int x, int y, Rgb *c)                  /* the frame's wall texel (0: none) */
{
    if (y < 0 || y >= PH || zr_excl(x, y)) return 0;
    if (x >= 0 && x < PW) {
        if (!zr_lf[y][x]) return 0;
        *c = rgb15(pic[y][x]);
    } else *c = rgb15(strip[(size_t)y * 2 * zq_pad + (x < 0 ? zq_pad + x : zq_pad + x - PW)]);
    return 1;
}
/* Reads a context pixel with its light taken out. */
static int zr_ctx(int x, int y, Rgb *c)
{
    int l = ZR_L(x, y);
    if (l <= 0 || !zr_raw(x, y, c)) return 0;
    if (x >= 0 && x < PW) *c = zr_alb[y][x];
    else {
        c->r = c->r * 128 / l;
        c->g = c->g * 128 / l;
        c->b = c->b * 128 / l;
    }
    return 1;
}
static int zr_own;
/* Frees what zr_open and its steps reserved. */
static void zr_close(void)
{
    free(zr_l);
    zr_l = 0;
    if (zr_own) {
        free(zr_lf);
        free(zr_alb);
        zr_lf = 0;
        zr_alb = 0;
        zr_own = 0;
    }
    zq_close();
}
/* Reserves the canvas and the light map of the zoomed out rows. */
static int zr_open(int pad)
{
    if (!zq_open(pad)) return 0;
    zr_l = (short *)calloc((size_t)(HL_ZT + PH + HL_ZB) * zq_w, sizeof *zr_l);
    if (!zr_l) {
        zq_close();
        return 0;
    }
    zq_ctx = zr_ctx;
    return 1;
}
static int zr_row(int y, int x)                          /* the picture's light on row y by column x, gaps bridged */
{
    int xa = x, xb = x, la, lb;
    if (zr_lf[y][x]) return zr_lf[y][x];
    while (xa > 0 && !zr_lf[y][xa]) xa--;
    while (xb < PW - 1 && !zr_lf[y][xb]) xb++;
    la = zr_lf[y][xa];
    lb = zr_lf[y][xb];
    if (!la) return lb;
    if (!lb) return la;
    return la + (lb - la) * (x - xa) / (xb - xa);
}
/* The light over and under the picture's own columns.  Under it: its last row's.  Over it: its first row's, less
   and less the column's own (its mean over more columns the further up, or a light or dark column would run to the
   top); and when the top row cuts a sconce's glow (flame (fx, fy); fx < 0: none), that glow taken out of the first
   row and put back round the flame, by its distance (the glow's profile: the wall's light on the flame's row, gs
   columns a step, over its light 48 columns off). */
static void zr_piclight(int fx, int fy, int gs)
{
    int G[64];
    for (int d = 0; d < 64; d++) {
        int xa = clampi(fx + gs * d, 0, PW - 1),
            xb = clampi(fx + gs * 48, 0, PW - 1);
        G[d] = fx >= 0 && d < 48 && zr_row(fy, xa) > zr_row(fy, xb) ? zr_row(fy, xa) - zr_row(fy, xb) : 0;
    }
    for (int d = 62; d >= 0; d--) if (G[d] < G[d + 1]) G[d] = G[d + 1];   /* (falling outwards) */
    for (int x = 0; x < PW; x++) {
        int lb = zr_row(PH - 1, x);
        for (int y = -HL_ZT; y < PH + HL_ZB; y++) {
            int l;
            if (y >= 0 && y < PH) l = zr_lf[y][x];
            else if (y >= PH) l = lb;
            else {
                int d = isqrt_i((x - fx) * (x - fx) + (y - fy) * (y - fy)),
                    r = clampi(-y, 0, 48),
                    sm = 0,
                    nm = 0;
                for (int i = x - r; i <= x + r; i++) {
                    int xi = clampi(i, 0, PW - 1),
                        di = isqrt_i((xi - fx) * (xi - fx) + fy * fy);
                    sm += zr_row(0, xi) - (fx >= 0 && di < 64 ? G[di] : 0);
                    nm++;
                }
                l = sm / nm + (fx >= 0 && d < 64 ? G[d] : 0);
                if (l < 4) l = 4;
            }
            ZR_L(x, y) = (short)l;
        }
    }
}
/* For a room whose generator has no light of its own: the frame's light measured (the luminance of its wall texels,
   picture and strips, averaged over 17 x 17, zr_excl's left out), the picture's texels over it (zr_lf / zr_alb, made
   here and freed by zr_close), and the light of the rows over and under as zr_piclight's without a flame, on every
   frame column: 1 when made. */
static int zr_framelight(void)
{
    int W = zq_w,
        pad = zq_pad;
    int *S = (int *)calloc((size_t)(PH + 1) * (W + 1), sizeof *S),
        *C = (int *)calloc((size_t)(PH + 1) * (W + 1), sizeof *C);
    zr_lf = malloc(sizeof *zr_lf * PH);
    zr_alb = malloc(sizeof *zr_alb * PH);
    zr_own = 1;
    if (!S || !C || !zr_lf || !zr_alb) {
        free(S);
        free(C);
        return 0;
    }
    for (int y = 0; y < PH; y++)                         /* (zr_raw reads zr_lf: every picture texel counts here) */
        for (int x = 0; x < PW; x++) zr_lf[y][x] = 1;
    for (int y = 0; y < PH; y++)
        for (int i = 0; i < W; i++) {
            Rgb k;
            int m = zr_raw(i - pad, y, &k);
            S[(y + 1) * (W + 1) + i + 1] = S[y * (W + 1) + i + 1] + S[(y + 1) * (W + 1) + i] - S[y * (W + 1) + i]
                                           + (m ? lum(k) : 0);
            C[(y + 1) * (W + 1) + i + 1] = C[y * (W + 1) + i + 1] + C[(y + 1) * (W + 1) + i] - C[y * (W + 1) + i] + m;
        }
    for (int y = 0; y < PH; y++)
        for (int i = 0; i < W; i++) {
            int x0 = i - 8 < 0 ? 0 : i - 8,
                x1 = i + 9 > W ? W : i + 9,
                y0 = y - 8 < 0 ? 0 : y - 8,
                y1 = y + 9 > PH ? PH : y + 9;
            int sm = S[y1 * (W + 1) + x1] - S[y0 * (W + 1) + x1] - S[y1 * (W + 1) + x0] + S[y0 * (W + 1) + x0],
                c = C[y1 * (W + 1) + x1] - C[y0 * (W + 1) + x1] - C[y1 * (W + 1) + x0] + C[y0 * (W + 1) + x0],
                l = c >= 16 ? (sm / c > 4 ? sm / c : 4) : 0,
                x = i - pad;
            ZR_L(x, y) = (short)l;
            if (x >= 0 && x < PW) {
                Rgb k = rgb15(pic[y][x]);
                int d = l ? l : 64;
                zr_lf[y][x] = (short)l;
                zr_alb[y][x].r = k.r * 128 / d;
                zr_alb[y][x].g = k.g * 128 / d;
                zr_alb[y][x].b = k.b * 128 / d;
            }
        }
    free(S);
    free(C);
    for (int up = 0; up < 2; up++) {                     /* the edge rows' light, gaps bridged along the row */
        int ye = up ? 0 : PH - 1,
            last = 0;
        short *e = (short *)malloc(sizeof *e * W);
        if (!e) return 0;
        for (int i = 0; i < W; i++) e[i] = ZR_L(i - pad, ye);
        for (int i = 0; i < W; i++) {
            if (e[i]) last = e[i];
            else e[i] = (short)last;
        }
        for (int i = W - 1, nx = 0; i >= 0; i--) {
            if (e[i]) nx = e[i];
            else e[i] = (short)(nx ? nx : 32);
        }
        for (int i = 0; i < W; i++)
            for (int j = 0; j < (up ? HL_ZT : HL_ZB); j++) {
                int r = up ? clampi(j + 1, 0, 48) : 0,
                    sm = 0,
                    nm = 0;
                for (int q = i - r; q <= i + r; q++) {
                    sm += e[clampi(q, 0, W - 1)];
                    nm++;
                }
                ZR_L(i - pad, up ? -1 - j : PH + j) = (short)(sm / nm > 4 ? sm / nm : 4);
            }
        free(e);
    }
    return 1;
}
/* Fills the light map over the strips with the light that the room's own function gives. */
static void zr_striplight(int side, int (*want)(int side, int X, int y))
{
    for (int X = 1; X <= zq_pad; X++)
        for (int y = -HL_ZT; y < PH + HL_ZB; y++) ZR_L(side ? PW - 1 + X : -X, y) = (short)want(side, X, y);
}
/* Fills in the light where it was not measured, by spreading it from the known pixels. */
static void zr_lit(void)
{
    int pad = zq_pad;
    short *kk = (short *)malloc(sizeof *kk * 2 * zq_w * 2);
    for (int i = 0; i < HL_ZR * zq_w; i++) {             /* lit */
        int x = i % zq_w - pad,
            q = i / zq_w,
            l = ZR_L(x, q < HL_ZT ? q - HL_ZT : PH + q - HL_ZT);
        Rgb *p = &zq_cv[i];
        p->r = clampi(p->r * l / 128, 0, 255);
        p->g = clampi(p->g * l / 128, 0, 255);
        p->b = clampi(p->b * l / 128, 0, 255);
    }
    /* the wall's contrast next to the frame (as rw_contrast): per column, the spread of the rows' luminance (their
       first 16, 33 columns) onto the frame's (its 24 rows next to them), x 0.6 .. x 1.25, fading from 16 rows to
       56 - the strips' wall is softer than the picture's, and the rows over it would stand out along the join */
    for (int up = 0; kk && up < 2; up++)
        for (int x = -pad; x < PW + pad; x++) {
            long long s[2] = { 0, 0 },
                      q[2] = { 0, 0 };
            int n[2] = { 0, 0 };
            for (int xx = x - 16; xx <= x + 16; xx++)
                for (int i = 0; i < 24; i++) {
                    int yz = up ? -1 - i : PH + i,
                        j = i < 16 ? zq_at(xx, yz) : -1,
                        l;
                    Rgb a;
                    if (xx >= -pad && xx < PW + pad && zr_raw(xx, up ? i : PH - 1 - i, &a)) {
                        l = lum(a);
                        s[0] += l;
                        q[0] += l * l;
                        n[0]++;
                    }
                    if (j >= 0 && !zr_excl(xx, yz)) {
                        l = lum(zq_cv[j]);
                        s[1] += l;
                        q[1] += l * l;
                        n[1]++;
                    }
                }
            kk[(up * zq_w + x + pad) * 2] = 256;
            kk[(up * zq_w + x + pad) * 2 + 1] = (short)(n[1] ? s[1] / n[1] : 0);
            if (n[0] > 64 && n[1] > 64) {
                long long v0 = q[0] / n[0] - (s[0] / n[0]) * (s[0] / n[0]),
                          v1 = q[1] / n[1] - (s[1] / n[1]) * (s[1] / n[1]);
                if (v0 > 0 && v1 > 0)
                    kk[(up * zq_w + x + pad) * 2] = (short)clampi(isqrt_i((int)(v0 * 65536 / v1)), 154, 320);
            }
        }
    for (int up = 0; kk && up < 2; up++)
        for (int x = -pad; x < PW + pad; x++) {
            int k = kk[(up * zq_w + x + pad) * 2],
                m = kk[(up * zq_w + x + pad) * 2 + 1];
            for (int i = 0; i < (up ? 56 : HL_ZB); i++) {
                Rgb *p = &zq_cv[zq_at(x, up ? -1 - i : PH + i)];
                int w = i < 16 ? 256 : (56 - i) * 256 / 40,
                    l = lum(*p),
                    t;
                if (l <= 0) continue;
                t = m + (l - m) * (256 + (k - 256) * w / 256) / 256;
                if (t < 0) t = 0;
                p->r = clampi(p->r * t / l, 0, 255);
                p->g = clampi(p->g * t / l, 0, 255);
                p->b = clampi(p->b * t / l, 0, 255);
            }
        }
    free(kk);
    /* the join: per column, the rows' first 8 (9 columns) onto the frame's 8 next to them, fading over 40 rows */
    for (int up = 0; up < 2; up++)
        for (int x = -pad; x < PW + pad; x++) {
            int s[2][3] = { { 0 } },
                n[2] = { 0, 0 },
                dl[3];
            for (int xx = x - 4; xx <= x + 4; xx++)
                for (int i = 0; i < 8; i++) {
                    int yf = up ? i : PH - 1 - i,
                        yz = up ? -1 - i : PH + i,
                        j = zq_at(xx, yz);
                    Rgb a;
                    if (j < 0 || zr_excl(xx, yz) || !zr_raw(xx, yf, &a)) continue;
                    s[0][0] += a.r;
                    s[0][1] += a.g;
                    s[0][2] += a.b;
                    n[0]++;
                    a = zq_cv[j];
                    s[1][0] += a.r;
                    s[1][1] += a.g;
                    s[1][2] += a.b;
                    n[1]++;
                }
            if (n[0] < 24) continue;
            for (int c = 0; c < 3; c++) dl[c] = s[0][c] / n[0] - s[1][c] / n[1];
            for (int i = 0; i < (up ? 40 : HL_ZB); i++) {
                int j = zq_at(x, up ? -1 - i : PH + i),
                    w = i < 8 ? 256 : (40 - i) * 8;
                Rgb *p = &zq_cv[j];
                p->r = clampi(p->r + dl[0] * w / 256, 0, 255);
                p->g = clampi(p->g + dl[1] * w / 256, 0, 255);
                p->b = clampi(p->b + dl[2] * w / 256, 0, 255);
            }
        }
    /* the join's own row: the rows' first one onto the frame's edge row (their difference over 5 columns), fading
       over 4 rows - the windows only meet the frame along a straight row, which showed as a line on a rough wall */
    for (int up = 0; up < 2; up++) {
        static const short JW[4] = { 179, 115, 64, 26 };
        short (*dj)[3] = malloc(sizeof *dj * zq_w);
        if (!dj) break;
        for (int x = -pad; x < PW + pad; x++) {
            int s[3] = { 0, 0, 0 },
                n = 0;
            for (int xx = x - 2; xx <= x + 2; xx++) {
                int yz = up ? -1 : PH,
                    j = zq_at(xx, yz);
                Rgb a;
                if (j < 0 || zr_excl(xx, yz) || !zr_raw(xx, up ? 0 : PH - 1, &a)) continue;
                s[0] += a.r - zq_cv[j].r;
                s[1] += a.g - zq_cv[j].g;
                s[2] += a.b - zq_cv[j].b;
                n++;
            }
            for (int c = 0; c < 3; c++) dj[x + pad][c] = (short)(n ? s[c] / n : 0);
        }
        for (int x = -pad; x < PW + pad; x++)
            for (int i = 0; i < 4; i++) {
                Rgb *p = &zq_cv[zq_at(x, up ? -1 - i : PH + i)];
                p->r = clampi(p->r + dj[x + pad][0] * JW[i] / 256, 0, 255);
                p->g = clampi(p->g + dj[x + pad][1] * JW[i] / 256, 0, 255);
                p->b = clampi(p->b + dj[x + pad][2] * JW[i] / 256, 0, 255);
            }
        free(dj);
    }
}
/* a flame the picture's top cuts (at (fx, fy)), closed with the texels of the same sconce (sx, sy) further on */
static void zr_flame(int fx, int fy, int sx, int sy)
{
    for (int y = -HL_ZT; y < 0; y++)
        for (int x = 0; x < PW; x++) {
            int d = isqrt_i(((x - fx) * (x - fx) + (y - fy) * (y - fy)) * 16),
                xs = x + sx,
                ys = y + sy;
            Rgb *p = &zq_cv[zq_at(x, y)];
            if (d < 24 * 4 && xs >= 0 && xs < PW && ys >= 0 && ys < PH)
                *p = mix(*p, rgb15(pic[ys][xs]), d <= 12 * 4 ? 256 : (24 * 4 - d) * 256 / (12 * 4));
        }
}
/* Writes the finished rows, with their light and the staircase on top. */
static void zr_store(int (*stair)(int x, int y, Rgb *o))
{
    int pad = zq_pad;
    for (int q = 0; q < HL_ZR; q++) {
        int y = q < HL_ZT ? q - HL_ZT : PH + q - HL_ZT;
        for (int x = -pad; x < PW + pad; x++) {
            Rgb c = zq_cv[(size_t)q * zq_w + x + pad], o;
            u16 t;
            if (stair && stair(x, y, &o)) c = o;
            t = quant(c);
            if (x < 0) hl_xs[(size_t)q * 2 * pad + pad + x] = t;
            else if (x >= PW) hl_xs[(size_t)q * 2 * pad + pad + x - PW] = t;
            else hl_xc[q][x] = t;
        }
    }
}

/* ================================================================== AREA09 s5, the brick wall with the staircase
 * (gen_st, ws_backdrop_rooms.inc): its rows with --zoom-out (docs/PORT.md "Zoom out").  The bricks quilted on their
 * texels over their light, each side of the stair from its own wall (the lit wall over the rail, the wall in the
 * stair's shadow under the stringer); the light as the strips' (st_want), over the picture its first row's with the
 * top sconce's glow going on round its flame, and that flame, which the top cuts, closed with the next sconce's
 * texels (62 columns left, 36 rows down: the two sconces matched).  The stair goes on by four steps, (90, 55), as
 * in the strips, with their light per row of its cross-section (st_g). */
#define ST_ZFX 209                                       /* the top sconce's flame */
#define ST_ZFY 7
static Rgb (*st_zalb)[PW];
/* Tells whether a point must not be used as a source when zooming out (brick wall with the staircase). */
static int st_zexcl(int x, int y) { return x >= 0 && x < PW && y >= 0 && y < PH ? vb_excl(x, y) : st_exf(x, y); }
/* Tells whether a pixel can be a source for the lit part, above the staircase. */
static int st_zok_lit(int x, int y) { return !vb_excl(x, y) && st_lf[y][x] && st_t16(x, y) < -48 * 16; }
/* Tells whether a pixel can be a source for the dark part, under the staircase. */
static int st_zok_dark(int x, int y) { return !vb_excl(x, y) && st_lf[y][x] && st_t16(x, y) > st_h16(x) + 48 * 16; }
/* Light that a pixel of the zoomed out image should have. */
static int st_zwant(int side, int X, int y) { return st_want(side, X, side ? y : clampi(y, 0, PH - 1)); }
/* Continues the staircase above and below the picture. */
static int st_zstair(int x, int y, Rgb *o)
{
    int side = y < 0,
        k = 1,
        xs, ys, t;
    if (!st_band(x, y)) return 0;
    while ((side ? x - ST_PX * k > 300 : x + ST_PX * k < 8) && k < 12) k++;
    while (k < 12 && !st_src(side, x, y, k, &xs, &ys)) k++;
    if (k == 12) return 0;
    *o = st_xfade(side, x, y, k, xs, rgb15(pic[ys][xs]));
    t = clampi(st_t16(x, y) / 16, 0, 71);
    o->r = clampi(o->r * st_g[side][t][0] / 256, 0, 255);
    o->g = clampi(o->g * st_g[side][t][1] / 256, 0, 255);
    o->b = clampi(o->b * st_g[side][t][2] / 256, 0, 255);
    return 1;
}
static const RqBand ST_ZQ = { 0, 0, 28, 16, 6, 6, 0, PW, 0, PH, -1 };
/* Draws the rows above and below the brick wall with the staircase. */
static void st_zrows(int pad)
{
    st_zalb = malloc(sizeof *st_zalb * PH);
    if (!st_zalb || !zr_open(pad)) {
        free(st_zalb);
        st_zalb = 0;
        return;
    }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            Rgb k = rgb15(pic[y][x]);
            int l = st_lf[y][x] ? st_lf[y][x] : 64;
            st_zalb[y][x].r = k.r * 128 / l;
            st_zalb[y][x].g = k.g * 128 / l;
            st_zalb[y][x].b = k.b * 128 / l;
        }
    zr_lf = st_lf;
    zr_alb = st_zalb;
    zr_excl = st_zexcl;
    zr_piclight(ST_ZFX, ST_ZFY, 1);
    for (int side = 0; side < 2; side++) {
        st_edge(side);
        zr_striplight(side, st_zwant);
    }
    rq_src = st_zalb;
    /* (each side of the stair from its own wall: the stair's rows hide where they meet) */
    rq_ok = st_zok_lit;
    zq_quilt(1, &ST_ZQ, 5911, -pad, 440);
    zq_quilt(0, &ST_ZQ, 5912, -pad, 20);
    rq_ok = st_zok_dark;
    zq_quilt(1, &ST_ZQ, 5913, 440, PW + pad);
    zq_quilt(0, &ST_ZQ, 5914, 20, PW + pad);
    zr_lit();
    zr_flame(ST_ZFX, ST_ZFY, -62, 36);
    zr_store(st_zstair);
    zr_close();
    free(st_zalb);
    st_zalb = 0;
}

/* ================================================================== AREA11 s2, the cave with the brick tower (gen_cv,
 * ws_backdrop_rooms.inc): its rows with --zoom-out.  The tower and the niches stand inside the picture; over it there
 * is only the ceiling's rock and under it the mossy floor, so both are quilted: the ceiling from the picture's rows
 * 0-39, the floor from its rows 190 on left of column 200 (right of it the floor is under the wall's shadow), on
 * their texels over the frame's measured light (zr_framelight). */
static int cv_zexcl(int x, int y) { return x >= 0 && x < PW && y >= 0 && y < PH && vb_excl(x, y); }
/* Tells whether a pixel of the cave can be a source for the rows above. */
static int cv_zok_top(int x, int y) { return !vb_excl(x, y); }
static const RqBand CV_ZQT = { 0, 0, 28, 16, 6, 6, 0, PW, 0, 40, -1 },
                    CV_ZQB = { 0, 0, 28, 16, 6, 6, 0, 200, 190, PH, -1 };
/* Draws the rows above and below the cave with the brick tower. */
static void cv_zrows(int pad)
{
    if (!zr_open(pad)) return;
    zr_excl = cv_zexcl;
    if (zr_framelight()) {
        rq_src = zr_alb;
        rq_ok = cv_zok_top;
        zq_quilt(1, &CV_ZQT, 6911, -pad, PW + pad);
        zq_quilt(0, &CV_ZQB, 6912, -pad, PW + pad);
        zr_lit();
        zr_store(0);
    }
    zr_close();
}

/* ================================================================== AREA09 s3, the treasure hall (gen_th,
 * ws_backdrop_rooms.inc): its rows with --zoom-out.  Everything that runs along the depth (the side walls with their
 * beams, the wall over the beams, the floor, the carpet's edges) maps onto itself under a homothety about the
 * vanishing point, so a row over or under the frame is the frame itself read nearer that point: at (x, y) the texel
 * of vp + ((x, y) - vp) / s.  Over the frame s goes by tiers of x 1.15 (a constant s keeps the plaster's grain the
 * same along and across the lines; an s growing with the row drew it out into streaks), each tier's last 40 % crossing
 * over to the next one's s (no step of tone between tiers).  The back wall is frontal, so the homothety does not hold
 * there: the picture's top shows it between two lines that lean outwards going up (the first column of the darker
 * band beside each corner: 57 + 0.31 y and 262 - 0.31 y), and no ceiling at all.  So over the frame the back wall
 * goes on up by its columns (its first 4 rows' texels, the two bands stretched to their leaning lines, the
 * chandelier's rod with them: the picture's top cuts it), and a ray that would read the back wall reads the wall just
 * outside that line instead.  Under the frame: one homothety of x 1.15 (16 rows). */
#define TH_ZQ 75366                                       /* a tier's scale (x 65536): 1.15 */
#define TH_ZXL 57                                         /* the back wall's bands at the top row: first / last column */
#define TH_ZXR 262
#define TH_ZCL 77                                         /* its corner lines */
#define TH_ZCR 243
#define TH_ZSL 79                                         /* the bands' lean (x 256 per row) */
/* a homothety about a room's vanishing point (zh_*): the frame (picture and strips) read at vp + (p - vp) / s.  The
   back wall, frontal, is kept out: between two lines (zh_xl / zh_xr at the top row, leaning zh_sl per row; x 256) a
   ray is not read, s falls until it reads the wall just outside them. */
static int zh_pad, zh_vx, zh_vy, zh_xl, zh_xr, zh_sl;
static Rgb zh_f(int x, int y)                            /* the frame's texel */
{
    x = clampi(x, -zh_pad, PW + zh_pad - 1);
    y = clampi(y, 0, PH - 1);
    if (x >= 0 && x < PW) return rgb15(pic[y][x]);
    return rgb15(strip[(size_t)y * 2 * zh_pad + (x < 0 ? zh_pad + x : zh_pad + x - PW)]);
}
/* Reads the zoomed out image at a fractional position. */
static Rgb zh_bil(int x256, int y256)
{
    int x0 = x256 >> 8,
        y0 = y256 >> 8;
    return mix(mix(zh_f(x0, y0), zh_f(x0 + 1, y0), x256 & 255), mix(zh_f(x0, y0 + 1), zh_f(x0 + 1, y0 + 1), x256 & 255),
               y256 & 255);
}
/* the frame at scale s (x 65536) for the place (x, y); top: over the frame (the back wall kept out) */
static Rgb zh_ray(int x, int y, long long s, int top)
{
    const int vx = zh_vx,
              vy = zh_vy;
    long long smin = top ? (long long)(vy - y * 256) * 65536 / vy : s;
    int xs, ys;
    if (s < smin) s = smin;
    for (;;) {
        xs = vx + (int)((long long)(x * 256 - vx) * 65536 / s);
        ys = vy + (int)((long long)(y * 256 - vy) * 65536 / s);
        if (!top || s <= smin) break;
        if (xs > zh_xl + zh_sl * ys / 256 - 384 && xs < zh_xr - zh_sl * ys / 256 + 384)
            s = s * 63 / 64 > smin ? s * 63 / 64 : smin;
        else break;
    }
    if (top) {
        if (ys < 0) ys = 0;
        if (x * 256 < vx) {
            if (xs > zh_xl + zh_sl * ys / 256 - 384) xs = zh_xl + zh_sl * ys / 256 - 384;
        } else if (xs < zh_xr - zh_sl * ys / 256 + 384) xs = zh_xr - zh_sl * ys / 256 + 384;
    }
    return zh_bil(xs, ys);
}
/* the tier of row y < 0 (tiers of x q, x 65536): its scale *s0, the next one's *s1, and how far it has crossed over
   to that one (x 256: its last 40 %) */
static int zh_tier(int y, long long q, long long *s0, long long *s1)
{
    long long R = (long long)(zh_vy - y * 256) * 65536 / zh_vy,
              lo = 65536;
    int w;
    *s0 = q;
    while (*s0 < R) {
        lo = *s0;
        *s0 = *s0 * q >> 16;
    }
    *s1 = *s0 * q >> 16;
    w = (int)((R - lo) * 256 / (*s0 - lo));              /* along the tier: 0 next to the frame's side */
    return w > 154 ? (w - 154) * 256 / 102 : 0;
}
/* Draws the rows above and below the treasure hall. */
static void th_zrows(int pad)
{
    const int vy = TH_VY16 * 16,
              zw = PW + 2 * pad;
    Rgb *bf = (Rgb *)malloc(sizeof *bf * HL_ZR * zw);
    if (!bf) return;
    zh_pad = pad;
    zh_vx = TH_VX16 * 16;
    zh_vy = vy;
    zh_xl = TH_ZXL * 256;
    zh_xr = (TH_ZXR + 1) * 256;
    zh_sl = TH_ZSL;
    for (int q = 0; q < HL_ZR; q++) {
        int y = q < HL_ZT ? q - HL_ZT : PH + q - HL_ZT,
            xl = TH_ZXL * 256 + TH_ZSL * y,              /* (x 256) */
            xr = TH_ZXR * 256 - TH_ZSL * y,
            w = 0;
        long long s0 = TH_ZQ,
                  s1 = TH_ZQ;
        if (y < 0) w = zh_tier(y, TH_ZQ, &s0, &s1);
        for (int x = -pad; x < PW + pad; x++) {
            Rgb c;
            if (y < 0 && x * 256 >= xl && x * 256 <= xr) {   /* the back wall: its columns */
                int xs = x,
                    r = (int)(hash3(x, y, 9301) & 3);
                if (x < TH_ZCL) {
                    xs = TH_ZXL + ((x * 256 - xl) * (TH_ZCL - TH_ZXL) + (TH_ZCL * 256 - xl) / 2) / (TH_ZCL * 256 - xl);
                    r &= 1;
                } else if (x > TH_ZCR) {
                    xs = TH_ZXR - ((xr - x * 256) * (TH_ZXR - TH_ZCR) + (xr - TH_ZCR * 256) / 2) / (xr - TH_ZCR * 256);
                    r &= 1;
                } else if (x >= 158 && x <= 162) r = -y & 3;      /* (the rod) */
                else if (x >= 150 && x < 170 && r == 3) r = 1;
                c = rgb15(pic[r][clampi(xs, TH_ZXL, TH_ZXR)]);
            } else {
                c = zh_ray(x, y, s0, y < 0);
                if (w) c = mix(c, zh_ray(x, y, s1, 1), w);
            }
            bf[(size_t)q * zw + x + pad] = c;
        }
    }
    /* the join's tone: per column, the rows' first 3 (9 columns) onto the frame's 3 next to them, carried along the
       line through the vanishing point (the edges between wall, floor and carpet are such lines); over the frame
       fading by 24 rows (the walls' light barely changes along the depth), under it kept (the carpet darkens towards
       the camera: its rows read 13 further in were a step lighter) */
    for (int up = 0; up < 2; up++) {
        short (*dj)[3] = malloc(sizeof *dj * zw);
        if (!dj) break;
        for (int x = -pad; x < PW + pad; x++) {
            int sm[2][3] = { { 0 } },
                n = 0;
            for (int xx = x - 4; xx <= x + 4; xx++)
                for (int i = 0; i < 3; i++) {
                    Rgb f, z;
                    if (xx < -pad || xx >= PW + pad) continue;
                    f = zh_f(xx, up ? i : PH - 1 - i);
                    z = bf[(size_t)(up ? HL_ZT - 1 - i : HL_ZT + i) * zw + xx + pad];
                    sm[0][0] += f.r;
                    sm[0][1] += f.g;
                    sm[0][2] += f.b;
                    sm[1][0] += z.r;
                    sm[1][1] += z.g;
                    sm[1][2] += z.b;
                    n++;
                }
            /* (bounded: where an edge crosses the join half a texel off, the difference is the edge's, not a tone's) */
            for (int c = 0; c < 3; c++)
                dj[x + pad][c] = (short)clampi((sm[0][c] - sm[1][c]) / n, up ? -6 : -20, up ? 6 : 20);
        }
        for (int i = 0; i < (up ? 24 : HL_ZB); i++) {
            int y = up ? -1 - i : PH + i,
                w = up ? (24 - i) * 256 / 24 : 256;
            for (int x = -pad; x < PW + pad; x++) {
                Rgb *p = &bf[(size_t)(up ? HL_ZT - 1 - i : HL_ZT + i) * zw + x + pad];
                int vx = TH_VX16 * 16,
                    ye = up ? -128 : PH * 256 - 128,     /* (the join's row, x 256) */
                    xj = clampi((vx + (int)((long long)(x * 256 - vx) * (ye - vy) / (y * 256 - vy)) + 128) >> 8, -pad,
                                PW + pad - 1);
                p->r = clampi(p->r + dj[xj + pad][0] * w / 256, 0, 255);
                p->g = clampi(p->g + dj[xj + pad][1] * w / 256, 0, 255);
                p->b = clampi(p->b + dj[xj + pad][2] * w / 256, 0, 255);
            }
        }
        free(dj);
    }
    for (int q = 0; q < HL_ZR; q++)
        for (int x = -pad; x < PW + pad; x++) {
            u16 t = quant(bf[(size_t)q * zw + x + pad]);
            if (x < 0) hl_xs[(size_t)q * 2 * pad + pad + x] = t;
            else if (x >= PW) hl_xs[(size_t)q * 2 * pad + pad + x - PW] = t;
            else hl_xc[q][x] = t;
        }
    free(bf);
}

/* ================================================================== AREA02 s5, the Small Strange Room (build_redraw,
 * ws_backdrop.c): its rows with --zoom-out, over the frame only (under it the letterbox stays: the stepping stones
 * hide nearly all the floor along the picture's last rows, nothing to take it from).
 *   - the back wall (frontal, between the room's corners at columns 19.5 and 296.5): its courses stacked.  A course is
 *     16 rows (2 lit rows on top, 11 of stone, 2 in shade, the joint) of blocks 28 columns wide, each course half a
 *     block off the one under it.  The picture's top course lacks its 2 lit rows (made from its first row, x 1.18 and
 *     x 1.08, the next course's own ratio); the courses above are that course again, slid by whole blocks (a different
 *     count each time) inside its clean stretch (columns 92-231: no ivy, no twig);
 *   - the ivy: its curtains and strands hang from above the frame, so every one that crosses the frame's first row
 *     goes on up to the top: per column, its leaves (green texels) from the first row down to where it ends (the
 *     first 4 rows without a leaf, 40 rows at most; the longest of the columns within 8, so a curtain's columns go
 *     together: each at its own length drew it out into threads), laid again and again over the stone, drape over
 *     drape (turned over at the frame's first row they made lozenges with the frame's own);
 *   - the side walls: each goes on by its own period, two courses (32 rows at the corner, x the column's scale, the
 *     column's distance from the vanishing point over the corner's): the frame's texel that many rows under the
 *     place, in the same column - the courses, the blocks' joints and the ivy's drapes as the strips have them.  (A
 *     homothety about the vanishing point, as the treasure hall's, has no line to read for the wedge between each
 *     corner and the highest line of the wall the frame shows, and drew the corner's column out along the lines
 *     next to it.) */
#define SR_ZA0 92                                         /* the top course's clean stretch */
#define SR_ZA1 232
/* Tells whether a colour is ivy green. */
static int sr_zgreen(Rgb c) { return c.g > c.r + 12 && c.g > c.b + 12; }
static Rgb sr_zlit(Rgb c, int k)                         /* a course's lit rows */
{
    c.r = clampi(c.r * k / 256, 0, 255);
    c.g = clampi(c.g * k / 256, 0, 255);
    c.b = clampi(c.b * k / 256, 0, 255);
    return c;
}
/* The floor the picture lacks: the 16 rows under it (the letterbox's) and the floor of the two side strips.  Quilted from
 * the picture's own clean floor (SR_FL: no stone, no ivy, not the flat pebble at 152-158, 184-189).  The floor's colour depends on f = (x - VPX) / (y - VPY) only
 * (draw_floor's notes), so the texels are taken over their colour there (per channel) and given the colour of the place
 * they land on; the windows are enlarged by the ratio of the distances to the horizon.  Tiers of 8 rows from the top
 * down, windows of 24 columns every 16, laid outwards from the picture, each the one that fits best what is there (the
 * rows over it and the 8 columns it shares with its neighbour), cut along the least visible line; a source used before
 * nearby costs more. */
#define SR_Y0 184                                        /* the first tier: over the strips' first floor row */
#define SR_NR (PH + 16 - SR_Y0)
#define SR_X0 96                                         /* columns kept past each edge (the strips' floor: 87 and 64) */
#define SR_CW (PW + 2 * SR_X0)
static Rgb *sr_cv;                                       /* the floor laid, over its mean colour (x 128) */
static u8 *sr_set;                                       /* 1: laid, 2: the picture's (never written) */
static const short SR_FL[4][4] = { { 92, 178, 58, 14 }, { 161, 178, 69, 14 }, { 2, 209, 82, 15 }, { 280, 203, 40, 21 } };   /* x y w h */
#define SR_NF 64                                         /* f -2..2 */
static int sr_fm[SR_NF + 1][3];                          /* the floor's mean colour by f (x 16) */
static int sr_f16(int x, int y) { return clampi(((x * 16 + 8 - VPX16) * 256 / (y * 16 + 8 - VPY16) + 512) , 0, 1023); }
/* Average floor colour at a point, one channel. */
static int sr_mean(int x, int y, int ch)
{
    int f = sr_f16(x, y),
        i = f >> 4;
    return (sr_fm[i][ch] * (16 - (f & 15)) + sr_fm[i + 1][ch] * (f & 15)) / 16;
}
/* One channel of a colour by number. */
static int sr_ch(Rgb c, int k) { return k == 0 ? c.r : k == 1 ? c.g : c.b; }
/* Tells whether a floor pixel is free of objects. */
static int sr_clean(int x, int y)
{
    for (int i = 0; i < 4; i++)
        if (x >= SR_FL[i][0] && x < SR_FL[i][0] + SR_FL[i][2] && y >= SR_FL[i][1] && y < SR_FL[i][1] + SR_FL[i][3]) return 1;
    return y >= 221 && (x < 134 || x > 186);             /* (the frame's last rows, but for the middle stone) */
}
/* the picture's floor texels over their mean colour (x 128), rows SR_AY on (made once: sr_floor) */
#define SR_AY 178
static short (*sr_tab)[PW][3];
/* Reads the floor with its light taken out, at a fractional position. */
static Rgb sr_alb(int x256, int y256)
{
    const short *t = sr_tab[clampi(y256 >> 8, SR_AY, PH - 1) - SR_AY][clampi(x256 >> 8, 0, PW - 1)];
    return (Rgb){ t[0], t[1], t[2] };
}
/* Distance between two colours. */
static int sr_d(Rgb a, Rgb b) { return abs(a.r - b.r) + 2 * abs(a.g - b.g) + abs(a.b - b.b); }
/* one window at column wx: its shared columns are its first (dir 1) or its last ones (dir -1) */
enum { SR_W = 24, SR_S = 16, SR_OV = SR_W - SR_S, SR_TH = 8, SR_USED = 256 };
/* Picks the piece of floor that joins best at a position. */
static void sr_window(int wx, int y0, int dir, short (*used)[2], int *nused)
{
    int bx = 0,
        by = 0,
        bz = 256,
        e[SR_TH][SR_OV],
        cut[SR_TH];
    long long bd = 1LL << 60;
    int nt = 0;
    for (int g = 0; g < 4; g++) {
        int zy = SR_FL[g][1] * 16 + SR_FL[g][3] * 8 - VPY16,
            z = zy * 256 / ((y0 + 4) * 16 - VPY16),      /* source texels per row (x 256) */
            sw = (SR_W * z >> 8) + 1,
            sh = ((SR_TH + 2) * z >> 8) + 1;
        for (int sy = SR_FL[g][1]; sy + sh <= SR_FL[g][1] + SR_FL[g][3]; sy++)
            for (int sx = SR_FL[g][0]; sx + sw <= SR_FL[g][0] + SR_FL[g][2]; sx++) {
                long long d = 0;
                int n = 0;
                for (int j = -2; j < SR_TH; j++) {
                    int q = y0 + j - SR_Y0;
                    if (nt && d * 16 / nt > bd) break;   /* (already worse) */
                    if (q < 0) continue;
                    for (int i = 0; i < SR_W; i++) {
                        int k = q * SR_CW + wx + i + SR_X0;
                        if (wx + i < -SR_X0 || wx + i >= PW + SR_X0 || !sr_set[k]) continue;
                        if (j >= 0 && (dir > 0 ? i >= SR_OV : i < SR_S)) continue;
                        d += sr_d(sr_cv[k], sr_alb(sx * 256 + i * z, sy * 256 + (j + 2) * z));
                        n++;
                    }
                }
                if (!nt) nt = n;                         /* (the same for every source) */
                d = nt ? d * 16 / nt : 0;
                for (int k = 0; k < *nused; k++) {
                    int ax = abs(used[k][0] - sx),
                        ay = abs(used[k][1] - sy);
                    if (ax < 20 && ay < 8) d += (20 - ax) * (8 - ay) * 6;
                }
                if (d < bd) {
                    bd = d;
                    bx = sx;
                    by = sy;
                    bz = z;
                }
            }
    }
    used[*nused % SR_USED][0] = (short)bx;               /* (the last windows: 40 at most are looked at) */
    used[*nused % SR_USED][1] = (short)by;
    if (*nused < SR_USED - 1) ++*nused;
    /* the cut through the shared columns, top to bottom; i counts from the neighbour's side */
#define SR_COL(i) (dir > 0 ? (i) : SR_W - 1 - (i))
    for (int j = 0; j < SR_TH; j++)
        for (int i = 0; i < SR_OV; i++) {
            int x = wx + SR_COL(i),
                k = (y0 + j - SR_Y0) * SR_CW + x + SR_X0,
                v = x >= -SR_X0 && x < PW + SR_X0 && sr_set[k]
                        ? sr_d(sr_cv[k], sr_alb(bx * 256 + SR_COL(i) * bz, by * 256 + (j + 2) * bz)) : 0;
            if (j) {
                int m = e[j - 1][i];
                if (i && e[j - 1][i - 1] < m) m = e[j - 1][i - 1];
                if (i < SR_OV - 1 && e[j - 1][i + 1] < m) m = e[j - 1][i + 1];
                v += m;
            }
            e[j][i] = v;
        }
    for (int j = SR_TH - 1; j >= 0; j--) {
        int lo = clampi(j == SR_TH - 1 ? 0 : cut[j + 1] - 1, 0, SR_OV - 1),
            hi = clampi(j == SR_TH - 1 ? SR_OV - 1 : cut[j + 1] + 1, 0, SR_OV - 1);
        cut[j] = lo;
        for (int i = lo; i <= hi; i++)
            if (e[j][i] < e[j][cut[j]]) cut[j] = i;
    }
    for (int j = 0; j < SR_TH; j++)
        for (int i = 0; i < SR_W; i++) {
            int x = wx + SR_COL(i),
                k = (y0 + j - SR_Y0) * SR_CW + x + SR_X0;
            if (x < -SR_X0 || x >= PW + SR_X0 || sr_set[k] == 2 || (sr_set[k] && i < cut[j])) continue;
            sr_cv[k] = sr_alb(bx * 256 + SR_COL(i) * bz, by * 256 + (j + 2) * bz);
            sr_set[k] = 1;
        }
#undef SR_COL
}
/* the floor laid at (x, y), in its place's colour; 0: none there */
static int sr_at(int x, int y, Rgb *c)
{
    int k = (y - SR_Y0) * SR_CW + x + SR_X0;
    if (!sr_cv || y < SR_Y0 || y >= PH + 16 || x < -SR_X0 || x >= PW + SR_X0 || sr_set[k] != 1) return 0;
    c->r = clampi(sr_cv[k].r * sr_mean(x, y, 0) / (16 * 128), 0, 255);
    c->g = clampi(sr_cv[k].g * sr_mean(x, y, 1) / (16 * 128), 0, 255);
    c->b = clampi(sr_cv[k].b * sr_mean(x, y, 2) / (16 * 128), 0, 255);
    return 1;
}
/* Frees the floor's working memory. */
static void sr_floor_free(void)
{
    free(sr_cv);
    free(sr_set);
    free(sr_tab);
    sr_cv = 0;
    sr_set = 0;
    sr_tab = 0;
}
/* Fills the floor's texture with pieces of the picture's floor. */
static void sr_floor(void)
{
    static short used[SR_USED][2];
    int nused = 0;
    sr_cv = calloc((size_t)SR_CW * SR_NR, sizeof *sr_cv);
    sr_set = calloc((size_t)SR_CW * SR_NR, 1);
    sr_tab = malloc((PH - SR_AY) * sizeof *sr_tab);
    if (!sr_cv || !sr_set || !sr_tab) {
        sr_floor_free();
        return;
    }
    /* the mean colour by f: a window of +-0.12, wider where there is little clean floor */
    for (int i = 0; i <= SR_NF; i++) {
        long long sm[3] = { 0, 0, 0 };
        int n = 0;
        for (int wd = 32; n < 60 && wd <= 1024; wd *= 2) {
            n = 0;
            sm[0] = sm[1] = sm[2] = 0;
            for (int y = 178; y < PH; y++)
                for (int x = 0; x < PW; x++) {
                    Rgb c;
                    if (!sr_clean(x, y) || abs(sr_f16(x, y) - i * 16) > wd) continue;
                    c = rgb15(pic[y][x]);
                    sm[0] += c.r;
                    sm[1] += c.g;
                    sm[2] += c.b;
                    n++;
                }
        }
        for (int k = 0; k < 3; k++) {
            sr_fm[i][k] = n && sm[k] ? (int)(sm[k] * 16 / n) : 16 * 80;
            if (sr_fm[i][k] < 16) sr_fm[i][k] = 16;
        }
    }
    for (int y = SR_AY; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            Rgb c = rgb15(pic[y][x]);
            for (int k = 0; k < 3; k++) sr_tab[y - SR_AY][x][k] = (short)clampi(sr_ch(c, k) * 16 * 128 / sr_mean(x, y, k), 0, 400);
        }
    for (int y = SR_Y0; y < PH; y++)
        for (int x = 0; x < PW; x++)
            if (sr_clean(x, y)) {
                sr_cv[(y - SR_Y0) * SR_CW + x + SR_X0] = sr_alb(x * 256, y * 256);
                sr_set[(y - SR_Y0) * SR_CW + x + SR_X0] = 2;
            }
    for (int y0 = SR_Y0; y0 < PH + 16; y0 += SR_TH) {
        int odd = (y0 - SR_Y0) / SR_TH & 1;
        if (y0 >= PH)
            for (int wx = odd ? -8 : 0; wx + SR_OV < PW; wx += SR_S) sr_window(wx, y0, 1, used, &nused);
        for (int wx = PW - SR_OV; wx < PW + SR_X0; wx += SR_S) sr_window(wx, y0, 1, used, &nused);
        for (int wx = SR_OV - SR_W; wx + SR_W > -SR_X0; wx -= SR_S) sr_window(wx, y0, -1, used, &nused);
    }
    for (int j = 0; j < 16; j++)
        for (int x = 0; x < PW; x++) {
            Rgb c = { 0, 0, 0 };
            sr_at(x, PH + j, &c);
            hl_xc[HL_ZT + j][x] = quant(c);
        }
}
/* the strip's rows under the picture (the canvas' last 16), joined to sr_floor's as the strip's others to the picture */
static void sr_under(int side, int pad)
{
    for (int j = 0; j < 16; j++)
        for (int X = 1; X <= pad; X++) {
            Rgb c = cv[(size_t)(PH + j) * pad + X - 1];
            if (X <= 3) c = mix(rgb15(hl_xc[HL_ZT + j][side ? PW - 1 : 0]), c, X == 1 ? 110 : X == 2 ? 180 : 230);
            hl_xs[(size_t)(HL_ZT + j) * 2 * pad + (side ? pad + (X - 1) : pad - X)] = quant(c);
        }
}
/* Draws the rows above and below the Small Strange Room. */
static void sr_zrows(int pad)
{
    static const short SH[8] = { 0, 14, 56, 98, 28, 42, 84, 126 };   /* a course's slide: half a block when odd */
    const int vx = VPX16 * 16;
    short *run = (short *)malloc(sizeof *run * (2 * PW + 2 * pad)),
          *gain = run + PW + 2 * pad;
    if (!run) return;
    zh_pad = pad;
    /* the ivy that crosses the frame's first row, by column: its rows down to the first 4 without a leaf (40 at most) */
    for (int x = -pad; x < PW + pad; x++) {
        int L = 0;
        for (int y = 0, gap = 0; y < 40 && gap < 4; y++) {
            if (sr_zgreen(zh_f(x, y))) {
                gap = 0;
                L = y + 1;
            } else gap++;
        }
        run[x + pad] = (short)L;
    }
    for (int x = -pad; x < PW + pad; x++) {
        int L = 0;
        for (int i = x - 8; i <= x + 8; i++)
            if (i >= -pad && i < PW + pad && (run[i + pad] & 63) > L) L = run[i + pad] & 63;
        run[x + pad] |= (short)((L >= 8 ? L : 0) << 6);  /* (a few leaves alone made a dotted line) */
    }
    /* the back wall's light by column (it darkens towards the corners): its top course's stone here (rows 0-10, a
       block's width, 29 columns, so each block's own tone and one joint are in it; no leaf) over the clean
       stretch's, x 256; the columns all under ivy take the nearest one's */
    {
        long long sa = 0;
        int na = 0,
            last = 256;
        for (int y = 0; y < 11; y++)
            for (int x = SR_ZA0; x < SR_ZA1; x++) {
                sa += lum(rgb15(pic[y][x]));
                na++;
            }
        for (int x = 0; x < PW; x++) {
            long long sm = 0;
            int n = 0;
            for (int y = 0; y < 11; y++)
                for (int i = x - 14; i <= x + 14; i++) {
                    Rgb c;
                    if (i < 0 || i >= PW) continue;
                    c = rgb15(pic[y][i]);
                    if (sr_zgreen(c)) continue;
                    sm += lum(c);
                    n++;
                }
            gain[x] = (short)(n >= 60 ? clampi((int)(sm * na * 256 / (n * sa)), 96, 320) : -1);
        }
        for (int x = SR_ZA0; x >= 0; x--) {
            if (gain[x] < 0) gain[x] = (short)last;
            last = gain[x];
        }
        last = 256;
        for (int x = SR_ZA0; x < PW; x++) {
            if (gain[x] < 0) gain[x] = (short)last;
            last = gain[x];
        }
    }
    for (int q = 0; q < HL_ZT; q++) {                    /* (under the frame: sr_floor, build_redraw) */
        int y = q - HL_ZT;
        for (int x = -pad; x < PW + pad; x++) {
            Rgb c = { 0, 0, 0 };
            u16 t;
            int tt = -y - 1,
                L = run[x + pad] >> 6,
                m = L ? L - 1 - tt % L : 0,
                leaf = 0;
            if (y < 0 && L) {                            /* the ivy's rows again, drape over drape */
                c = zh_f(x, m);
                leaf = sr_zgreen(c);
            }
            if (leaf) ;
            else if (y < 0 && x * 16 > CORNER16[0] && x * 16 < CORNER16[1]) {   /* the back wall */
                if (tt < 2) c = sr_zlit(rgb15(pic[0][x]), tt ? 302 : 276);
                else {
                    int u = tt - 2,
                        n = u / 16 + 1,
                        p = 15 - u % 16,
                        xs = SR_ZA0 + ((x - SR_ZA0 + SH[n & 7]) % (SR_ZA1 - SR_ZA0) + (SR_ZA1 - SR_ZA0)) % (SR_ZA1 - SR_ZA0);
                    c = p >= 2 ? rgb15(pic[p - 2][xs]) : sr_zlit(rgb15(pic[0][xs]), p ? 276 : 302);
                    c = sr_zlit(c, gain[x]);
                }
            } else if (y < 0) {                          /* a side wall: its own period, in the same column */
                int side = x * 256 > vx,
                    per = (int)((long long)32 * 256 * (x * 256 - vx) / (CORNER16[side] * 16 - vx)),   /* (x 256) */
                    ys = y * 256 + 128;
                while (ys < 128) ys += per;
                c = mix(zh_f(x, (ys - 128) >> 8), zh_f(x, ((ys - 128) >> 8) + 1), (ys - 128) & 255);
            }
            t = y < 0 ? quant(c) : 0;
            if (x < 0) hl_xs[(size_t)q * 2 * pad + pad + x] = t;
            else if (x >= PW) hl_xs[(size_t)q * 2 * pad + pad + x - PW] = t;
            else hl_xc[q][x] = t;
        }
    }
    free(run);
}

/* ================================================================== AREA09 s4: the rock wall with the stair down to
 * the right (gen_rw)
 * A rock wall lit by five sconces (each on a rock mound, the mounds in a row along the stair, one every (50, 30.5)),
 * crossed by a straight stair from the top left to the bottom right (rail, balusters, red treads, the marble stringer)
 * in perspective (the balusters 19.5 columns apart at the left edge, 25 at the right one).  Measured: the rail's top
 * row yr(x) = 9.6 + 0.6167 x, the stringer's lower edge 71.6 + 0.032 x rows under it; one step along the rail is
 * (20.4, 12.6) at the left edge and (24.5, 15.1) at the right one (2-D matches of the stair band against itself).
 *   - the wall: quilted (rq_quilt) on the texels over their light (the light: the wall's luminance averaged over
 *     17 x 17, stair and sconces out), so a window from the glow and one from the shade join by their texture, then
 *     lit with the light wanted where it lands.  On the right (above the stair) the windows come from the wall over
 *     the row of mounds only (more than 52 rows over the rail, the sconces and their glow's core out): no mound or
 *     sconce is copied, so the strip has none; the light wanted is the edge column's light of the row with the last
 *     sconce's glow falling off (flame (283, 125)), and in the mound cut by the edge (its rows at the edge) eased
 *     over 24 columns to the wall's light over it, so that mound closes.  On the left the windows come from the
 *     rock under the stringer, lit as the edge column where the texel's line parallel to the stair meets it (the
 *     shadow under the stringer runs along it); then its contrast per row matched to the picture's next to the edge
 *     (rw_contrast);
 *   - the stair: the picture's own stair k steps further in (k the fewest that land 3 columns inside), its rows below
 *     the rail scaled by the band's widths there and here, so rail, balusters, treads and the stringer's edges go on
 *     along their lines (the stringer's face cross-faded where k changes; rw_src);
 *   - the join: per row, the wall's first 8 columns' mean onto the picture's last 8 (fading by 40) and its first column
 *     onto the picture's last one (fading over 6).
 * All of it from the picture as the renderer shows it: the stair's quads span a texel less than their pixels, so the
 * right edge's stair is up to a column / row off the picture there (th_shown, gen_th's model). */
static int rw_yr16(int x16) { return 154 + fdiv(x16 * 9867, 16000); }   /* the rail's top row (x 16) at
                                                            column x16 / 16 */
static int rw_h16(int x16) { return 1146 + fdiv(x16 * 32, 1000); }   /* the band's height (x 16) */
static int rw_t16(int x, int y) { return y * 16 + 8 - rw_yr16(x * 16 + 8); }        /* rows (x 16) under the rail top */
static int rw_band(int x, int y)
{
    int t = rw_t16(x, y);
    return t >= -16 && t < rw_h16(x * 16 + 8) + 16;
}
static const short RW_FL[5][2] = { { 80, 3 }, { 129, 33 }, { 180, 62 }, { 232, 93 }, { 283, 125 } };   /* the flames */
static int rw_sconce(int x, int y)                       /* a sconce or its glow's core */
{
    for (int i = 0; i < 5; i++) {
        int dx = x - RW_FL[i][0],
            dy = y - RW_FL[i][1];
        if (dx * dx + dy * dy < 22 * 22 || (dx * dx < 100 && dy > 0 && dy < 22)) return 1;
    }
    return 0;
}
static short (*rw_lf)[PW];                              /* the wall's light (0: no wall texel near) */
static Rgb (*rw_alb)[PW];                               /* the picture's texels over their light (x 128) */
static int rw_le[PH];                                    /* the light at the edge per row (the side being made) */
static int rw_okR(int x, int y)
{
    return x >= 0 && x < PW && y >= 0 && y < PH && rw_lf[y][x] && !rw_sconce(x, y) && rw_t16(x, y) < -52 * 16;
}
/* Tells whether a pixel is wall under the stair that can be copied. */
static int rw_okL(int x, int y)
{
    return x >= 0 && x < PW && y >= 0 && y < PH && rw_lf[y][x] && !rw_sconce(x, y)
        && rw_t16(x, y) > rw_h16(x * 16 + 8) + 3 * 16;
}
/* Reads a wall pixel with its light taken out, when it can be used as context. */
static int rw_ctx(int side, int x, int y, Rgb *c)
{
    (void)side;
    if (!rw_lf[y][x] || rw_sconce(x, y) || rw_band(x, y)) return 0;
    *c = rw_alb[y][x];
    return 1;
}
static int (*rw_light__S)[PW + 1];
static int (*rw_light__C)[PW + 1];
/* Measures the light over the rock wall. */
static void rw_light(void)
{
    int (*const S)[PW + 1] = rw_light__S,
        (*const C)[PW + 1] = rw_light__C;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            int m = !rw_band(x, y) && !rw_sconce(x, y);
            S[y + 1][x + 1] = S[y][x + 1] + S[y + 1][x] - S[y][x] + (m ? lum(rgb15(pic[y][x])) : 0);
            C[y + 1][x + 1] = C[y][x + 1] + C[y + 1][x] - C[y][x] + m;
        }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            int x0 = x - 8 < 0 ? 0 : x - 8,
                x1 = x + 9 > PW ? PW : x + 9,
                y0 = y - 8 < 0 ? 0 : y - 8,
                y1 = y + 9 > PH ? PH : y + 9;
            int s = S[y1][x1] - S[y0][x1] - S[y1][x0] + S[y0][x0],
                c = C[y1][x1] - C[y0][x1] - C[y1][x0] + C[y0][x0];
            Rgb k = rgb15(pic[y][x]);
            int l;
            rw_lf[y][x] = (short)(c >= 16 ? (s / c > 4 ? s / c : 4) : 0);
            l = rw_lf[y][x] ? rw_lf[y][x] : 64;
            rw_alb[y][x].r = k.r * 128 / l;
            rw_alb[y][x].g = k.g * 128 / l;
            rw_alb[y][x].b = k.b * 128 / l;
        }
}
static void rw_edge(int side)                            /* rw_le: the light of the 4 edge columns per row */
{
    for (int y = 0; y < PH; y++) {
        int s = 0,
            c = 0;
        for (int i = 0; i < 4; i++) {
            int x = side ? PW - 1 - i : i;
            if (!rw_band(x, y) && !rw_sconce(x, y) && rw_lf[y][x]) {
                s += rw_lf[y][x];
                c++;
            }
        }
        rw_le[y] = c ? s / c : -1;
    }
    for (int y = PH - 2; y >= 0; y--) if (rw_le[y] < 0) rw_le[y] = rw_le[y + 1];
    for (int y = 1; y < PH; y++) if (rw_le[y] < 0) rw_le[y] = rw_le[y - 1];
}
#define RW_MR0 138                                       /* the mound cut by the right edge: its rows there */
#define RW_MR1 PH
#define RW_ME 24                                         /* columns over which it closes */
static int rw_wall_r;                                    /* the wall's light over that mound at the edge */
static int rw_want(int side, int X, int y)
{
    if (side) {
        int fx = RW_FL[4][0],
            fy = RW_FL[4][1],
            dx = PW - 1 + X - fx,
            ex = PW - 1 - fx,
            dy = y - fy,
            S2 = 30 * 30,
            l = rw_le[y],
            amb = rw_wall_r * 7 / 8;
        if (y >= RW_MR0 && y < RW_MR1 && l < rw_wall_r) {          /* (the mound closes: its shade eased away) */
            int w = X >= RW_ME ? 256 : X * 256 / RW_ME;
            w = w * w / 256 * (3 * 256 - 2 * w) / 256;
            l += (rw_wall_r - l) * w / 256;
        }
        if (l > amb) l = amb + (int)((long long)(l - amb) * (S2 + ex * ex + dy * dy) / (S2 + dx * dx + dy * dy));
        return l;
    } else {                                             /* (along the stair to the edge column) */
        int ye = y + fdiv(X * 101, 160);                 /* (the stringer's slope, 0.63) */
        if (rw_t16(-X, y) < -16) return rw_le[0];        /* (over the rail: the wall above it at the edge) */
        return rw_le[clampi(ye, 0, PH - 1)];
    }
}
/* the stair's texel for strip column X of side `side`, row y, from k steps further in: x and the rows under the rail
   scaled by the band's widths (x 16 arithmetic) */
/* left: the source column is the texel the shifted position falls in, the row taken at that column's own rail line
   (+3/16 row: the rail's top measured at the join) linear between the two nearest rows, so the rail and the stringer's
   edges land within 0.25 row of their continuation (nearest texels: up to 0.5 off).  Right: nearest texels (the
   picture there is the stretched quad as shown; interpolated, the rail came out 0.7 row thicker at the join) */
#define RW_RAIL (7 * 16)                                 /* the rail's rows under its top */
static int rw_src(int x16, int t, int xs16, Rgb *o)
{
    int ts = t > 0 ? (int)((long long)t * rw_h16(xs16) / rw_h16(x16)) : t,
        xs = fdiv(xs16, 16),
        yc, ys,
        f = 0;
    if (xs16 > x16) {
        yc = rw_yr16(xs * 16 + 8) + ts - 5;
        if (t < RW_RAIL) ys = fdiv(yc + 8, 16);           /* (the rail: nearest rows; blended, its 1-row highlight
                                                            came out dimmer than the picture's at the join) */
        else {
            ys = fdiv(yc, 16);
            f = yc - ys * 16;
        }
    } else ys = fdiv(rw_yr16(xs16) + ts, 16);
    if (xs < 0 || xs >= PW || ys < 0 || ys >= PH) return 0;
    *o = rgb15(pic[ys][xs]);
    if (f && ys + 1 < PH) *o = mix(*o, rgb15(pic[ys + 1][xs]), f * 16);
    return 1;
}
#define RW_FACE (34 * 16)                                /* the stringer's face: rows under the rail from here */
#define RW_XF (6 * 16)                                   /* where k changes, the face's copies cross-faded over this */
static int rw_stair(int side, int X, int y, Rgb *o)
{
    int x16 = (side ? PW - 1 + X : -X) * 16 + 8,
        st = side ? -392 : 326,
        t = y * 16 + 8 - rw_yr16(x16),
        k,
        room = 0;
    if (t < -16 || t >= rw_h16(x16) + 16) return 0;
    for (k = 1; k < 8; k++) {                            /* the fewest steps that land 3 columns inside */
        room = side ? (PW - 4) * 16 - (x16 + st * k) : x16 + st * k - 3 * 16;
        if (room >= 0) break;
    }
    if (k == 8 || !rw_src(x16, t, x16 + st * k, o)) return 0;
    if (t >= RW_FACE && room < RW_XF) {                  /* (the marble's shading is not periodic: no seam where k
                                                            changes) */
        Rgb q;
        if (rw_src(x16, t, x16 + st * (k + 1), &q)) *o = mix(q, *o, room * 256 / RW_XF);
    }
    return 1;
}
static int (*rw_join__jd)[2][3];
static void rw_join(int side)                            /* the wall at the join (stair texels left alone) */
{
    int (*const jd)[2][3] = rw_join__jd;
    for (int st = 0; st < 2; st++) {
        int R = st ? 1 : 4,
            N = st ? 1 : 8;
        for (int y = 0; y < PH; y++) {
            int s[2][3] = { { 0 } },
                n[2] = { 0, 0 };
            for (int yy = y - R; yy <= y + R; yy++) {
                if (yy < 0 || yy >= PH) continue;
                for (int i = 0; i < N; i++) {
                    int x = side ? PW - 1 - i : i,
                        xo = side ? PW + i : -1 - i;
                    Rgb a;
                    if (rw_band(x, yy) || rw_sconce(x, yy) || rw_band(xo, yy)) continue;
                    a = cv[(size_t)yy * vb_ow + i];
                    s[1][0] += a.r;
                    s[1][1] += a.g;
                    s[1][2] += a.b;
                    n[1]++;
                    a = rgb15(pic[yy][x]);
                    s[0][0] += a.r;
                    s[0][1] += a.g;
                    s[0][2] += a.b;
                    n[0]++;
                }
            }
            for (int c = 0; c < 3; c++)
                jd[y][st][c] = n[0] && n[1] ? (s[0][c] / n[0] - s[1][c] / n[1]) * (st ? 3 : 4) / 4 : 0;
        }
        for (int y = 0; y < PH; y++)
            for (int X = 1; X <= (st ? 6 : 40); X++) {
                Rgb *p = &cv[(size_t)y * vb_ow + X - 1];
                int w = st ? (7 - X) * 256 / 6 : X <= 8 ? 256 : (40 - X) * 256 / 32;
                if (rw_band(side ? PW - 1 + X : -X, y)) continue;
                p->r = clampi(p->r + jd[y][st][0] * w / 256, 0, 255);
                p->g = clampi(p->g + jd[y][st][1] * w / 256, 0, 255);
                p->b = clampi(p->b + jd[y][st][2] * w / 256, 0, 255);
            }
    }
}
/* the wall's contrast per row (rows y +- 16): the spread of the strip's luminance (its first 40 columns) onto the
   picture's (its 32 columns next to the edge), stair and sconces out, at most x 0.8 .. x 1.6 */
static void rw_contrast(int side)
{
    static int k256[PH];
    for (int y = 0; y < PH; y++) {
        long long s[2] = { 0, 0 },
                  q[2] = { 0, 0 };
        int n[2] = { 0, 0 };
        for (int yy = y - 16; yy <= y + 16; yy++) {
            if (yy < 0 || yy >= PH) continue;
            for (int i = 0; i < 40; i++) {
                int x = side ? PW - 1 - i : i,
                    l;
                if (i < 32 && !rw_band(x, yy) && !rw_sconce(x, yy)) {
                    l = lum(rgb15(pic[yy][x]));
                    s[0] += l;
                    q[0] += l * l;
                    n[0]++;
                }
                if (!rw_band(side ? PW + i : -1 - i, yy)) {
                    l = lum(cv[(size_t)yy * vb_ow + i]);
                    s[1] += l;
                    q[1] += l * l;
                    n[1]++;
                }
            }
        }
        k256[y] = 256;
        if (n[0] > 64 && n[1] > 64) {
            long long v0 = q[0] / n[0] - (s[0] / n[0]) * (s[0] / n[0]),
                      v1 = q[1] / n[1] - (s[1] / n[1]) * (s[1] / n[1]);
            if (v0 > 0 && v1 > 0) k256[y] = clampi(isqrt_i((int)(v0 * 65536 / v1)), 205, 410);
        }
    }
    for (int y = 0; y < PH; y++) {
        int m = 0,
            c = 0;
        for (int X = 1; X <= 40; X++)
            if (!rw_band(side ? PW - 1 + X : -X, y)) {
                m += lum(cv[(size_t)y * vb_ow + X - 1]);
                c++;
            }
        if (!c) continue;
        m /= c;
        for (int X = 1; X <= vb_ow; X++) {
            Rgb *p = &cv[(size_t)y * vb_ow + X - 1];
            int l = lum(*p),
                t;
            if (l <= 0) continue;
            t = m + (l - m) * k256[y] / 256;
            if (t < 0) t = 0;
            p->r = clampi(p->r * t / l, 0, 255);
            p->g = clampi(p->g * t / l, 0, 255);
            p->b = clampi(p->b * t / l, 0, 255);
        }
    }
}
static u16 (*rw_raw)[PW];                               /* the picture, given back to pic at the end */
static const RqBand RW_BR ={ 0, PH, 16, 28, 6, 6, 0, PW, 0, PH, -1 };
static const RqBand RW_BL = { 0, PH, 16, 28, 6, 6, 0, PW, 0, PH, -1 };
/* --- the rows --zoom-out shows over and under this room (rw_zrows; docs/PORT.md "Zoom out").  The wall is quilted
   as the strips' (zq_quilt: each side of the stair from its own rock, the lit wall over the mounds and the rock
   under the stringer), lit with the light of the frame's row next to it: over the picture the first row's, the first
   sconce's glow going on round its flame (zr_piclight); in the strips rw_want's.  The first flame, which the
   picture's top cuts, is closed with the second one's texels (the same sconce 49 columns and 30 rows on).  The stair
   goes on by whole steps as in the strips (rw_zstair): up to the left over the left strip, down to the right under
   the picture's last columns and the right strip (two steps at least there: one step up is 15 rows, not the 16
   needed). */
static int rw_zexcl(int x, int y) { return rw_band(x, y) || (x >= 0 && x < PW && y >= 0 && y < PH && rw_sconce(x, y)); }
/* Light that a pixel of the zoomed out image should have. */
static int rw_zwant(int side, int X, int y) { return rw_want(side, X, side ? clampi(y, 0, PH - 1) : y); }
/* Continues the stair above and below the picture. */
static int rw_zstair(int x, int y, Rgb *o)
{
    int up = y < 0,
        x16 = x * 16 + 8,
        st = up ? 326 : -392,
        t = y * 16 + 8 - rw_yr16(x16);
    if (t < -16 || t >= rw_h16(x16) + 16) return 0;
    for (int k = up ? 1 : 2; k < 24; k++) {
        int xs = x16 + st * k,
            room = up ? xs - 3 * 16 : (PW - 4) * 16 - xs;
        Rgb q;
        if (room < 0) continue;
        if (!rw_src(x16, t, xs, o)) continue;
        if (t >= RW_FACE && room < RW_XF && rw_src(x16, t, xs + st, &q)) *o = mix(q, *o, room * 256 / RW_XF);
        return 1;
    }
    return 0;
}
static const RqBand RW_ZQ = { 0, 0, 28, 16, 6, 6, 0, PW, 0, PH, -1 };
/* Draws the rows above and below the rock wall with the stair. */
static void rw_zrows(int pad)
{
    if (!zr_open(pad)) return;
    zr_lf = rw_lf;
    zr_alb = rw_alb;
    zr_excl = rw_zexcl;
    zr_piclight(RW_FL[0][0], RW_FL[0][1], -1);
    for (int side = 0; side < 2; side++) {
        rw_edge(side);
        zr_striplight(side, rw_zwant);
    }
    rq_src = rw_alb;
    /* (each side of the stair from its own rock: the stair's rows hide where they meet) */
    rq_ok = rw_okL;
    zq_quilt(1, &RW_ZQ, 4911, -pad, -130);
    zq_quilt(0, &RW_ZQ, 4912, -pad, 280);
    rq_ok = rw_okR;
    zq_quilt(1, &RW_ZQ, 4913, -130, PW + pad);
    zq_quilt(0, &RW_ZQ, 4914, 280, PW + pad);
    zr_lit();
    zr_flame(RW_FL[0][0], RW_FL[0][1], RW_FL[1][0] - RW_FL[0][0], RW_FL[1][1] - RW_FL[0][1]);
    zr_store(rw_zstair);
    zr_close();
}
/* Draws the side strips of the rock wall with the stair. */
static void gen_rw(int pad)
{
    if (!ws_need_gen_rw()) return;
    pal_make();
    vb_ow = pad + 64;
    if (!canvas_open(vb_ow)) return;
    rq_have = (u8 *)malloc((size_t)vb_ow * PH);
    if (!rq_have) {
        canvas_close();
        return;
    }
    /* the picture as shown (the stair's quads: gen_th's th_shown) */
    memcpy(th_p0, pic, (sizeof *th_p0 * (PH)));
    th_shown();
    memcpy(rw_raw, pic, (sizeof *rw_raw * (PH)));
    memcpy(pic, th_p0, (sizeof *pic * (PH)));
    rw_light();
    rq_src = rw_alb;
    rq_ctx = rw_ctx;
    rq_map = 0;
    for (int side = 0; side < 2; side++) {
        canvas_clear();
        cur_side = side;
        memset(rq_have, 0, (size_t)vb_ow * PH);
        rw_edge(side);
        if (side) {                                      /* the wall's light over the mound at the edge */
            int s = 0,
                n = 0;
            for (int y = RW_MR0 - 30; y < RW_MR0 - 4; y++) {
                s += rw_le[y];
                n++;
            }
            rw_wall_r = n ? s / n : 128;
        }
        rq_ok = side ? rw_okR : rw_okL;
        rq_quilt(side, side ? &RW_BR : &RW_BL, 4901 + side);
        for (int y = 0; y < PH; y++)                     /* lit */
            for (int X = 1; X <= vb_ow; X++) {
                Rgb *p = &cv[(size_t)y * vb_ow + X - 1];
                int l = rw_want(side, X, y);
                p->r = clampi(p->r * l / 128, 0, 255);
                p->g = clampi(p->g * l / 128, 0, 255);
                p->b = clampi(p->b * l / 128, 0, 255);
            }
        rw_contrast(side);
        rw_join(side);
        for (int y = 0; y < PH; y++)                     /* the stair */
            for (int X = 1; X <= vb_ow; X++) {
                Rgb o;
                if (rw_stair(side, X, y, &o)) cv[(size_t)y * vb_ow + X - 1] = o;
            }
        for (int y = 0; y < PH; y++)
            for (int X = 1; X <= pad; X++)
                strip[(size_t)y * 2 * pad + (side ? pad + (X - 1) : pad - X)] = quant(cv[(size_t)y * vb_ow + X - 1]);
    }
    if (hl_xs && hl_xs_pad == pad) rw_zrows(pad);       /* (the rows --zoom-out shows over and under) */
    memcpy(pic, rw_raw, (sizeof *pic * (PH)));
    free(rq_have);
    rq_have = 0;
    canvas_close();
}

/* ================================================================== AREA16 s4: the green tower (gen_tw)
 * The picture is 672 rows (TW_H): three sets of sprites, each a 256-column part and a 64-column one, with CLUT
 * (128, 511): rows 0-255 from pages (128, 0) and (512, 0) u 0-63, rows 256-511 from pages (256, 0) and (512, 0)
 * u 64-127, rows 512-671 from page (384, 0) rows 0-159 and, for the right 64 columns, (384, 0) u 0-63 / 64-127 rows
 * 160-239 (80 rows each).  The game draws all three sets every frame, shifted by the camera's height (the set's left
 * sprite at frame row T + 256 k, T the picture's top row on the frame); tw_take() fills the frame rows 16-239 of the
 * strips from a 672-row strip made once per picture. */
#define TW_H 672
static u16 (*tw_pic)[PW];
static const Piece TW_P[7] = { { 128, 0, 0, 256, 256, 0, 0 }, { 512, 0, 0, 64, 256, 256, 0 }, { 256, 0, 0, 256, 256, 0, 256 },
    { 512, 64, 0, 64, 256, 256, 256 }, { 384, 0, 0, 256, 160, 0, 512 }, { 384, 0, 160, 64, 80, 256, 512 },
    { 384, 64, 160, 64, 80, 256, 592 } };
static u16 *tw_strip;
static int tw_pad;
static u32 tw_sum;
static u16 tex8(const u16 *vram, int tx, int u, int v, int cx, int cy);
static void gen_tw(int pad) { (void)pad; }              /* (the table's gen: tw_build makes the strips) */
static void tw_build(int pad);
/* Copies the green tower's picture out of VRAM and returns its hash. */
static u32 tw_grab(const u16 *vram, int cx, int cy)
{
    u32 h = 2166136261u;
    for (int i = 0; i < 7; i++) {
        const Piece *p = &TW_P[i];
        for (int y = 0; y < p->h; y++)
            for (int x = 0; x < p->w; x++)
                tw_pic[p->y + y][p->x + x] = tex8(vram, p->tx, p->u + x, p->v + y, cx, cy);
    }
    for (int y = 0; y < TW_H; y++) for (int x = 0; x < PW; x++) h = (h ^ tw_pic[y][x]) * 16777619u;
    return h;
}
#ifndef WS_BACKDROP_MAIN
int port_ws_backdrop_dy;                                 /* shims/gpu.c: the strips' first row against the sprite's */
extern int port_zoom_top, port_zoom_bot;
/* --zoom-out: rows of a room's picture that the game does not have (under its last row, over its first), for the
   picture's own 320 columns: port_ws_band_h rows of PW texels, the first at the sprite's row + port_ws_band_dy
   (shims/gpu.c lays them with the strips, before the picture's sprites) */
const u16 *port_ws_band;
int port_ws_band_dy, port_ws_band_h, port_ws_band_dy2, port_ws_band_h2;
/* --zoom-out: the room's picture has the rows the game's letterbox bars hide: shims/gpu.c leaves both bars out */
int port_ws_bars_off;
extern int port_frame;
/* --zoom-out: the frame shows rows the picture does not have: over its first row when the camera is at the top of
   the tower (TW_TX rows of sky) and under its last one when it rests at the foot (TW_BX rows, the 16 the game
   letterboxes).  tw_xs: the strips with those rows added (TW_TX + TW_H + TW_BX rows), tw_xc: the same rows of the
   picture's own 320 columns (TW_TX + TW_BX rows of PW).  Made from the picture and the finished strips. */
#define TW_TX 80
#define TW_BX 16
static u16 *tw_xs, *tw_xc;
/* the texel of the picture with its strips: x in the picture's columns (under 0 and from PW on: the strips) */
static u16 tw_cx(int pad, int x, int y)
{
    x = clampi(x, -pad, PW - 1 + pad);
    return x < 0 ? tw_strip[(size_t)y * 2 * pad + pad + x] : x < PW ? tw_pic[y][x]
                 : tw_strip[(size_t)y * 2 * pad + pad + x - PW];
}
/* The ground under the picture's last row (671), row y = TW_H + i, column x:
   - the path: its edges are lines through (157, 617.5) (118 and 203.5 on row 671), so it is the picture's own path
     1.3 times larger about that point (rows 659-671): the edges go on straight, the stones grow towards the viewer;
   - the two bushes the picture's end cuts (columns 38-100 and 221-271): their own columns from row 661 on, 0.69 rows
     a row, darkening to 0.55 (a bush is lit from above: the ones behind show a dark body under the lit dome); the
     edges a texel ragged, closing in slowly;
   - the grass: whole rows of it again, moved sideways so that nothing stands under itself: left of the bushes rows
     656-671 (53 columns), right of them, in the shadow that lies on the last rows there, rows 666-671 (61 columns
     more each time), the slivers between bush and path rows 668-671. */
static u16 tw_foot_px(int pad, int x, int i)
{
    static const short BZ[2][2] = { { 38, 101 }, { 221, 272 } };
    int y = TW_H + i,
        num = 2 * y - 1235,                              /* (y - 617.5) x 2 */
        l16 = 157 * 16 - 39 * 16 * num / 107,
        r16 = 157 * 16 + 93 * 8 * num / 107,
        lo, hi, r0, n, off, k, sx;
    if (x * 16 + 8 >= l16 && x * 16 + 8 <= r16) {
        int d = (x - 157) * 20,
            sy = (1235 * 13 + num * 10 + 13) / 26;
        sx = 157 + (d >= 0 ? d + 13 : d - 13) / 26;
        return tw_pic[sy < TW_H ? sy : TW_H - 1][clampi(sx, 0, PW - 1)];
    }
    for (int b = 0; b < 2; b++) {
        /* (the left bush's outer side stands against lit grass: it rounds in under the bush) */
        int e0 = i ? i * i / (b ? 64 : 24) + (int)(hash3(BZ[b][0], i >> 1, 5) % 3u) - 1 : 0,
            e1 = i ? i * i / 64 + (int)(hash3(BZ[b][1], i >> 1, 5) % 3u) - 1 : 0;
        if (x >= BZ[b][0] + e0 && x < BZ[b][1] - e1) {
            Rgb c = rgb15(tw_pic[clampi(661 + i * 69 / 100, 0, TW_H - 1)][x]);
            int k256 = 256 - 115 * i / 15;
            c.r = c.r * k256 / 256 * (236 + 20 * k256 / 256) / 256;
            c.g = c.g * k256 / 256;
            c.b = c.b * k256 / 256 * (230 + 26 * k256 / 256) / 256;
            return (u16)(c.r >> 3 | (c.g >> 3) << 5 | (c.b >> 3) << 10);
        }
    }
    if (x < 38) lo = -pad, hi = 38, r0 = 656, n = 16, off = 53;
    else if (x < 118) lo = 101, hi = 118, r0 = 668, n = 4, off = 5;
    else if (x < 221) lo = 204, hi = 221, r0 = 668, n = 4, off = 5;
    else lo = 282, hi = PW + pad, r0 = 666, n = 6, off = -61;
    k = off * (i / n + 1);
    sx = x + k;                                          /* (towards the picture; where that leaves the zone, away) */
    if (sx < lo || sx >= hi) sx = x - k;
    if (sx < lo || sx >= hi) sx = lo + fmodi(x - lo + k, hi - lo);
    return tw_cx(pad, sx, r0 + i % n);
}
/* Tells whether a 15-bit colour is the sky's blue. */
static int tw_sky15(u16 c)
{
    Rgb k = rgb15(c);
    return k.b >= k.g + 48 && k.b >= k.r + 64;
}
/* Draws the rows above and below the green tower for the camera zoomed out. */
static void tw_extend(int pad)
{
    int W2 = 2 * pad;
    free(tw_xs);
    free(tw_xc);
    tw_xs = calloc((size_t)W2 * (TW_TX + TW_H + TW_BX), 2);
    tw_xc = calloc((size_t)PW * (TW_TX + TW_BX), 2);
    if (!tw_xs || !tw_xc) {
        free(tw_xs);
        free(tw_xc);
        tw_xs = tw_xc = 0;
        return;
    }
    memcpy(tw_xs + (size_t)TW_TX * W2, tw_strip, (size_t)W2 * TW_H * 2);
    /* the sky over the picture: clear, two tones a step apart in clumps a few texels wide and two rows tall, lighter
       to the right, no gradient to speak of in its first rows.  Each texel is the one of its own column in one of
       the first four row pairs, picked per 2 x 2 block (the clumps keep their size, the columns their tone) */
    for (int r = 0; r < TW_TX; r++) {
        for (int c = 0; c < W2; c++) {
            u32 h = hash3(c >> 2, r >> 1, 7411);
            int k = (int)(h % 4u) * 2 + (r & 1),
                cs = c + (int)((h >> 8) % 17u) - 8;
            u16 v;
            /* (each strip's own columns) */
            cs = c < pad ? clampi(cs, 0, pad - 1) : clampi(cs, pad, W2 - 1);
            v = tw_strip[(size_t)k * W2 + cs];
            if (!tw_sky15(v)) v = tw_strip[c];
            tw_xs[(size_t)r * W2 + c] = v;
        }
        for (int x = 0; x < PW; x++) {
            u32 h = hash3((x >> 2) + 5000, r >> 1, 7411);
            int k = (int)(h % 2u) * 2 + (r & 1),
                xs = clampi(x + (int)((h >> 8) % 17u) - 8, 0, PW - 1);
            u16 v;
            if (abs(xs - PW / 2) < 14) xs += xs < x ? -28 : 28;      /* (the roof's tip is in those rows) */
            v = tw_pic[k][xs];
            if (!tw_sky15(v)) v = tw_pic[0][x < PW / 2 ? PW / 2 - 20 : PW / 2 + 20];
            tw_xc[(size_t)r * PW + x] = v;
        }
    }
    for (int i = 0; i < TW_BX; i++) {
        u16 *row = tw_xs + (size_t)(TW_TX + TW_H + i) * W2;
        for (int j = 0; j < pad; j++) {
            row[j] = tw_foot_px(pad, j - pad, i);
            row[pad + j] = tw_foot_px(pad, PW + j, i);
        }
        for (int x = 0; x < PW; x++) tw_xc[(size_t)(TW_TX + i) * PW + x] = tw_foot_px(pad, x, i);
    }
}
/* the sprite of set k (page 128 / 256 / 384) at frame row fy: the strips' rows for frame rows 16-239 (--zoom-out:
   from the frame's first row to its last) */
static const u16 *tw_take(const u16 *vram, int pad, int fy, int tx, int *rows)
{
    if (!ws_need_tw_take()) return 0;
    static int last = -1;
    int T = fy - 256 * (tx / 128 - 1),
        zoom = port_zoom_top > 0,
        top = zoom ? (PORT_VERSION_PAL50 ? 0 : 16) - port_zoom_top : 16,
        bot = zoom && PORT_VERSION_PAL50 ? 256 : 240,   /* (the letterbox's rows: the picture's own while it pans) */
        P0 = zoom ? T - TW_TX : T,                       /* the frame rows the strips have */
        P1 = zoom && PORT_VERSION_PAL50 ? T + TW_H + TW_BX : T + TW_H,
        f0 = P0 > top ? P0 : top,
        f1 = P1 < bot ? P1 : bot;
    if (last != port_frame || !tw_strip || tw_pad != pad) {
        u32 s = tw_grab(vram, 128, 511);
        last = port_frame;
        /* (the sky in both top corners: this picture) */
        {
            Rgb a = rgb15(tw_pic[8][2]),
                b = rgb15(tw_pic[8][317]);
            if (a.b < a.r + 64 || b.b < b.r + 64) {
                free(tw_strip);
                tw_strip = 0;
                return 0;
            }
        }
        if (!tw_strip || tw_pad != pad || s != tw_sum) {
            WsCPart p;                                   /* (made once: ws_cache) */
            tw_sum = s;
            free(tw_strip);
            free(tw_xs);
            tw_xs = 0;
            tw_strip = calloc((size_t)2 * pad * TW_H, 2);
            tw_pad = pad;
            p.p = tw_strip;
            p.n = (size_t)2 * pad * TW_H * 2;
            if (!tw_strip || !wsc_get("tw", room->area, room->sec, pad, s, 0, &p, 1)) {
                tw_build(pad);
                p.p = tw_strip;
                if (tw_strip && tw_pad == pad) wsc_put("tw", room->area, room->sec, pad, s, 0, &p, 1);
            }
            /* research: the picture, raw 15-bit LE, 672 rows */
            {
                const char *e = getenv("PORT_WS_BACKDROP_DUMP");
                FILE *f = e ? fopen(e, "wb") : 0;
                if (f) {
                    for (int yy = 0; yy < TW_H; yy++)
                        for (int xx = 0; xx < PW; xx++) {
                            u8 b[2] = { (u8)tw_pic[yy][xx], (u8)(tw_pic[yy][xx] >> 8) };
                            fwrite(b, 1, 2, f);
                        }
                    fclose(f);
                }
            }
        }
    }
    if (!tw_strip || f1 <= f0) return 0;
    port_ws_backdrop_dy = f0 - fy;
    *rows = f1 - f0;
    if (!zoom) return tw_strip + (size_t)(f0 - T) * 2 * pad;
    if (!tw_xs) tw_extend(pad);
    if (!tw_xs) return 0;
    if (f0 < T) {                                        /* the picture's own columns: the sky over it ... */
        port_ws_band = tw_xc + (size_t)(f0 - P0) * PW;
        port_ws_band_dy = f0 - fy;
        port_ws_band_h = (T < f1 ? T : f1) - f0;
    } else if (f1 > T + TW_H) {                        /* ... or the ground under it */
        port_ws_band = tw_xc + (size_t)TW_TX * PW;
        port_ws_band_dy = T + TW_H - fy;
        port_ws_band_h = f1 - (T + TW_H);
    }
    return tw_xs + (size_t)(f0 - P0) * 2 * pad;
}
#endif
/* --- the generator.  Labels of the picture's texels (smoothed over 5 x 5): sky, cloud, foliage, ground (foliage-
   coloured texels from TW_G0 down); the tower, its bushes, path and the trees' feet are no source (TW_EX). */
enum { TL_OTHER, TL_SKY, TL_CLOUD, TL_FOL, TL_GROUND };
#define TW_Y0 288                                        /* the quilted part's sources: rows from here */
#define TW_G0 641                                        /* the grass from this row (the trees' foot at both edges) */
/* x0 x1 y0 y1 */
static const short TW_EX[][4] = { { 72, 248, 0, TW_H }, { 48, 272, 618, TW_H }, { 12, 50, 634, 654 },
                                  { 256, 301, 634, 654 } };
static u8 (*tw_lab)[PW];
static Rgb (*tw_rgb)[PW];
static int (*tw_bad)[PW + 1];                     /* integral image of the texels that are no source */
static short (*tw_gs)[PW];                            /* the foliage's light: 9 x 9 mean luminance of its texels, -1 */
static int tw_cls(Rgb k, int y)
{
    if (k.b >= k.g + 48 && k.b >= k.r + 64) return TL_SKY;
    if (k.b >= k.r && k.b >= k.g && k.r >= 150) return TL_CLOUD;
    if (k.g > k.r && k.g >= k.b) return y >= TW_G0 ? TL_GROUND : TL_FOL;
    return TL_OTHER;
}
static int (*tw_analyse__cnt)[TW_H + 1][PW + 1];
static int (*tw_analyse__sl)[PW + 1];
static int (*tw_analyse__sn)[PW + 1];
/* Marks which pixels of the picture can be copied, and counts them for quick checks of whole blocks. */
static void tw_analyse(void)
{
    int (*const cnt)[TW_H + 1][PW + 1] = tw_analyse__cnt;                 /* integral images per label */
    for (int y = 0; y < TW_H; y++) for (int x = 0; x < PW; x++) tw_rgb[y][x] = rgb15(tw_pic[y][x]);
    memset(cnt, 0, (sizeof *cnt * (5)));
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW; x++) {
            int l = tw_cls(tw_rgb[y][x], y);
            for (int k = 0; k < 5; k++)
                cnt[k][y + 1][x + 1] = cnt[k][y][x + 1] + cnt[k][y + 1][x] - cnt[k][y][x] + (k == l);
        }
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW; x++) {
            int x0 = x - 2 < 0 ? 0 : x - 2,
                x1 = x + 3 > PW ? PW : x + 3,
                y0 = y - 2 < 0 ? 0 : y - 2,
                y1 = y + 3 > TW_H ? TW_H : y + 3,
                best = 0,
                best_n = -1;
            for (int k = 0; k < 5; k++) {
                int n = cnt[k][y1][x1] - cnt[k][y0][x1] - cnt[k][y1][x0] + cnt[k][y0][x0];
                if (n > best_n) {
                    best_n = n;
                    best = k;
                }
            }
            tw_lab[y][x] = (u8)best;
        }
    {
        int (*const sl)[PW + 1] = tw_analyse__sl,
            (*const sn)[PW + 1] = tw_analyse__sn;
        for (int y = 0; y < TW_H; y++)
            for (int x = 0; x < PW; x++) {
                int f = tw_lab[y][x] == TL_FOL;
                sl[y + 1][x + 1] = sl[y][x + 1] + sl[y + 1][x] - sl[y][x] + (f ? lum(tw_rgb[y][x]) : 0);
                sn[y + 1][x + 1] = sn[y][x + 1] + sn[y + 1][x] - sn[y][x] + f;
            }
        for (int y = 0; y < TW_H; y++)
            for (int x = 0; x < PW; x++) {
                int x0 = x - 4 < 0 ? 0 : x - 4,
                    x1 = x + 5 > PW ? PW : x + 5,
                    y0 = y - 4 < 0 ? 0 : y - 4,
                    y1 = y + 5 > TW_H ? TW_H : y + 5;
                int n = sn[y1][x1] - sn[y0][x1] - sn[y1][x0] + sn[y0][x0];
                tw_gs[y][x] = (short)(n >= 12 ? (sl[y1][x1] - sl[y0][x1] - sl[y1][x0] + sl[y0][x0]) / n : -1);
            }
    }
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW; x++) {
            int bad = y < TW_Y0 || tw_lab[y][x] == TL_OTHER;
            for (int i = 0; i < (int)(sizeof TW_EX / sizeof TW_EX[0]) && !bad; i++)
                bad = x >= TW_EX[i][0] && x < TW_EX[i][1] && y >= TW_EX[i][2] && y < TW_EX[i][3];
            tw_bad[y + 1][x + 1] = tw_bad[y][x + 1] + tw_bad[y + 1][x] - tw_bad[y][x] + bad;
        }
}
/* Tells whether a whole block of the picture can be copied. */
static int tw_okwin(int sx, int sy, int w, int h)
{
    if (sx < 0 || sy < 0 || sx + w > PW || sy + h > TW_H) return 0;
    return tw_bad[sy + h][sx + w] - tw_bad[sy][sx + w] - tw_bad[sy + h][sx] + tw_bad[sy][sx] == 0;
}

/* --- the clouds' top in the strips: a chain of round lumps, the first one through the picture's outline at the edge
   (its row and slope there), the next ones outwards by position hashes */
typedef struct { short c, t, r; } TwLump;                /* centre column X, top row, radius */
#define TW_NL 24
static TwLump tw_lumps[2][TW_NL];
static const short TW_FIRST[2][3] = {                    /* the first lump (X centre, top, radius), measured */
    { -5, 360, 26 },                                     /* left: the cloud peaks at x 4 */
    { -34, 389, 60 } };                                  /* right: the cloud falls outwards (400 at x 319, 0.7 a column) */
static void tw_outline_make(int side)
{
    TwLump *L = tw_lumps[side];
    L[0].c = TW_FIRST[side][0];
    L[0].t = TW_FIRST[side][1];
    L[0].r = TW_FIRST[side][2];
    for (int i = 1; i < TW_NL; i++) {
        u32 h = hash3(side * 31, i, 7151);
        /* radius 16-34, overlapping: a notch */
        int r = 16 + (int)(h % 19),
            gap = (L[i - 1].r + r) * 10 / 16;
        L[i].r = (short)r;
        L[i].c = (short)(L[i - 1].c + gap);
        if (L[i].c < r + 10) L[i].c = (short)(r + 10);   /* (none reaches into the join) */
        L[i].t = (short)(344 + (int)((h >> 8) % 36));
    }
}
/* the outline per column, its slope limited to 1.5 rows a column (no sheer side where a lump meets a lower one), x 2 */
#define TW_OLW 512
static short (*tw_ol);
/* Works out the row where the trees' outline starts in each column. */
static void tw_outline_cols(int side)
{
    for (int X = 0; X < TW_OLW; X++) {
        int best = TW_H;
        for (int i = 0; i < TW_NL; i++) {
            const TwLump *l = &tw_lumps[side][i];
            int d = X - l->c,
                y;
            if (d * d >= l->r * l->r) continue;
            y = l->t + l->r - isqrt_i(l->r * l->r - d * d);
            if (y < best) best = y;
        }
        tw_ol[X] = (short)(2 * best);
    }
    for (int X = 1; X < TW_OLW; X++) if (tw_ol[X] < tw_ol[X - 1] - 3) tw_ol[X] = (short)(tw_ol[X - 1] - 3);
    for (int X = TW_OLW - 2; X >= 0; X--) if (tw_ol[X] < tw_ol[X + 1] - 3) tw_ol[X] = (short)(tw_ol[X + 1] - 3);
}
/* the clouds' top row at strip column X */
static int tw_outline(int X) { return tw_ol[clampi(X, 0, TW_OLW - 1)] / 2; }

/* --- the trees in the strips, back to front per side (strip column X of the trunk's axis, X <= 0 inside the picture;
   the crown's tip row, its widest half-width W, rows from the tip to the widest row, the foot row; the picture's trunk
   column whose texels make its trunk, -1: hidden; the foot's reach either side).  The crown's half-width at d rows
   under the tip: W (2t - t^2), t = d / dm (a point at the tip, 2W/dm columns a row), then from the widest row narrowing
   by a third to the foot (the foliage hangs to the ground, as in the picture); 14 lumps of 6-11 rows on each flank,
   -3..+6 columns (the leaf clumps of the picture's outlines), none in the 14 rows at the tip.  Measured, the picture's
   trees: left, the back tree cut by the edge (its top 442-447 at x 0-10, falling inwards: 450 at x 10, 462 at 13, 474
   at 23) and the front tree (trunk axis x 33, its top a dome of rows 484-488 at x 24-50; its right flank 503 at x 62,
   520 at 70, 547 at 84, 564 at 96: W 62, dm 100); right, the tall tree (tip x 314 row 414, 419 at x 318: the spire is
   8-10 columns wide at the join; its left flank 421 at x 310, 455-460 at 302-308, 484 at 300: W 26, dm 170) and the
   front tree (trunk axis x 284, dome 484-488 at x 266-300; its left flank 506 at x 250, 526 at 246, 550 at 240, 568 at
   232).  Both front trees' crowns hang to the grey band (row 641); their trunks show as a dark core 7-10 columns wide
   between the leaves (rows ~576-640: left x 29-38, right x 276-291) and a dark brown foot on the grey band (rows
   641-648: left x 16-52, right x 258-302). */
typedef struct { short c, tip, W, dm, bot, src, hf, dome; } TwTree;   /* dome: a round top, not a point */
#define TW_NT 10
#define TW_NT0 3                                         /* the first three stand in front of the rest */
/* Trees 3..: the line of trees that goes on to the frame's end at 21:9 and 32:9 (the user, 2026-12-15: trees of
   different shapes and heights there instead of open sky and cloud), behind the first three and each in front of the
   one before it: tall narrow ones, broad low ones and middling ones in turn, so the tips make an uneven line with
   sky between them. */
static const TwTree TW_T[2][TW_NT] = {
    {   { 8, 428, 34, 140, 641, 284, 9 },                /* the back tree, completed */
        { 60, 482, 34, 112, 641, 33, 12 },               /* one more tree, shorter (a V of sky between the tips) */
        { -37, 484, 38, 100, 641, -1, 0 },               /* the picture's front tree (its outer half) */
        { 104, 474, 50, 104, 641, 284, 14, 1 }, { 300, 436, 40, 150, 641, 33, 12, 0 }, { 146, 524, 40, 76, 641, 33, 16, 1 },
        { 262, 500, 52, 90, 641, 284, 18, 1 }, { 182, 408, 28, 176, 641, 284, 9, 0 }, { 224, 458, 44, 112, 641, 33, 20, 0 },
        { 338, 478, 50, 104, 641, 284, 12, 1 } },
    {   { 0, 412, 26, 170, 641, -1, 0 },                 /* the tall tree, completed (its trunk behind the front one) */
        { 42, 466, 33, 122, 641, 33, 22 },               /* one more tree, broader, a longer point */
        { -35, 484, 58, 100, 641, -1, 0 },               /* the picture's front tree */
        { 88, 506, 46, 90, 641, 33, 16, 1 }, { 286, 420, 30, 168, 641, 284, 10, 0 }, { 128, 430, 32, 156, 641, 284, 10, 0 },
        { 248, 514, 50, 82, 641, 33, 18, 1 }, { 168, 480, 56, 100, 641, 33, 20, 1 }, { 210, 446, 36, 136, 641, 284, 12, 0 },
        { 330, 488, 50, 96, 641, 33, 14, 1 } } };
static int tw_halfw(int side, int i, int y, int fl)      /* the crown's half-width on row y (fl 1: the outer flank) */
{
    const TwTree *t = &TW_T[side][i];
    int d = y - t->tip,
        w;
    if (d < 0 || y >= t->bot) return -1;
    if (d <= t->dm) {
        w = t->W * (2 * d * t->dm - d * d) / (t->dm * t->dm);
        if (t->dome) w = (w + t->W * isqrt_i(4096 * (2 * d * t->dm - d * d) / (t->dm * t->dm)) / 64) / 2;
    }
    else {
        int L = t->bot - t->tip - t->dm,
            e = d - t->dm;
        w = t->W - t->W * e * e / (3 * L * L);
    }
    if (d >= 14)
        for (int k = 0; k < 14; k++) {                   /* the lumps */
            u32 h = hash3(side * 8 + i, k * 2 + fl, 4421);
            int L = 6 + (int)(h % 6),
                yc = t->tip + 20 + k * 16 + (int)((h >> 8) % 9),
                a = (int)((h >> 12) % 10) - 3,
                dy = y - yc;
            if (dy * dy < L * L) w += a * (L * L - dy * dy) * (d < 60 ? d : 60) / (L * L * 60);
        }
    return w < 0 ? 0 : w;
}
/* crown a stands in front of crown b */
static int tw_front(int a, int b) { return a < 0 || a == b ? 0 : a < TW_NT0 ? b >= TW_NT0 || a > b : b >= TW_NT0 && a > b; }
static int tw_owner(int side, int X, int y)               /* the front-most crown at (X, y), -1: none */
{
    for (int r = 0; r < TW_NT; r++) {
        int i = r < TW_NT0 ? TW_NT0 - 1 - r : TW_NT + TW_NT0 - 1 - r,   /* front to back: 2, 1, 0, then the last one .. 3 */
            dx = X - TW_T[side][i].c,
            w = tw_halfw(side, i, y, dx > 0);
        if (w >= 0 && (dx < 0 ? -dx : dx) <= w) return i;
    }
    return -1;
}
/* the crowns' light, measured on the picture's two front trees (the foliage's luminance, 9 x 9 means): rows of the
   crown in eighths from the tip, columns from the outer flank to the flank towards the tower; the top lit, the lower
   half in shade, the side towards the tower lighter */
static const u8 TW_LIGHT[8][5] = {
    { 110, 125, 138, 140, 132 }, { 80, 92, 112, 130, 128 }, { 66, 72, 84, 110, 112 }, { 70, 66, 64, 80, 92 },
    { 54, 52, 50, 60, 72 }, { 60, 56, 50, 52, 56 }, { 62, 62, 57, 52, 58 }, { 68, 66, 60, 66, 74 } };
/* Light of a tree at a strip pixel, by its distance to the trunk. */
static int tw_light(int side, int i, int X, int y)
{
    const TwTree *t = &TW_T[side][i];
    int dx = X - t->c,
        w = tw_halfw(side, i, y, dx > 0),
        v, u, vi, ui, vf, uf, a, b;
    if (w < 1) w = 1;
    v = clampi((y - t->tip) * 7 * 256 / (t->bot - t->tip), 0, 7 * 256 - 1);
    u = clampi((w - dx) * 4 * 128 / w, 0, 4 * 256 - 1);  /* (0 the outer flank, 4 the inner one) */
    vi = v >> 8;
    vf = v & 255;
    ui = u >> 8;
    uf = u & 255;
    a = TW_LIGHT[vi][ui] * (256 - uf) + TW_LIGHT[vi][ui + 1] * uf;
    b = TW_LIGHT[vi + 1][ui] * (256 - uf) + TW_LIGHT[vi + 1][ui + 1] * uf;
    return (a * (256 - vf) + b * vf) >> 16;
}
/* the target of one side: label and light per texel (X 0..tw_tw-1) */
static u8 *tw_tl;
static short *tw_tg;
static int tw_tw;
#define TW_HZ 644                                        /* the horizon where no crown is: the grey band's lower rows */
static int tw_open(int side, int X) { return tw_owner(side, X, 634) < 0; }
/* Decides what each strip pixel shows and how bright it should be. */
static void tw_targets(int side)
{
    for (int y = 0; y < TW_H; y++)
        for (int X = 0; X < tw_tw; X++) {
            int o = y < TW_G0 ? tw_owner(side, X, y) : -1,
                l;
            l = y >= (y >= TW_G0 && y < TW_HZ && tw_open(side, X) ? TW_HZ : TW_G0) ? TL_GROUND
                : o >= 0 ? TL_FOL
                : y < tw_outline(X) ? TL_SKY
                : TL_CLOUD;
            tw_tl[(size_t)y * tw_tw + X] = (u8)l;
            tw_tg[(size_t)y * tw_tw + X] = (short)(o >= 0 ? tw_light(side, o, X, y) : -1);
        }
}
/* Kind of thing (cloud, tree and so on) a strip pixel shows. */
static int tw_target(int side, int X, int y)
{
    (void)side;
    return X < 0 || X >= tw_tw ? TL_CLOUD : tw_tl[(size_t)y * tw_tw + X];
}
/* Brightness wanted at a strip pixel; -1 when free. */
static int tw_tlight(int X, int y) { return X < 0 || X >= tw_tw ? -1 : tw_tg[(size_t)y * tw_tw + X]; }

/* --- the canvas of one side: tw_cv (X = 1..tw_cw outwards) */
static Rgb *tw_cv;
static u8 *tw_have;
static int tw_cw;
/* Strip column of a world column. */
static int tw_X(int side, int wx) { return side ? wx - (PW - 1) : -wx; }
/* Reads a known pixel: from the picture, or from the part of the strip done so far. */
static int tw_get(int side, int wx, int y, Rgb *c)
{
    int X;
    if (y < 0 || y >= TW_H) return 0;
    if (wx >= 0 && wx < PW) {
        *c = tw_rgb[y][wx];
        return 1;
    }
    X = tw_X(side, wx);
    if (X < 1 || X > tw_cw || !tw_have[(size_t)y * tw_cw + X - 1]) return 0;
    *c = tw_cv[(size_t)y * tw_cw + X - 1];
    return 1;
}
/* the sky over the clouds: per row, a texel of the 12 columns at the edge picked by a position hash, among their sky
   texels within one step of the row's middle tone (the haze a cloud's rim leaves in the sky came out as specks); a
   row the clouds fill at the edge takes the nearest row of open sky */
static void tw_sky(int side, int X, int y, Rgb *o)
{
    for (int dy = 0; dy < TW_H; dy++)
        for (int sg = -1; sg <= 1; sg += 2) {
            int yy = y + dy * sg,
                n = 0,
                x0 = side ? PW - 12 : 0,
                k, l[12], med,
                lo = 255,
                hi = 0;
            if (yy < 0 || yy >= TW_H) continue;
            for (int x = x0; x < x0 + 12; x++) if (tw_lab[yy][x] == TL_SKY) { l[n++] = lum(tw_rgb[yy][x]); }
            if (n < 11) continue;
            for (int i = 0; i < n; i++) {
                if (l[i] < lo) lo = l[i];
                if (l[i] > hi) hi = l[i];
            }
            med = lo;                                    /* (the tone at least half the texels reach) */
            for (int t = lo; t <= hi; t++) {
                int c = 0;
                for (int i = 0; i < n; i++) c += l[i] <= t;
                if (c * 2 >= n) {
                    med = t;
                    break;
                }
            }
            n = 0;
            for (int x = x0; x < x0 + 12; x++) {
                int d = lum(tw_rgb[yy][x]) - med;
                if (tw_lab[yy][x] == TL_SKY && d <= 10 && d >= -10) n++;
            }
            k = (int)(hash3(side * 4099 + X, y, 3307) % (u32)n);
            for (int x = x0; x < x0 + 12; x++) {
                int d = lum(tw_rgb[yy][x]) - med;
                if (tw_lab[yy][x] == TL_SKY && d <= 10 && d >= -10 && k-- == 0) {
                    *o = tw_rgb[yy][x];
                    return;
                }
            }
        }
    o->r = 128;
    o->g = 152;
    o->b = 224;
}
#define TW_LW 200000                                      /* the cost of a texel of another label */
#define TW_GW 6                                           /* the weight of the crowns' light (squared luminance) */
typedef struct { short y0, y1, BW, BH, OV, OT, dy, near; } TwBand;
static int (*tw_quilt__em)[VB_MAXW];
static int (*tw_quilt__ev)[VB_MAXW];
static int (*tw_quilt__cand);
static int (*tw_quilt__errs);
static u8 (*tw_quilt__tl)[VB_MAXW];
static u8 (*tw_quilt__hv)[VB_MAXW];
static Rgb (*tw_quilt__ctx)[VB_MAXW];
static short (*tw_quilt__tg)[VB_MAXW];
/* Fills a band of the strip with pieces of the picture that show the same kind of thing. */
static void tw_quilt(int side, const TwBand *b, int seed)
{
    int W = b->BW + b->OV,
        nbk = 0,
        used[4] = { -1, -1, -1, -1 };
    static int path[VB_MAXH], tcut[VB_MAXW];
    int (*const em)[VB_MAXW] = tw_quilt__em,
        (*const ev)[VB_MAXW] = tw_quilt__ev;
    int (*const cand) = tw_quilt__cand,
        (*const errs) = tw_quilt__errs;
    u8 (*const tl)[VB_MAXW] = tw_quilt__tl,
       (*const hv)[VB_MAXW] = tw_quilt__hv;
    Rgb (*const ctx)[VB_MAXW] = tw_quilt__ctx;
    short (*const tg)[VB_MAXW] = tw_quilt__tg;
    /* (speed, the same sums: the context texels of each row as a list) */
    VbTgt *hl = (VbTgt *)malloc(sizeof *hl * VB_MAXH * VB_MAXW);
    int rs[VB_MAXH + 1];
    for (int X0 = 1; X0 <= tw_cw; X0 += b->BW)
        for (int yb = b->y0; yb < b->y1; yb += b->BH) {
            int H = b->BH + b->OT,
                ytop = yb - b->OT,
                bh = yb + b->BH > b->y1 ? b->y1 - yb : b->BH;
            int wx0 = side ? PW - 1 + X0 - b->OV : -(X0 + b->BW - 1),
                mn = 1 << 30,
                nc = 0,
                ncand = 0,
                pick = -1,
                k,
                need = 0;
            for (int y = 0; y < H; y++)
                for (int j = 0; j < W; j++) {
                    int X = tw_X(side, wx0 + j),
                        yy = ytop + y;
                    tl[y][j] = (u8)(X >= 1 && yy >= 0 && yy < TW_H ? tw_target(side, X, yy) : 0);
                    tg[y][j] = (short)(tl[y][j] == TL_FOL ? tw_tlight(X, yy) : -1);
                    if (y >= b->OT && X >= 1 && X <= tw_cw && yy < TW_H && !tw_have[(size_t)yy * tw_cw + X - 1])
                        need = 1;
                }
            if (!need) {
                nbk++;
                continue;
            }
            for (int sy = ytop - b->dy; sy <= ytop + b->dy; sy += 2)
                for (int sx = 0; sx + W <= PW; sx += 2)
                    if (ncand < PW * 64 && tw_okwin(sx, sy, W, H)) cand[ncand++] = sy * PW + sx;
            if (!ncand) {
                nbk++;
                continue;
            }
            /* the context (texels already there) of the overlap */
            {
                int n = 0,
                    nl = 0;
                for (int y = 0; y < H; y++)
                    for (int j = 0; j < W; j++) {
                        int ov = side ? j < b->OV : j >= b->BW;
                        hv[y][j] = (u8)((ov || y < b->OT) && tw_get(side, wx0 + j, ytop + y, &ctx[y][j]));
                        if ((y + j) & 1) hv[y][j] = 0;   /* (a checkerboard of it) */
                        n += hv[y][j];
                        nl += tl[y][j] && !((y | j) & 1);
                    }
                if (hl) {
                    int m = 0;
                    for (int y = 0; y < H; y++) {
                        rs[y] = m;
                        for (int j = 0; j < W; j++)
                            if (hv[y][j]) {
                                hl[m].j = (short)j;
                                hl[m].o = ctx[y][j];
                                m++;
                            }
                    }
                    rs[H] = m;
                }
                for (int c = 0; c < ncand; c++) {
                    int sx = cand[c] % PW,
                        sy = cand[c] / PW,
                        ml = 0,
                        ng = 0,
                        lim = mn < (1 << 28) ? mn + mn / 8 : 1 << 29;
                    long long e = 0,
                              el,
                              eg = 0;
                    for (int y = 0; y < H; y += 2)
                        for (int j = 0; j < W; j += 2) {
                            if (tl[y][j]) ml += tl[y][j] != tw_lab[sy + y][sx + j];
                            if (tg[y][j] >= 0 && tw_gs[sy + y][sx + j] >= 0) {
                                int d = tw_gs[sy + y][sx + j] - tg[y][j];
                                eg += d * d;
                                ng++;
                            }
                        }
                    el = (nl ? (long long)ml * TW_LW * 64 / nl : 0) + (ng ? eg * 64 * TW_GW / ng : 0);
                    /* (el + e * 64 / n <= lim, e >= 0: e * 64 < (lim - el + 1) n) */
                    if (hl) {
                        long long thr = lim - el >= 0 ? (lim - el + 1) * n : -1;
                        for (int y = 0; y < H && (n ? e * 64 < thr : el <= lim); y++) {
                            const Rgb *s = &tw_rgb[sy + y][sx];
                            for (int i = rs[y]; i < rs[y + 1]; i++) e += vb_d2(hl[i].o, s[hl[i].j]);
                        }
                    } else
                        for (int y = 0; y < H && el + (n ? e * 64 / n : 0) <= lim; y++)
                            for (int j = 0; j < W; j++) if (hv[y][j]) e += vb_d2(ctx[y][j], tw_rgb[sy + y][sx + j]);
                    e = (n ? e * 64 / n : 0) + el;
                    if (e > lim) {
                        errs[c] = 1 << 29;
                        continue;
                    }
                    {
                        int d = sx - wx0,
                            dv = sy - ytop;
                        if (d < 0) d = -d;
                        if (dv < 0) dv = -dv;
                        if (d < b->near && dv < 48) e += e / 2 + 4000;        /* (no copy next to its source) */
                        for (int u = 0; u < 4; u++) {
                            int dx = sx - used[u] % PW,
                                dz = sy - used[u] / PW;
                            if (dx < 0) dx = -dx;
                            if (dz < 0) dz = -dz;
                            if (used[u] >= 0 && dx < W && dz < H) e += e / 2 + 4000;
                        }
                    }
                    errs[c] = (int)(e > (1 << 29) ? (1 << 29) : e);
                    if (errs[c] < mn) mn = errs[c];
                }
            }
            for (int c = 0; c < ncand; c++) if (errs[c] <= mn + mn / 8) nc++;
            k = (int)(hash3(side * 977 + nbk, X0, seed) % (u32)nc);
            for (int c = 0; c < ncand && pick < 0; c++) if (errs[c] <= mn + mn / 8 && k-- == 0) pick = c;
            {
                int sx = cand[pick] % PW,
                    sy = cand[pick] / PW,
                    j0 = side ? 0 : b->BW,
                    vc[VB_MAXH];
                used[nbk % 4] = cand[pick];
                for (int y = 0; y < H; y++)
                    for (int j = 0; j < W; j++) {
                        Rgb o;
                        em[y][j] = tw_get(side, wx0 + j, ytop + y, &o) ? vb_d2(o, tw_rgb[sy + y][sx + j]) : 0;
                    }
                for (int y = 0; y < H; y++) for (int j = 0; j < b->OV; j++) ev[y][j] = em[y][j0 + j];
                vb_cutpath(ev, H, b->OV, 1, path);
                for (int y = 0; y < H; y++) vc[y] = j0 + path[y];
                for (int j = 0; j < W; j++) tcut[j] = 0;
                if (b->OT > 0) vb_cutpath(em, b->OT, W, 0, tcut);
                for (int y = 0; y < b->OT + bh; y++)
                    for (int j = 0; j < W; j++) {
                        int tx = wx0 + j,
                            yy = ytop + y,
                            X = tw_X(side, tx);
                        Rgb o;
                        if ((tx >= 0 && tx < PW) || yy < 0 || yy >= TW_H || X < 1 || X > tw_cw) continue;
                        if ((side ? j < vc[y] : j > vc[y]) && tw_get(side, tx, yy, &o)) continue;
                        if (y < tcut[j] && tw_get(side, tx, yy, &o)) continue;
                        tw_cv[(size_t)yy * tw_cw + X - 1] = tw_rgb[sy + y][sx + j];
                        tw_have[(size_t)yy * tw_cw + X - 1] = 1;
                    }
            }
            nbk++;
        }
    free(hl);
}
/* the trees' foot, the grey band and the grass under them (rows y0..y1): slices 2-5 columns wide of the clean columns
   at both edges (pool: no trunk, bush or path there), the same rows, each in its own left-to-right order; the next
   slice the one whose column before it matches the strip's last column best (among those within 1/4 of the best, not
   the last 3), so the foliage tips, the band's shading and the trees' shadow on the grass stay whole and nothing
   repeats at a period; cross-faded over 4 rows into what is above.  Two passes: the foot (TW_S0..TW_S1, the columns
   beside the trunks) and the grass (from TW_S1 - 4, wider pools) */
#define TW_S0 626
#define TW_S1 650
static const short TW_SP[2][2][2] = { { { 1, 12 }, { 302, 319 } }, { { 1, 47 }, { 273, 319 } } };   /* source columns
                                                            (a slice's column before it too) */
static int (*tw_slices__cs);
static int (*tw_slices__ce);
/* Fills rows with vertical slices taken from a list of places in the picture. */
static void tw_slices(int side, int y0, int y1, const short pool[2][2], int gr, int seed)
{
    int X = 1,
        last[3] = { -1, -1, -1 },
        nsl = 0;
    int (*const cs) = tw_slices__cs,
        (*const ce) = tw_slices__ce;
    while (X <= tw_cw) {
        int w = (gr == 1 && side ? 4 : 2) + (int)(hash3(side, X, seed) % (gr == 1 && side ? 5u : 4u)),
            best = 1 << 30,
            n = 0,
            k,
            pick = -1;
        for (int r = 0; r < 2; r++)
            for (int s0 = pool[r][0]; s0 <= pool[r][1]; s0++) {
                /* the column before the slice's first one */
                int sb = side ? s0 - 1 : s0 + 1,
                    e = 0;
                int se = side ? s0 + w - 1 : s0 - w + 1;
                if (se < pool[r][0] || se > pool[r][1] || sb < 0 || sb >= PW) continue;
                for (int ya = y0; ya < y1; ya += gr) {      /* (gr rows averaged: the grass's specks no guide) */
                    Rgb a = { 0, 0, 0 },
                        c = { 0, 0, 0 };
                    int m = 0;
                    for (int y = ya; y < ya + gr && y < y1; y++, m++) {
                        Rgb o = { 0, 0, 0 };
                        tw_get(side, side ? PW - 1 + X - 1 : -(X - 1), y, &o);
                        a.r += o.r;
                        a.g += o.g;
                        a.b += o.b;
                        c.r += tw_rgb[y][sb].r;
                        c.g += tw_rgb[y][sb].g;
                        c.b += tw_rgb[y][sb].b;
                    }
                    a.r /= m;
                    a.g /= m;
                    a.b /= m;
                    c.r /= m;
                    c.g /= m;
                    c.b /= m;
                    e += vb_d2(a, c) * m;
                }
                if (s0 == last[0] || s0 == last[1] || s0 == last[2]) e += e / 2 + 20000;
                cs[n] = s0;
                ce[n] = e;
                n++;
                if (e < best) best = e;
            }
        if (!n) break;
        {
            int m = 0,
                tol = 4;
            for (int i = 0; i < n; i++) m += ce[i] <= best + best / tol;
            k = (int)(hash3(side, X, seed + 66) % (u32)m);
            for (int i = 0; i < n && pick < 0; i++) if (ce[i] <= best + best / tol && k-- == 0) pick = cs[i];
        }
        last[nsl % 3] = pick;
        nsl++;
        for (int i = 0; i < w && X <= tw_cw; i++, X++) {
            int ya = y0 > TW_HZ || !tw_open(side, X) ? y0 : TW_HZ;   /* (open sky: the clouds down to the band) */
            for (int y = ya; y < y1; y++) {
                size_t q = (size_t)y * tw_cw + X - 1;
                Rgb c = tw_rgb[y][side ? pick + i : pick - i];
                if (y < ya + 4 && tw_have[q]) c = mix(tw_cv[q], c, (y - ya + 1) * 256 / 5);
                tw_cv[q] = c;
                tw_have[q] = 1;
            }
        }
    }
}
/* the foliage's light per row (rows y +- 16): the luminance mean and spread of the strip's foliage texels (its first
   40 columns) onto the picture's (its 32 columns next to the edge), the spread at most x 0.8 .. x 1.5, fading out
   over the first 32 columns (further out the crowns keep their own light) */
/* (the lit leaves too) */
static int tw_leafy(Rgb k, int y)
{
    int c = tw_cls(k, y);
    return y < TW_G0 && c != TL_SKY && c != TL_CLOUD;
}
static int (*tw_contrast__mp);
static int (*tw_contrast__ms);
static int (*tw_contrast__k256);
/* Gives the strip's rows the picture's contrast. */
static void tw_contrast(int side)
{
    int (*const mp) = tw_contrast__mp,
        (*const ms) = tw_contrast__ms,
        (*const k256) = tw_contrast__k256;
    for (int y = 0; y < TW_H; y++) {
        long long s[2] = { 0, 0 },
                  q[2] = { 0, 0 };
        int n[2] = { 0, 0 };
        mp[y] = -1;
        for (int yy = y - 16; yy <= y + 16; yy++) {
            if (yy < 0 || yy >= TW_H) continue;
            for (int i = 0; i < 40; i++) {
                Rgb a = tw_rgb[yy][side ? PW - 1 - i : i],
                    b = tw_cv[(size_t)yy * tw_cw + i];
                int l;
                if (i < 32 && tw_leafy(a, yy)) {
                    l = lum(a);
                    s[0] += l;
                    q[0] += l * l;
                    n[0]++;
                }
                if (tw_leafy(b, yy)) {
                    l = lum(b);
                    s[1] += l;
                    q[1] += l * l;
                    n[1]++;
                }
            }
        }
        if (n[0] < 64 || n[1] < 64) continue;
        mp[y] = (int)(s[0] / n[0]);
        ms[y] = (int)(s[1] / n[1]);
        k256[y] = 256;
        {
            long long v0 = q[0] / n[0] - (long long)mp[y] * mp[y],
                      v1 = q[1] / n[1] - (long long)ms[y] * ms[y];
            if (v0 > 0 && v1 > 0) k256[y] = clampi(isqrt_i((int)(v0 * 65536 / v1)), 205, 384);
        }
    }
    for (int y = 0; y < TW_H; y++) {
        if (mp[y] < 0) continue;
        for (int X = 1; X <= tw_cw; X++) {
            Rgb *p = &tw_cv[(size_t)y * tw_cw + X - 1];
            int l = lum(*p),
                t;
            if (X > 32) break;
            if (l <= 0 || !tw_leafy(*p, y)) continue;
            t = clampi(mp[y] + (l - ms[y]) * k256[y] / 256, 1, 255);
            t = l + (t - l) * (33 - X) / 32;              /* (fading out: the crowns' own light outwards) */
            p->r = clampi(p->r * t / l, 0, 255);
            p->g = clampi(p->g * t / l, 0, 255);
            p->b = clampi(p->b * t / l, 0, 255);
        }
    }
}
/* the join: per row and label (the texel's own class), the mean colour of the strip's first 6 columns onto the
   picture's last 6 (rows y +- 3), fading out over 24 columns */
static int (*tw_join__d)[5][3];
/* Smooths the difference between the strip and the picture along the join. */
static void tw_join(int side)
{
    int (*const d)[5][3] = tw_join__d;
    for (int y = 0; y < TW_H; y++) {
        int sp[5][3], ss[5][3], np[5], ns[5];
        memset(sp, 0, sizeof sp);
        memset(ss, 0, sizeof ss);
        memset(np, 0, sizeof np);
        memset(ns, 0, sizeof ns);
        for (int yy = y - 3; yy <= y + 3; yy++) {
            if (yy < 0 || yy >= TW_H) continue;
            for (int i = 0; i < 6; i++) {
                Rgb a = tw_rgb[yy][side ? PW - 1 - i : i],
                    b = tw_cv[(size_t)yy * tw_cw + i];
                int ka = tw_cls(a, yy),
                    kb = tw_cls(b, yy);
                sp[ka][0] += a.r;
                sp[ka][1] += a.g;
                sp[ka][2] += a.b;
                np[ka]++;
                ss[kb][0] += b.r;
                ss[kb][1] += b.g;
                ss[kb][2] += b.b;
                ns[kb]++;
            }
        }
        for (int k = 0; k < 5; k++)
            for (int c = 0; c < 3; c++) d[y][k][c] = np[k] >= 4 && ns[k] >= 4 ? sp[k][c] / np[k] - ss[k][c] / ns[k] : 0;
    }
    for (int y = 0; y < TW_H; y++)
        for (int X = 1; X <= 24 && X <= tw_cw; X++) {
            Rgb *p = &tw_cv[(size_t)y * tw_cw + X - 1];
            int k = tw_cls(*p, y),
                w = X <= 4 ? 256 : (24 - X) * 256 / 20;
            p->r = clampi(p->r + d[y][k][0] * w / 256, 0, 255);
            p->g = clampi(p->g + d[y][k][1] * w / 256, 0, 255);
            p->b = clampi(p->b + d[y][k][2] * w / 256, 0, 255);
        }
}
/* the soft parts at the join: the sky's texels the quilt brought from other rows are the sky of their own row (its
   gradient: a window from 40 rows off was a shade off, a visible box), and on sky and cloud texels the first column's
   difference to the picture's edge column (per row, rows y +- 2) fades out over 8 columns, so the clouds' soft shading
   goes on without a line */
#define TW_RW(X) tw_cv[(size_t)y * tw_cw + (X) - 1]
static int (*tw_soft__d)[3];
/* Softens the strip's trees to the picture's sharpness. */
static void tw_soft(int side)
{
    int (*const d)[3] = tw_soft__d;
    for (int y = 0; y < TW_G0; y++) {                    /* the clouds up to the leaves (the quilt's windows brought
                                                            the sky round the picture's crowns: a blue rim): a run of
                                                            sky texels next to leaves where the target is cloud takes
                                                            the cloud texels beyond it, shifted by its length */
        for (int X = 1; X <= tw_cw; X++) {
            int f = 0,
                e = X,
                n;
            if (tw_target(side, X, y) != TL_CLOUD || tw_cls(TW_RW(X), y) != TL_SKY) continue;
            while (e < tw_cw && tw_target(side, e + 1, y) == TL_CLOUD && tw_cls(TW_RW(e + 1), y) == TL_SKY) e++;
            for (int xx = X - 4; xx <= e + 4 && !f; xx++) f = xx >= 1 && xx <= tw_cw && tw_leafy(TW_RW(xx), y);
            n = e - X + 1;
            if (f && n <= 10) {
                int up = e + n <= tw_cw && tw_cls(TW_RW(e + 1 <= tw_cw ? e + 1 : tw_cw), y) == TL_CLOUD,
                    dn = X - n >= 1 && tw_cls(TW_RW(X - 1 >= 1 ? X - 1 : 1), y) == TL_CLOUD;
                for (int xx = X; xx <= e && (up || dn); xx++) {
                    Rgb c = up ? TW_RW(xx + n) : TW_RW(xx - n);
                    if (tw_cls(c, y) == TL_CLOUD) TW_RW(xx) = c;
                }
            }
            X = e;
        }
    }
    for (int y = 0; y < TW_H; y++)
        for (int X = 1; X <= tw_cw; X++) {
            Rgb *p = &tw_cv[(size_t)y * tw_cw + X - 1];
            /* (sky all round: not a cloud's rim; or a lone light texel of a cloud's rim in the open sky) */
            int k = tw_cls(*p, y),
                ns = 0;
            if (k != TL_SKY && k != TL_CLOUD) continue;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int yy = y + dy,
                        xx = X + dx;
                    if ((dx || dy) && (yy < 0 || yy >= TW_H || xx < 1 || xx > tw_cw
                                       || tw_cls(tw_cv[(size_t)yy * tw_cw + xx - 1], yy) == TL_SKY))
                        ns++;
                }
            if (ns == 8 || (k == TL_CLOUD && ns >= 7)) tw_sky(side, X, y, p);
        }
    for (int y = 0; y < TW_H; y++) {
        int s[3] = { 0, 0, 0 },
            n = 0;
        for (int yy = y - 2; yy <= y + 2; yy++) {
            Rgb a, b;
            int ka, kb;
            if (yy < 0 || yy >= TW_H) continue;
            a = tw_rgb[yy][side ? PW - 1 : 0];
            b = tw_cv[(size_t)yy * tw_cw];
            ka = tw_cls(a, yy);
            kb = tw_cls(b, yy);
            if ((ka != TL_SKY && ka != TL_CLOUD) || (kb != TL_SKY && kb != TL_CLOUD)) continue;
            s[0] += a.r - b.r;
            s[1] += a.g - b.g;
            s[2] += a.b - b.b;
            n++;
        }
        for (int c = 0; c < 3; c++) d[y][c] = n >= 3 ? s[c] / n : 0;
    }
    for (int y = 0; y < TW_H; y++)
        for (int X = 1; X <= 8 && X <= tw_cw; X++) {
            Rgb *p = &tw_cv[(size_t)y * tw_cw + X - 1];
            int k = tw_cls(*p, y),
                w = (9 - X) * 256 / 8;
            if (k != TL_SKY && k != TL_CLOUD) continue;
            p->r = clampi(p->r + d[y][0] * w / 256, 0, 255);
            p->g = clampi(p->g + d[y][1] * w / 256, 0, 255);
            p->b = clampi(p->b + d[y][2] * w / 256, 0, 255);
        }
}
#undef TW_RW
static u8 (*tw_pal__seen);
/* Collects the picture's own colours, so the strips use no others. */
static void tw_pal(void)
{
    u8 (*const seen) = tw_pal__seen;
    memset(seen, 0, (sizeof *seen * (32768)));
    memset(qhave, 0, (sizeof *qhave * (32768)));
    npal = 0;
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW; x++) {
            u16 c = tw_pic[y][x] & 0x7FFF;
            if (!seen[c] && npal < 256 && c) {
                seen[c] = 1;
                pal[npal++] = tw_pic[y][x];
            }
        }
}
/* the trunks: the picture's trunk texels under the crown, at the same rows (the same perspective and scale), not
   mirrored (see tw_trunk) */
static int tw_bark(Rgb k) { return !(k.g > k.r); }
#define TW_FOOT 28 /* the foot's reach either side at most: the picture's feet are whole (the user, 2026-12-15: the
                      trees floated and their feet were cut; each tree's own reach `hf` cut the foot's run short) */
/* under a crown the picture shows no open grass: the leaves hang to row 640 and the trunk stands on its foot.
   The strip's rows from TW_S0 on are made as the open band between two trees, so the trees stood ~7 rows over the
   ground: there the crown's columns take the picture's texels under its own tree at the same rows and the same
   place from the trunk's axis (the source's 81 columns round its axis going round further out), where they are
   leaves or bark. */
static void tw_skirt(int side, int i)
{
    const TwTree *t = &TW_T[side][i];
    int src = t->src >= 0 ? t->src : side ? 284 : 33,
        lo = clampi(src - 40, 0, PW - 1),
        hi = clampi(src + 40, 0, PW - 1),
        wc = side ? PW - 1 + t->c : -t->c;
    for (int y = TW_S0 - 4; y < TW_G0; y++)
        for (int dx = -80; dx <= 80; dx++) {
            int X = tw_X(side, wc + dx),
                sx = lo + fmodi(src + dx - lo, hi - lo + 1);
            Rgb k;
            size_t q;
            if (X < 1 || X > tw_cw || tw_owner(side, X, y) != i) continue;
            k = tw_rgb[y][sx];
            if (!(tw_leafy(k, y) || tw_bark(k) || lum(k) < 60)) continue;
            /* (no trunk here: tw_trunk draws each tree's base as one piece) */
            for (int n = 1; tw_bark(k) && n < 12; n++)
                k = tw_rgb[y][lo + fmodi(src + dx + n * 9 - lo, hi - lo + 1)];
            if (tw_bark(k)) continue;
            q = (size_t)y * tw_cw + X - 1;
            tw_cv[q] = k;
            tw_have[q] = 1;
        }
}
/* (the user, 2026-12-15: in the strips the trunk and its foot were not joined as on the picture's trees: the trunk was
   the left part of the source's only, of the foot only the run through the axis was there (the left tree's foot is
   two mounds, one either side of the trunk: one was lost and the other stood beside the trunk), the leaves round the
   trunk's base were another tree's and lighter, and a tree behind another showed a foot and no trunk.)  So a tree's
   base is one piece, drawn for every tree, back to front, over what is there: the trunk's dark texels round the
   source's trunk axis (left tree 34, right tree 287) from row 580-597 (each tree its own) down to row 617, then the
   source's rows 618-644 whole round that axis (the dark leaves that wrap the trunk's base, the trunk, the leaves
   that hang over the mounds: all texels within 9 columns, thinning out to 16) with every bark texel of the mounds
   (rows 640-644, up to TW_FOOT columns away), and the foot's run on the grey band (rows 645-648).
   Rows: the picture's (at the spawn camera the frame's row + 432). */
static void tw_trunk(int side, int i)
{
    const TwTree *t = &TW_T[side][i];
    int wc = side ? PW - 1 + t->c : -t->c,
        ax, hi,
        y0 = 580 + (int)(hash3(side * 8 + i, 77, 5) % 18u),  /* (not every trunk from the same row) */
        /* (the user, 2026-12-15: "odd that they are all the same at the bottom": every other base or so is the
           source's turned left to right, each foot's two ends are shorter by 0-9 columns, the leaves round the
           base reach 6-11 columns and one tree in three has no leaf over its mounds) */
        vh = (int)hash3(side * 8 + i, 31, 9),
        mir = vh & 1,
        ta = (vh >> 1) % 10,
        tb = (vh >> 5) % 10,
        rl = 6 + (vh >> 9) % 6,
        nolf = (vh >> 13) % 3 == 0;
    if (t->src < 0) return;
    ax = t->src < 160 ? 34 : 287;
    hi = t->src < 160 ? 47 : PW - 1;                     /* (the left tree: the tower's foot from column 49) */
    for (int y = 580; y < 649; y++) {
        int foot = y >= 645,
            base = y >= 618 && !foot,
            a = 6,
            b = 6;
        if (foot) {                                      /* the run through the axis */
            int g = 0;
            for (a = 0; a < TW_FOOT && ax - a - 1 >= 0; a++) {
                if (tw_bark(tw_rgb[y][ax - a - 1])) g = 0;
                else if (++g > 2) break;
            }
            a -= g;
            if (a < 0) a = 0;
            g = 0;
            for (b = 0; b < TW_FOOT && ax + b + 1 < PW; b++) {
                if (tw_bark(tw_rgb[y][ax + b + 1])) g = 0;
                else if (++g > 2) break;
            }
            b -= g;
            if (b < 0) b = 0;
            a -= ta * (649 - y) / 4;                     /* (the lowest row the longest: a point, not a cut) */
            b -= tb * (649 - y) / 4;
            if (a < 0) a = 0;
            if (b < 0) b = 0;
        } else if (base) a = b = TW_FOOT;
        for (int e = -a; e <= b; e++) {
            int dx = mir ? -e : e,
                X = tw_X(side, wc + dx),
                sx = ax + e,
                d = e < 0 ? -e : e;
            Rgb k;
            size_t q;
            if (X < 3 || X > tw_cw || sx < 0 || sx >= PW) continue;
            k = tw_rgb[y][sx];
            if (foot) {
                if (!tw_bark(k)) continue;
            } else if (base) {
                int in = d <= rl || (d <= rl + 7 && (int)(hash3(side * 8 + i, dx, y) % 8u) >= d - rl);
                if (sx > hi || !(in || (y >= 640 && tw_bark(k)))) continue;
                if (y >= 640 && tw_bark(k) && d > TW_FOOT - (e < 0 ? ta : tb)) continue;
                if (y >= 641 && nolf && !tw_bark(k)) continue;
                /* (not the grass beside the mounds: it cut a wedge into the next tree's foot) */
                if (y >= 640 && !tw_bark(k) && k.r * 5 >= k.g * 4) continue;
            } else {
                if (!((tw_bark(k) && lum(k) < 110) || lum(k) < 45)) continue;
                if (y < y0 || d > 1 + (y - y0) / 2) continue;   /* (it comes out of the leaves as a point) */
            }
            q = (size_t)y * tw_cw + X - 1;
            tw_cv[q] = k;
            tw_have[q] = 1;
        }
    }
}
/* the flank of a tree whose tip is in the picture, in its first 48 rows (narrower than the quilt's windows): the
   picture's own leaves of the same row, 7-9 columns towards the tree's axis (moved, not mirrored), inside the
   crown's outline */
static void tw_flank(int side, int i)
{
    const TwTree *t = &TW_T[side][i];
    if (t->c > 0) return;
    for (int y = t->tip; y < t->tip + 48; y++)
        for (int X = 1; X <= 12 && X <= tw_cw; X++) {
            int sh = 7 + (int)(hash3(side, i, y) % 3u),
                sx = side ? PW - 1 + X - sh : -X + sh;
            Rgb k;
            if (tw_owner(side, X, y) != i || sx < 0 || sx >= PW) continue;
            k = tw_rgb[y][sx];
            if (tw_leafy(k, y)) {
                tw_cv[(size_t)y * tw_cw + X - 1] = k;
                tw_have[(size_t)y * tw_cw + X - 1] = 1;
            }
        }
}
/* Draws the side strips of the green tower. */
static void tw_build(int pad)
{
    if (!ws_need_tw_build()) return;
    free(tw_strip);
    tw_strip = calloc((size_t)2 * pad * TW_H, 2);
    tw_pad = pad;
    if (!tw_strip) return;
    tw_cw = pad + 32;
    tw_tw = tw_cw + 64;
    tw_cv = (Rgb *)malloc(sizeof(Rgb) * (size_t)tw_cw * TW_H);
    tw_have = (u8 *)malloc((size_t)tw_cw * TW_H);
    tw_tl = (u8 *)malloc((size_t)tw_tw * TW_H);
    tw_tg = (short *)malloc(sizeof(short) * (size_t)tw_tw * TW_H);
    if (!tw_cv || !tw_have || !tw_tl || !tw_tg) {
        free(tw_cv);
        free(tw_have);
        free(tw_tl);
        free(tw_tg);
        tw_cv = 0;
        tw_have = 0;
        tw_tl = 0;
        tw_tg = 0;
        return;
    }
    tw_pal();
    tw_analyse();
    for (int side = 0; side < 2; side++) {
        int ytop = TW_H;
        memset(tw_have, 0, (size_t)tw_cw * TW_H);
        tw_outline_make(side);
        tw_outline_cols(side);
        tw_targets(side);
        /* (not the strip's width: a wider one starts the same) */
        for (int X = 1; X < TW_OLW; X++) {
            int c = tw_outline(X);
            if (c < ytop) ytop = c;
        }
        ytop -= 24;
        for (int y = 0; y < ytop + 8; y++)                   /* the sky (the quilt's first rows overlap it) */
            for (int X = 1; X <= tw_cw; X++) {
                tw_sky(side, X, y, &tw_cv[(size_t)y * tw_cw + X - 1]);
                if (y < ytop) tw_have[(size_t)y * tw_cw + X - 1] = 1;
            }
        {
            TwBand a = { (short)ytop, 532, 14, 14, 8, 6, 48, 48 },
                   c = { 532, TW_HZ, 14, 14, 8, 6, 160, 48 };
            tw_quilt(side, &a, 8101 + side);
            tw_quilt(side, &c, 8201 + side);
            tw_slices(side, TW_S0, TW_S1, TW_SP[0], 1, 9311);
            tw_slices(side, TW_S1 - 4, TW_H, TW_SP[1], 6, 9411);
        }
        for (int i = 0; i < TW_NT; i++) tw_skirt(side, i);
        for (int r = 0; r < TW_NT; r++) {                    /* back to front: 3 .. the last one, then 0, 1, 2 */
            int i = r < TW_NT - TW_NT0 ? r + TW_NT0 : r - (TW_NT - TW_NT0);
            tw_flank(side, i);
            tw_trunk(side, i);
        }
        tw_contrast(side);
        tw_join(side);
        tw_soft(side);
        /* left, the shadow on the grass under the back tree (the picture's columns 0-17, rows 644-646) went on 28
           columns into the strip and stopped at a straight cut (the user, 2026-12-15): it ends as a point, the lower
           row the longer, with the grass of the same row 14 columns further out */
        if (!side)
            for (int y = 643; y <= 646; y++)
                for (int X = y == 646 ? 23 : y == 645 ? 17 : 27; X <= 28 && X + 14 <= tw_cw; X++)
                    tw_cv[(size_t)y * tw_cw + X - 1] = tw_cv[(size_t)y * tw_cw + X + 13];
#ifdef WS_BACKDROP_MAIN
        if (getenv("WSB_TL"))                            /* research: the target labels, blended */
            for (int y = 0; y < TW_H; y++)
                for (int X = 1; X <= tw_cw; X++) {
                    static const Rgb LC[5] = { { 0, 0, 0 }, { 0, 0, 255 }, { 255, 255, 255 }, { 0, 255, 0 },
                                               { 255, 255, 0 } };
                    Rgb *p = &tw_cv[(size_t)y * tw_cw + X - 1];
                    *p = mix(*p, LC[tw_target(side, X, y)], 96);
                }
#endif
        for (int y = 0; y < TW_H; y++)
            for (int X = 1; X <= pad; X++)
                tw_strip[(size_t)y * 2 * pad + (side ? pad + (X - 1) : pad - X)] =
                    quant(tw_cv[(size_t)y * tw_cw + X - 1]);
    }
    free(tw_cv);
    free(tw_have);
    free(tw_tl);
    free(tw_tg);
    tw_cv = 0;
    tw_have = 0;
    tw_tl = 0;
    tw_tg = 0;
}
#ifdef WS_BACKDROP_MAIN
/* standalone: wsb 16:4 PIC.raw PAD OUT.ppm (PIC.raw: 320 x 672 15-bit LE, PORT_WS_BACKDROP_DUMP) */
static int tw_main(int argc, char **argv)
{
    if (!ws_need_tw_main()) return 0;
    FILE *f;
    int pad;
    if (argc < 4 || !(f = fopen(argv[1], "rb"))) {
        fprintf(stderr, "usage: wsb 16:4 PIC.raw PAD OUT.ppm\n");
        return 1;
    }
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW; x++) {
            u8 b[2];
            if (fread(b, 1, 2, f) != 2) return 1;
            tw_pic[y][x] = (u16)(b[0] | b[1] << 8);
        }
    fclose(f);
    pad = atoi(argv[2]);
    tw_build(pad);
    if (!tw_strip || !(f = fopen(argv[3], "wb"))) return 1;
    fprintf(f, "P6 %d %d 255\n", PW + 2 * pad, TW_H);
    for (int y = 0; y < TW_H; y++)
        for (int x = 0; x < PW + 2 * pad; x++) {
            u16 c = x < pad ? tw_strip[(size_t)y * 2 * pad + x]
                    : x >= pad + PW ? tw_strip[(size_t)y * 2 * pad + x - PW]
                    : tw_pic[y][x - pad];
            u8 rgb[3] = { (u8)(r5(c) << 3), (u8)(g5(c) << 3), (u8)(b5(c) << 3) };
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
    {
        u32 h = 2166136261u;
        for (size_t i = 0; i < (size_t)2 * pad * TW_H; i++) h = (h ^ tw_strip[i]) * 16777619u;
        printf("strip hash %08x\n", h);
    }
    return 0;
}
#endif

/* --- the village's house with the wall (AREA05 s1 / s3): the rows --zoom-out shows over the frame (docs/PORT.md
   "Zoom out"; kept with the strips, hl_xs / hl_xc; under the frame the letterbox stays: the bushes are cut by the
   picture's last row).  Over the picture there is the overcast sky (white along most of the first row), the tips of
   a few conifers and the house's roof, cut two courses of tiles up:
   - the sky is white (the sky ramps' top) with soft grey cloud (their low end) where two octaves of noise run
     high, coming out of the first row's sky in 16 rows, wider row by row;
   - a conifer cut by the first row is closed: its first rows turned over, drawn in towards the middle of its run
     (a tip between a cone and a dome, as high as 0.55 of the run, 12 rows at most);
   - the roof goes on four courses (a course is 6 rows; the picture's first 12 rows repeated, the tiles' columns
     upright), its hips leaning in as measured (2 columns every 3 rows, the hip tiles' 3 columns carried along them),
     and ends in a ridge: a line of round tiles end to end, 4 rows (the tiles' tones by row, a joint every 9). */
#define A5_ZRL 95                                         /* the roof at the first row: first / last column */
#define A5_ZRR 225
#define A5_ZRK 24                                         /* its rows over the frame */
static int a5_zgreen(int x) { return a5_green(zh_f(x, 0)) || a5_green(zh_f(x, 1)); }
/* Draws the rows above and below the house with the stone wall. */
static void a5_zrows(int pad)
{
    const int zw = PW + 2 * pad;
    short *ra = malloc(sizeof *ra * (size_t)zw * 2);     /* per column: its run of conifer at the first row */
    if (!ra) return;
    zh_pad = pad;
    for (int i = 0; i < zw; ) {
        int j = i;
        if (!a5_zgreen(i - pad)) {
            ra[2 * i] = ra[2 * i + 1] = 0;
            i++;
            continue;
        }
        while (j < zw && a5_zgreen(j - pad)) j++;
        for (int k = i; k < j; k++) {
            ra[2 * k] = (short)(i - pad);
            ra[2 * k + 1] = (short)(j - i);
        }
        i = j;
    }
    for (int q = 0; q < HL_ZR; q++)
        for (int x = -pad; x < PW + pad; x++) {
            u16 t = 0;
            if (q < HL_ZT) {
                int k = HL_ZT - q,                       /* (rows over the frame's first) */
                    side = x >= PW / 2,
                    w = ra[2 * (x + pad) + 1];
                Rgb c, f;
                {   /* the sky: white, with soft grey cloud where two octaves of noise run high */
                    int n = (noise(x, -k, 48, 20, 941) * 2 + noise(x, -k, 23, 11, 943)) / 3,
                        g = clampi((n - 128) * 5 - 60, 0, 200),
                        m = x < 0 ? 0 : x >= PW ? 256 : x * 256 / PW;    /* (one ramp into the other across the picture) */
                    c = mix(mix(ramp(&A5_rsky[0], 244), ramp(&A5_rsky[1], 244), m),
                            mix(ramp(&A5_rsky[0], 40), ramp(&A5_rsky[1], 40), m), g);
                    (void)side;
                }
                if (k <= 16) {                           /* out of the first row's sky, wider with the rows */
                    int sm[3] = { 0, 0, 0 },
                        cn = 0;
                    for (int d = -2 - k; d <= 2 + k; d++) {
                        f = zh_f(x + d, 0);
                        if (x + d < -pad || x + d >= PW + pad || !a5_sky(f)) continue;
                        sm[0] += f.r;
                        sm[1] += f.g;
                        sm[2] += f.b;
                        cn++;
                    }
                    if (cn) {                            /* (less where a tree or the roof takes the row) */
                        f.r = sm[0] / cn;
                        f.g = sm[1] / cn;
                        f.b = sm[2] / cn;
                        c = mix(c, f, (256 - k * 16) * cn / (2 * k + 5));
                    }
                }
                if (w) {                                 /* a conifer's tip */
                    int h = clampi(w * 11 / 20, 2, 12),
                        c2 = ra[2 * (x + pad)] * 2 + w,  /* (its middle x 2) */
                        d = 2 * x + 1 - c2;              /* (x 2) */
                    if (k <= h) {
                        int hw = (w * isqrt_i((h * h - (k - 1) * (k - 1)) * 4096 / (h * h)) / 64       /* x 2 */
                                  + w * (h - k + 1) / h) / 2;
                        hw += (int)(hash3(x, k, 931) & 3) - 1;
                        if (hw > 0 && (d < 0 ? -d : d) <= hw) {
                            Rgb g = zh_f((c2 + d * w / hw) >> 1, k - 1);
                            if (a5_green(g) || lum(g) < 150) c = g;
                        }
                    }
                }
                if (x >= 0 && x < PW && k <= A5_ZRK) {             /* the roof */
                    int xl = A5_ZRL + (2 * k + 1) / 3,
                        xr = A5_ZRR - (2 * k + 1) / 3,
                        s = (12 - k % 12) % 12;
                    if (x >= xl && x <= xr) {
                        int el = A5_ZRL - (2 * s + 1) / 3,          /* (the hips at the source row) */
                            er = A5_ZRR + (2 * s + 1) / 3;
                        if (x < xl + 3) c = rgb15(pic[s][el + x - xl]);
                        else if (x > xr - 3) c = rgb15(pic[s][er + x - xr]);
                        else c = rgb15(pic[s][x]);
                    }
                } else if (x >= 0 && x < PW && k <= A5_ZRK + 4) {  /* its ridge: a line of round tiles end to end */
                    static const short SRC[4] = { 5, 9, 8, 6 }, GAIN[4] = { 150, 240, 256, 256 };
                    int xl = A5_ZRL + (2 * A5_ZRK + 1) / 3 - 1,
                        xr = A5_ZRR - (2 * A5_ZRK + 1) / 3 + 1,
                        i = k - A5_ZRK - 1;
                    if (x >= xl && x <= xr && !((i == 0 || i == 3) && (x == xl || x == xr))) {
                        int sm[3] = { 0, 0, 0 },
                            gn = GAIN[i] * ((x - xl) % 9 == 8 ? 200 : 256) / 256;
                        for (int u = 120; u < 200; u++) {
                            Rgb e = rgb15(pic[SRC[i]][u]);
                            sm[0] += e.r;
                            sm[1] += e.g;
                            sm[2] += e.b;
                        }
                        c.r = sm[0] / 80 * gn / 256;
                        c.g = sm[1] / 80 * gn / 256;
                        c.b = sm[2] / 80 * gn / 256;
                    }
                }
                t = th_15(c);
            }
            if (x < 0) hl_xs[(size_t)q * 2 * pad + pad + x] = t;
            else if (x >= PW) hl_xs[(size_t)q * 2 * pad + pad + x - PW] = t;
            else hl_xc[q][x] = t;
        }
    free(ra);
}
