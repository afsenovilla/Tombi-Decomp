/* runtime/ws_backdrop.c: AREA17 s1, the Iron Castle's entrance (included there; docs/PORT.md "More rooms with
 * picture strips").
 *
 * A 320 x 384 picture, CLUT (128, 511): rows 0-255 from pages (128, 0) (256 columns) and (256, 0) (64 more), rows
 * 256-383 from page (256, 0) u 64.. (192 columns from v 0, 128 from v 128); four sprites, the first at frame row
 * -144, so the frame shows the picture's rows 144-383.  ic_take() makes the strips for all 384 rows once and hands
 * the 224 the frame shows (port_ws_backdrop_dy), wherever the game puts the picture.
 *
 * Measured on the picture (its own rows), at the edges of the part the frame shows:
 *   - sky: a flat blue, clouds low over the horizon (at the left edge rows 205-262, at the right one 190-254);
 *   - left: a thin far chain leaves on rows 232-247, coming down 1 row per column (its links repeat every (12, 11));
 *     the big chain leaves on rows 276-320, coming down 2 rows per column (links every (17, 34)); its shadow lies on
 *     the grass at columns 0-20, row 350, so it meets the ground some 25 columns out; behind it the castle's copper
 *     skirt, its top on row 264 at the edge and falling 0.9 rows per column; grass from row 346;
 *   - right: the skirt's top on row 254, falling 0.75 rows per column; the big near chain leaves on rows 318-352
 *     (links every (31, 34)) and goes out of the frame's bottom; grass from row 353.
 *
 * The strips:
 *   - sky: the row's own blue, clouds as two octaves of noise low over the horizon; the edge's own cloud fades into
 *     them over 40 columns;
 *   - grass: the row's own green with grain, its tone at the edge fading out over 30 columns;
 *   - beside the castle, three copper ribs a side fanning from an apex at the picture's edge down to the grass
 *     (ic_ribs): cylinders with the texture of the picture's own lobe, rounded feet, rivets, a shadow on the grass;
 *   - the chains: each texel is the chain's own texel one or more link periods back (never mirrored); all three go on
 *     to the frame's edge.  The left big one meets the ground at the picture's bottom, where the shadow band the
 *     picture shows at its edge (falling 0.55 rows a column outwards) reaches it: the band is carried on to there.
 * Integers only; a texel depends on its place, not on the strip's width. */
#define IC_HM 1229 /* the ROOMS row's mark (no picture has this height) */
#define IC_H 384
static void gen_ic(int pad) { (void)pad; } /* (the table's gen: ic_take makes the strips) */
static u16 (*ic_p)[PW];
static u8 (*ic_k)[PW]; /* 1 grass, 2 copper, 4 sky, 8 chain / grey, 16 dark chain */
static int (*ic_l)[PW];
static int ic_g0, ic_g1, (*ic_sky)[3], (*ic_grow)[3], (*ic_cr)[3];
static const int IC_GT[2] = { 346, 353 },
                 IC_T0[2] = { 264, 254 };

static int ic_icmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static int (*ic_measure__sum)[3];
static int (*ic_measure__cnt);
static int (*ic_measure__tmp)[3];
static int (*ic_measure__srt);
static int (*ic_measure__ok);
/* sorts the texels into classes (ic_k, ic_l) and measures the copper's ramp, the sky's blue and the grass' green
   per row */
static void ic_measure(void)
{
    int (*const sum)[3] = ic_measure__sum,
        (*const cnt) = ic_measure__cnt,
        (*const tmp)[3] = ic_measure__tmp,
        (*const srt) = ic_measure__srt,
        (*const ok) = ic_measure__ok;
    memset(sum, 0, (sizeof *sum * (256)));
    memset(cnt, 0, (sizeof *cnt * (256)));
    for (int y = 0; y < IC_H; y++)
        for (int x = 0; x < PW; x++) {
            Rgb c = rgb15(ic_p[y][x]);
            int luma = lum(c),
                k = 0;
            if (c.g > c.r + 30 && c.g > c.b + 30)
                k = 1;
            else if (c.r > c.g + 12 && c.g >= c.b)
                k = 2;
            else if (c.b - c.r >= 45)
                k = 4;
            else
                k = 8 | ((luma < 150 && c.b - c.r < 30) ? 16 : 0);
            ic_k[y][x] = (u8)k;
            ic_l[y][x] = luma;
            if (k == 2) {
                sum[luma][0] += c.r;
                sum[luma][1] += c.g;
                sum[luma][2] += c.b;
                cnt[luma]++;
            }
        }
    /* the copper's ramp: the mean of the 400 texels nearest in tone */
    for (int L = 0; L < 256; L++) {
        int a = L,
            b = L,
            n = cnt[L],
            s[3] = { sum[L][0], sum[L][1], sum[L][2] };
        while (n < 400 && (a > 0 || b < 255)) {
            if (a > 0) {
                a--;
                n += cnt[a];
                for (int k = 0; k < 3; k++) s[k] += sum[a][k];
            }
            if (n < 400 && b < 255) {
                b++;
                n += cnt[b];
                for (int k = 0; k < 3; k++) s[k] += sum[b][k];
            }
        }
        for (int k = 0; k < 3; k++) tmp[L][k] = n ? s[k] / n : 0;
    }
    for (int L = 0; L < 256; L++)
        for (int k = 0; k < 3; k++) {
            int s = 0,
                n = 0;
            for (int d = -3; d <= 3; d++)
                if (L + d >= 0 && L + d < 256) {
                    s += tmp[L + d][k];
                    n++;
                }
            ic_cr[L][k] = s / n;
        }
    for (int y = 0; y < IC_H; y++) { /* the sky's blue per row: its darkest quarter (no cloud) */
        int n = 0,
            cut,
            s[3] = { 0, 0, 0 },
            kept = 0;
        for (int x = 0; x < PW; x++) {
            Rgb c = rgb15(ic_p[y][x]);
            if (c.b - c.r >= 90) srt[n++] = ic_l[y][x];
        }
        ok[y] = n >= 12;
        if (!ok[y]) continue;
        qsort(srt, (size_t)n, sizeof(int), ic_icmp);
        cut = srt[(n / 4 > 4 ? n / 4 : 4) - 1];
        for (int x = 0; x < PW; x++) {
            Rgb c = rgb15(ic_p[y][x]);
            if (c.b - c.r >= 90 && ic_l[y][x] <= cut) {
                s[0] += c.r;
                s[1] += c.g;
                s[2] += c.b;
                kept++;
            }
        }
        for (int k = 0; k < 3; k++) ic_sky[y][k] = s[k] / kept;
    }
    {   /* ... then the most frequent sky colour of the 9 rows around: the mean above came out a level darker than
         * the picture's plain sky (a line at the join) and changed from row to row (streaks) */
        int *vals = malloc(sizeof(int) * 9 * PW);
        for (int y = 0; vals && y < IC_H; y++) {
            int n = 0, best = -1, bestn = 0, run = 0;
            for (int d = -4; d <= 4; d++)
                if (y + d >= 0 && y + d < IC_H)
                    for (int x = 0; x < PW; x++) {
                        Rgb c = rgb15(ic_p[y + d][x]);
                        if (c.b - c.r >= 90) vals[n++] = ic_p[y + d][x] & 0x7FFF;
                    }
            if (n < 40) continue;
            qsort(vals, (size_t)n, sizeof(int), ic_icmp);
            for (int i = 0; i < n; i++) {
                run = i && vals[i] == vals[i - 1] ? run + 1 : 1;
                if (run > bestn) {
                    bestn = run;
                    best = vals[i];
                }
            }
            if (bestn * 5 >= n) {
                Rgb c = rgb15((u16)best);
                ic_sky[y][0] = c.r;
                ic_sky[y][1] = c.g;
                ic_sky[y][2] = c.b;
                ok[y] = 1;
            }
        }
        free(vals);
    }
    for (int y = 0; y < IC_H; y++)
        if (!ok[y])
            for (int d = 1; d < IC_H; d++) {
                int t = y - d >= 0 && ok[y - d] ? y - d : y + d < IC_H && ok[y + d] ? y + d : -1;
                if (t >= 0) {
                    for (int k = 0; k < 3; k++) ic_sky[y][k] = ic_sky[t][k];
                    break;
                }
            }
    ic_g0 = -1;
    ic_g1 = -1;
    for (int y = 0; y < IC_H; y++) { /* the grass' green per row, without the shadows on it */
        int n = 0,
            cut,
            s[3] = { 0, 0, 0 },
            kept = 0;
        for (int x = 0; x < PW; x++)
            if (ic_k[y][x] == 1) srt[n++] = ic_l[y][x];
        if (n <= 60) continue;
        qsort(srt, (size_t)n, sizeof(int), ic_icmp);
        cut = srt[n / 2] - 6;
        for (int x = 0; x < PW; x++)
            if (ic_k[y][x] == 1 && ic_l[y][x] >= cut) {
                Rgb c = rgb15(ic_p[y][x]);
                s[0] += c.r;
                s[1] += c.g;
                s[2] += c.b;
                kept++;
            }
        for (int k = 0; k < 3; k++) ic_grow[y][k] = s[k] / kept;
        if (ic_g0 < 0) ic_g0 = y;
        ic_g1 = y;
    }
}

/* the skirt's tone from its top to the grass, as the edge's own copper (the chain in front of it bridged) */
static void ic_prof(int side, int *profile, int n)
{
    int edge_lum[128],
        last = -1;
    for (int i = 0; i < n; i++) {
        int s = 0,
            c = 0;
        for (int x = 0; x < 4; x++) {
            int px = side ? PW - 4 + x : x;
            if (ic_k[IC_T0[side] + i][px] == 2) {
                s += ic_l[IC_T0[side] + i][px];
                c++;
            }
        }
        edge_lum[i] = c >= 3 ? s / c : -1;
    }
    for (int i = 0; i < n; i++) {
        if (edge_lum[i] < 0) continue;
        if (last < 0)
            for (int k = 0; k < i; k++) edge_lum[k] = edge_lum[i];
        else
            for (int k = last + 1; k < i; k++)
                edge_lum[k] = edge_lum[last] + (edge_lum[i] - edge_lum[last]) * (k - last) / (i - last);
        last = i;
    }
    for (int k = last + 1; k < n; k++) edge_lum[k] = last >= 0 ? edge_lum[last] : 120;
    for (int i = 0; i < n; i++) {
        int s = 0;
        for (int d = -4; d <= 4; d++) s += edge_lum[clampi(i + d, 0, n - 1)];
        profile[i] = s / 9;
    }
}

/* a chain's steel: a neutral grey (the texels on its rim are mixed with what the picture has behind it, copper or
   grass: copied to a strip, where something else is behind, they were noise on its edges) */
static int ic_grey(Rgb c)
{
    int mx = c.r > c.g ? c.r : c.g,
        mn = c.r < c.g ? c.r : c.g;
    if (c.b > mx) mx = c.b;
    if (c.b < mn) mn = c.b;
    return mx - mn <= 26;
}
static int ic_chain(int side, int which, int x, int y) /* the picture's texel (x, y) is that chain's */
{
    if (x < 0 || x >= PW || y < 0 || y >= IC_H) return 0;
    if (!side && which == 0) { /* (its dark outline and its grey inside: copying the outline alone left it hollow) */
        Rgb c = rgb15(ic_p[y][x]);
        return x < 14 && abs(y - (240 - x)) <= 9 && ((ic_k[y][x] & 16) || (abs(c.b - c.r) < 24 && !(c.b - c.r >= 8 && ic_l[y][x] > 185)));
    }
    if (!side) {
        Rgb c = rgb15(ic_p[y][x]);
        return x < 19 && abs(y - (298 - 2 * x)) <= 23 && (ic_k[y][x] & 8) && ic_grey(c) &&
               !(ic_l[y][x] > 150 && c.b - c.r >= 24 && y < 270);
    }
    {
        Rgb c = rgb15(ic_p[y][x]);
        return x >= PW - 33 && abs((y - 335) - fdiv((x - 319) * 34, 31)) <= 24 && (ic_k[y][x] & 8) && ic_grey(c);
    }
}

/* (ic_chain takes 2 columns more than a link period, so that the texels of a period's last column have their
   neighbours: without them every period had a notch) ... and of its clean cut-out: 6 or more of the 9 texels around are the chain's (no spikes, no loose specks), and
   a texel on its rim is not a bright one (the rim mixed with a cloud behind) */
static int ic_chain_clean(int side, int which, int x, int y)
{
    int n = 0, rim;
    if (!ic_chain(side, which, x, y)) return 0;
    if (!side && !which) /* (the thin chain is 3 texels wide: only loose texels go) */
        return ic_chain(side, which, x > 0 ? x - 1 : x, y) + ic_chain(side, which, x < PW - 1 ? x + 1 : x, y) + ic_chain(side, which, x, y - 1) +
                       ic_chain(side, which, x, y + 1) >= 2;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) n += ic_chain(side, which, clampi(x + dx, 0, PW - 1), y + dy);
    if (n < 6) return 0;
    rim = !ic_chain(side, which, x > 0 ? x - 1 : x, y) || !ic_chain(side, which, x < PW - 1 ? x + 1 : x, y) || !ic_chain(side, which, x, y - 1) ||
          !ic_chain(side, which, x, y + 1);
    return !(rim && ic_l[y][x] > 185);
}

/* The castle's sides past the picture: copper ribs like the picture's own (the user, 2026-12-15, on a sketch: "far
   better").  Before, the skirt was one smooth brown wedge with a stepped outline and no detail beside the picture's
   riveted plates.  Three ribs a side fan out from where the skirt's top meets the picture's edge (IC_RB: that row,
   the feet's row = the grass, the width on the ground); a rib's two boundaries are that width's thirds times
   t^0.75 (t: the way down), bulging a tenth mid-height.  Across a rib (IC_SH, from its outer boundary to its inner
   crease) the light is a cylinder's, lit from the upper left; its texture is the picture's own lobe (columns 32-59,
   rows 290-347) over that lobe's mean; the outer ribs are darker; a rib ends in a rounded foot with the grass under
   it and a shadow on the grass; the first 7 columns go over from the picture's edge texel; the outer outline is
   drawn by coverage; where the ribs are too narrow to tell apart (under 16 columns in all) they are one.  Rivets:
   the picture's own (columns 61-67, rows 308-314) at IC_RV.  The chains are drawn after this, over it. */
static const short IC_RB[2][3] = { { 261, 345, 55 }, { 250, 352, 76 } };
static const short IC_SH[7][2] = { { 0, 159 }, { 20, 236 }, { 77, 328 }, { 141, 271 }, { 205, 195 }, { 238, 133 },
                                   { 256, 92 } };
static const short IC_TN[2][3] = { { 159, 195, 230 }, { 133, 128, 118 } };   /* the ribs' tone, outer to inner */
static const short IC_TI[2][3] = { { 256, 256, 256 }, { 256, 179, 133 } };   /* the side's tint */
static const short IC_RV[2][4][3] = { { { 27, 316, 179 }, { 16, 294, 205 }, { 9, 330, 230 }, { 40, 334, 154 } },
                                      { { 19, 294, 159 }, { 35, 320, 154 }, { 53, 334, 141 }, { 13, 334, 166 } } };
#define IC_W0 0    /* the ribs' width at the apex, columns */
#define IC_EB 3    /* columns toned to the picture's edge texel */
static void ic_ribs(int (*canvas)[3], int pad, int side)
{
    static const int BASE[3] = { 226, 150, 104 };
    int ytop = IC_RB[side][0],
        ybot = IC_RB[side][1],
        wid = IC_RB[side][2],
        H = ybot - ytop,
        edge_x = side ? PW - 1 : 0,
        mean[3] = { 0, 0, 0 };
    for (int y = 290; y < 348; y++)
        for (int x = 32; x < 60; x++) {
            Rgb c = rgb15(ic_p[y][x]);
            mean[0] += c.r;
            mean[1] += c.g;
            mean[2] += c.b;
        }
    for (int k = 0; k < 3; k++) mean[k] = mean[k] / (58 * 28) > 0 ? mean[k] / (58 * 28) : 1;
    for (int y = ytop; y < ybot + 2 && y < IC_H; y++) {
        int gy = clampi(y, ic_g0 + 4, ic_g1);
        Rgb ec = rgb15(ic_p[y][edge_x]);
        int ecop = ic_k[y][edge_x] == 2;
        for (int j = 0; j < pad && j <= wid + 2; j++) {
            int *p = canvas[(size_t)y * pad + j],
                acc[3] = { 0, 0, 0 },
                hit = 0;
            /* 4 x 3 samples a texel: the ribs are under a texel wide at the apex, and one sample a
             * texel gave either moire or (merged into one rib) a plain piece with nothing drawn */
            for (int sb = 0; sb < 12; sb++) {
                int d = j * 256 + 32 + 64 * (sb & 3),            /* out from the picture's edge, x 256 */
                    y8 = y * 256 + 43 + 85 * (sb >> 2),
                    yq = y8 < ybot * 256 ? y8 : ybot * 256,
                    v = (yq - ytop * 256) / H,                   /* the way down, x 256 */
                    t12 = (yq - ytop * 256) * 16 / H,
                    t = isqrt_i(t12 * isqrt_i(t12 * 4096)),      /* t^0.75, x 4096 */
                    bul = 256 + 26 * 4 * v * (256 - v) / 65536,
                    full = IC_W0 * 256 + (wid - IC_W0) * t / 16, /* the ribs' whole width, x 256 */
                    col[3] = { p[0], p[1], p[2] };
                if (v < 0) v = 0;
                for (int k = 0; k < 3; k++) {
                    int wo = full * (3 - k) / 3,
                        wi = full * (2 - k) / 3,
                        w, g, f, foot, sh, s0, nw, tk, sx, sy;
                    Rgb tx;
                    if (k > 0) wo = wo * bul / 256;
                    if (k < 2) wi = wi * bul / 256;
                    if (d < wi || d > wo) continue;
                    w = wo - wi > 1 ? wo - wi : 1;
                    g = clampi((d - wi) * 256 / w, 0, 256);      /* 0 at the inner crease, 256 at the outer boundary */
                    f = 256 - g;
                    {
                        int q = 2 * g - 256;                     /* the foot: rounded, 5 rows up at the boundaries */
                        q = q * q / 256;
                        foot = ybot * 256 - 5 * q * q / 256;
                    }
                    if (y8 > foot + 256) {                       /* under the foot: grass, in the rib's shade */
                        if (ic_g0 >= 0)
                            for (int c = 0; c < 3; c++) col[c] = ic_grow[gy][c] * 205 / 256;
                        break;
                    }
                    s0 = IC_SH[6][1];
                    for (int i = 0; i < 6; i++)
                        if (f <= IC_SH[i + 1][0]) {
                            s0 = IC_SH[i][1] + (IC_SH[i + 1][1] - IC_SH[i][1]) * (f - IC_SH[i][0]) /
                                               (IC_SH[i + 1][0] - IC_SH[i][0]);
                            break;
                        }
                    sh = s0;
                    nw = clampi((w - 256) / 4, 0, 256);          /* the lobe's texture: only where a rib is texels wide */
                    tk = IC_TN[side][k];
                    if (k == 0) tk = tk * (256 - 64 * v / 256) / 256;
                    sy = 290 + v * 57 / 256;
                    sx = 32 + (38 + 154 * (side ? 256 - f : f) / 256) * 27 / 256;
                    tx = rgb15(ic_p[clampi(sy, 290, 347)][clampi(sx, 32, 59)]);
                    {
                        int texv[3] = { tx.r, tx.g, tx.b },
                            shc[3] = { 256, 256, 256 },
                            dk = clampi(y8 - (foot - 640), 0, 640);            /* darker towards the foot */
                        if (sh < 256) {
                            shc[2] = isqrt_i(sh * 256);                          /* (the shade is redder) */
                            shc[1] = isqrt_i(shc[2] * 256);
                        }
                        for (int c = 0; c < 3; c++) {
                            int te = 256 + (texv[c] * 256 / mean[c] - 256) * nw / 256;
                            col[c] = BASE[c] * IC_TI[side][c] / 256 * te / 256 * sh / 256 * tk / 256 * shc[c] / 256;
                            col[c] = clampi(col[c] * (256 - 90 * dk / 640) / 256, 0, 255);
                        }
                    }
                    hit++;
                    break;
                }
                for (int c = 0; c < 3; c++) acc[c] += col[c];
            }
            for (int c = 0; c < 3; c++) acc[c] /= 12;
            if (j < IC_EB && ecop && hit) {                      /* the first columns take the edge texel's tone */
                int e3[3] = { ec.r, ec.g, ec.b },
                    d = j * 256 + 128;
                for (int c = 0; c < 3; c++)
                    acc[c] = (e3[c] * (12 - hit) + (e3[c] + (acc[c] - e3[c]) * d / (IC_EB * 256)) * hit) / 12;
            }
            for (int c = 0; c < 3; c++) p[c] = acc[c];
        }
    }
    for (int i = 0; i < 4; i++) {                                /* the rivets */
        int cj = IC_RV[side][i][0],
            cy = IC_RV[side][i][1];
        for (int a = -3; a <= 3; a++)
            for (int b = -3; b <= 3; b++) {
                int j = side ? cj + b : cj - b;                  /* (not mirrored: the picture's left and right) */
                Rgb c = rgb15(ic_p[311 + a][64 + b]);
                if (2 * (a * a + b * b) > 19 || j < 0 || j >= pad) continue;
                canvas[(size_t)(cy + a) * pad + j][0] = c.r * IC_RV[side][i][2] / 256;
                canvas[(size_t)(cy + a) * pad + j][1] = c.g * IC_RV[side][i][2] / 256 * (side ? 238 : 256) / 256;
                canvas[(size_t)(cy + a) * pad + j][2] = c.b * IC_RV[side][i][2] / 256 * (side ? 218 : 256) / 256;
            }
    }
    for (int y = ybot + 2; y < ybot + 9 && y < IC_H; y++)        /* their shadow on the grass */
        for (int j = 0; j < pad && j < wid + (side ? 10 : 2); j++) {
            int q = j * 256 / (wid + (side ? 10 : 2)),
                a, *p = canvas[(size_t)y * pad + j];
            q = q * q / 256;
            q = q * q / 256 * q / 256;                           /* (j / reach)^6 */
            a = 97 * (ybot + 9 - y) / 8 * (256 - q) / 256;
            if (!side && j < 22) a = j < 6 ? 0 : a * (j - 6) / 16; /* (the picture's grass is lit at its left edge,
                                                                    * above the chain's shadow) */
            for (int c = 0; c < 3; c++) p[c] = p[c] * (256 - a) / 256;
        }
}
/* both strips into ext: sky and clouds, grass, the copper skirt, the big chain's shadow, the chains */
/* The strips' clouds.  The picture's only cloud is a cumulus behind the castle: billowing round tops, an opaque
 * mottled white body, a level foot.  The strips' sky holds cumuli of the same make (the user, 2026-12-15: "redo the
 * clouds", all of one style): in every 128 x 64 cell at most one, a row of 5-7 round lobes standing on a level base
 * with 2-3 more piled on its middle, the middle ones bigger, smaller the nearer the horizon.  Returns how far inside the outline (j, y) is, x 16
 * (negative outside); *sh = 0..256 from the base up, for the shading. */
static int ic_cumulus(int side, int j, int y, int *sh)
{
    int best = -4096;
    *sh = 256;
    for (int gy = y / 64 - 1; gy <= y / 64 + 1; gy++)
        for (int gx = j / 128 - 1; gx <= j / 128 + 1; gx++) {
            u32 h = hash3(gx + side * 31, gy, 501);
            int base, R, cxm, nl, span, d = -4096, foot;
            if (gx < 0 || gy < 0 || (h & 255) > 150) continue;
            base = gy * 64 + 24 + (int)((h >> 8) % 36);
            if (base > 322) continue;
            R = clampi(8 + (316 - base) / 8, 8, 24);
            if (abs(y - base) > 5 * R / 2 + 6) continue;
            cxm = gx * 128 + 40 + (int)((h >> 16) % 60);
            nl = 5 + (int)((h >> 24) % 3);
            span = R * (nl - 1) * 3 / 4;
            if (cxm - span / 2 - R < 26) continue; /* (clear of the picture's edge) */
            for (int i = 0; i < nl + 3; i++) {
                u32 g = hash3(gx * 16 + i + side * 131, gy, 502);
                int up = i >= nl,                                 /* (the piled ones) */
                    t = up ? ((i - nl) * 2 - 2) * (nl - 1) / 4 + (int)(g >> 24) % 3 - 1 : i * 2 - (nl - 1),
                    r = R * 16 * (up ? 150 + (int)(g % 70) : 256 - 130 * abs(t) / (nl - 1) + (int)(g % 70) - 35) / 256,
                    x16 = cxm * 16 + t * span * 8 / (nl - 1) + (int)((g >> 8) % (u32)(R * 6)) - R * 3,
                    y16 = base * 16 - (up ? R * 16 * (230 + (int)((g >> 16) % 110)) / 256
                                          : r * (130 + (int)((g >> 16) % 100)) / 256),
                    bx = j * 16 + 8 - x16,
                    by = y * 16 + 8 - y16,
                    e = r - isqrt_i(bx * bx + by * by);
                if (e > d) d = e;
            }
            /* (each lobe is brightest in its middle and bluer where it meets the next: the billows' creases) */
            foot = clampi(d * 256 / (R * 7), 0, 256) * 3 / 4 + clampi((base - y) * 256 / R, 0, 256) / 4;
            {
                int ft = base * 16 - (y * 16 + 8) + 16 + (noise(j + side * 300, gy, 11, 1, 77) - 128) * 40 / 128;
                if (ft < d) d = ft;
            }
            if (d > best) {
                best = d;
                *sh = foot;
            }
        }
    return best;
}

static void ic_gen(u16 *ext, int pad)
{
    if (!ws_need_ic_gen()) return;
    static const int WHITE[3] = { 232, 236, 248 };
    static const int VEC[2][2][2] = { { { 12, 11 }, { 17, 34 } }, { { 31, 34 }, { 31, 34 } } };
    int (*canvas)[3] = malloc(sizeof(int[3]) * (size_t)IC_H * (size_t)pad);
    if (!canvas) return;
    {   /* research: the picture, raw 15-bit LE, 320 x 384 */
        const char *e = getenv("PORT_WS_BACKDROP_DUMP");
        FILE *f = e ? fopen(e, "wb") : 0;
        if (f) {
            for (int y = 0; y < IC_H; y++)
                for (int x = 0; x < PW; x++) {
                    u8 q[2] = { (u8)ic_p[y][x], (u8)(ic_p[y][x] >> 8) };
                    fwrite(q, 1, 2, f);
                }
            fclose(f);
        }
    }
    for (int side = 0; side < 2; side++) {
        int edge_x = side ? PW - 1 : 0,
            grass_top = IC_GT[side],
            skirt_top = IC_T0[side],
            skirt_rows = grass_top - skirt_top,
            profile[128], edge_cloud[IC_H], edge0[IC_H], np = 0, pf[4][4], pb[4][5][3], esky[IC_H][3];
        for (int y = 0; y < IC_H; y++) {
            int sky_lum = (ic_sky[y][0] * 3 + ic_sky[y][1] * 6 + ic_sky[y][2]) / 10,
                k = ic_k[y][edge_x];
            edge_cloud[y] =
                (k == 4 || k == 8)
                    ? clampi((ic_l[y][edge_x] - sky_lum) * 256 / (236 - sky_lum > 1 ? 236 - sky_lum : 1), 0, 256)
                    : 0;
            edge0[y] = -1;
            /* a cloud's rim can lie on the edge column itself (paler than the cloud): its amount is the most of the
             * first 4 columns, or the puff that closes it comes out paler than the picture's cloud */
            for (int x = 1; x < 4 && edge_cloud[y] > 0; x++) {
                int px = side ? PW - 1 - x : x,
                    v;
                Rgb c = rgb15(ic_p[y][px]);
                if ((ic_k[y][px] != 4 && ic_k[y][px] != 8) || c.b - c.r < 8) continue;
                v = clampi((ic_l[y][px] - sky_lum) * 256 / (236 - sky_lum > 1 ? 236 - sky_lum : 1), 0, 256);
                if (v > edge_cloud[y]) edge_cloud[y] = v;
            }
            {   /* the picture's cloud as it reaches the edge on this row (its last 3 columns): wisps, not one mass */
                int sm = 0, n = 0;
                for (int x = 0; x < 3; x++) {
                    int px = side ? PW - 1 - x : x;
                    Rgb c = rgb15(ic_p[y][px]);
                    if ((ic_k[y][px] != 4 && ic_k[y][px] != 8) || c.b - c.r < 8) continue;
                    sm += clampi((ic_l[y][px] - sky_lum) * 256 / (236 - sky_lum > 1 ? 236 - sky_lum : 1), 0, 256);
                    n++;
                }
                if (n) edge0[y] = sm / n;
            }
        }
        for (int y = 0; y < IC_H; y++)
            if (edge0[y] < 0) edge0[y] = edge_cloud[y];
        for (int y = 0; y < IC_H; y++) { /* the sky's colour: the edge column's own plain sky around that row */
            int v[13], n = 0, best = -1, bestn = 0;
            for (int d = -6; d <= 6; d++)
                if (y + d >= 0 && y + d < IC_H) {
                    Rgb c = rgb15(ic_p[y + d][edge_x]);
                    if (c.b - c.r >= 90) v[n++] = ic_p[y + d][edge_x] & 0x7FFF;
                }
            for (int i = 0; i < n; i++) {
                int m = 0;
                for (int t = 0; t < n; t++) m += v[t] == v[i];
                if (m > bestn) {
                    bestn = m;
                    best = v[i];
                }
            }
            for (int k = 0; k < 3; k++) esky[y][k] = ic_sky[y][k];
            if (bestn >= 5) {
                Rgb c = rgb15((u16)best);
                esky[y][0] = c.r;
                esky[y][1] = c.g;
                esky[y][2] = c.b;
            }
        }
        for (int y = 1; y < IC_H; y++) /* behind a chain the cloud goes on: the amounts above and below it */
            if ((ic_k[y][edge_x] & 24) && !(ic_k[y - 1][edge_x] & 24)) {
                int b = y;
                while (b < IC_H && (ic_k[b][edge_x] & 24)) b++;
                if (b < IC_H && b - y < 24)
                    for (int t = y; t < b; t++)
                        edge_cloud[t] = (edge_cloud[y - 1] * (b - t) + edge_cloud[b] * (t - y + 1)) / (b - y + 1);
            }
        np = 0;
        for (int y = 0; y < IC_H; y++) /* each run of cloud rows at the edge: closed as a lobed puff */
            if (edge_cloud[y] > 40 && (!y || edge_cloud[y - 1] <= 40)) {
                static const int CS[5][2] = { { 128, -222 }, { 222, -128 }, { 256, 0 }, { 222, 128 }, { 128, 222 } };
                int b = y, ay, ax, top = 0;
                while (b < IC_H && edge_cloud[b] > 40) b++;
                for (int t = y; t < b; t++)
                    if (edge_cloud[t] > top) top = edge_cloud[t];
                ay = (b - y) * 8;                                 /* half the run, x 16 */
                ax = ay * 3 / 5 + 64;
                if (ax > 40 * 16) ax = 40 * 16;
                if (np < 4 && b - y >= 4) {
                    int mn = ax < ay ? ax : ay;
                    pf[np][0] = (y + b) * 8;                      /* centre row x 16 */
                    pf[np][1] = ax;
                    pf[np][2] = ay;
                    pf[np][3] = top;
                    for (int i = 0; i < 5; i++) {
                        int h = (int)(hash3(side * 7 + i, y, 77) & 0xffff),
                            r = mn * (77 + h % 40) / 256,
                            cj = ax * CS[i][0] / 256 * (200 + (h >> 8) % 40) / 256,
                            cy = pf[np][0] + ay * CS[i][1] / 256 * 216 / 256;
                        if (cj - r < 24) r = cj - 24;
                        pb[np][i][0] = cj;
                        pb[np][i][1] = cy;
                        pb[np][i][2] = r > 24 ? r : 0;
                    }
                    np++;
                }
                y = b;
            }
        for (int y = 0; y < IC_H; y++) {
            int cloud = 0,
                cloud_n = 0,
                grass_sum = 0,
                grass_n = 0,
                grass_lum;
            for (int d = -4; d <= 4; d++)
                if (y + d >= 0 && y + d < IC_H) {
                    cloud += edge_cloud[y + d];
                    cloud_n++;
                }
            cloud /= cloud_n;
            (void)cloud;
            for (int j = 0; j < pad; j++) { /* sky and clouds */
                int sh, cd = ic_cumulus(side, j, y, &sh),
                    amount,
                    *p = canvas[(size_t)y * pad + j],
                    /* the picture's clouds are not flat white: bluish blotches a few texels wide and a grainy rim.
                     * Every cloud of the strips has them (the user, 2026-12-15: all the sky's clouds in one style) */
                    mot = clampi(250 + (noise(j + side * 97, y, 5, 4, 41) - 128) * 64 / 128 +
                                     (noise(j + side * 97, y, 2, 2, 43) - 128) * 20 / 128,
                                 204, 256);
                /* (opaque, a rim of 2-3 texels, the body a little bluer towards its foot) */
                amount = clampi(cd * 256 / 40 + 128, 0, 256) * (196 + sh * 60 / 256) / 256;
                if (amount > 20 && amount < 200) amount = clampi(amount + (int)(hash3(j + side * 97, y, 45) % 49) - 24, 0, 236);
                amount = amount * mot / 256;
                for (int q = 0; q < np && j < 80; q++) { /* the cloud the edge cuts: as defined as the picture's */
                    int dy = y * 16 + 8 - pf[q][0],
                        dj = j * 16 + 8,
                        e = isqrt_i((dj * 256 / pf[q][1]) * (dj * 256 / pf[q][1]) +
                                    (dy * 256 / pf[q][2]) * (dy * 256 / pf[q][2])),
                        d = (256 - e) * (pf[q][1] < pf[q][2] ? pf[q][1] : pf[q][2]) / 256, /* inside the rim, x 16 */
                        a;
                    if (abs(dy) > pf[q][2] + 40 * 16) continue;
                    for (int i = 0; i < 5; i++)
                        if (pb[q][i][2]) {
                            int bx = dj - pb[q][i][0],
                                by = y * 16 + 8 - pb[q][i][1],
                                bd = pb[q][i][2] - isqrt_i(bx * bx + by * by);
                            if (bd > d) d = bd;
                        }
                    a = clampi(d * 256 / 40 + 128, 0, 256); /* (opaque, a rim of 2-3 texels, as the picture's) */
                    /* (the picture's cloud is mottled and greyer than white where the edge cuts it: the puff takes
                     * the edge rows' own amount and its blotches, clearing to white over 28 columns) */
                    if (a > 20 && a < 200) a = clampi(a + (int)(hash3(j + side * 97, y, 45) % 49) - 24, 0, 256);
                    a = a * mot / 256;
                    if (j < 28 && a > 96) {
                        int y0 = y > 2 ? y - 2 : 0, y1 = y < IC_H - 3 ? y + 2 : IC_H - 1,
                            es = (edge0[y0] + edge0[y0 + 1] + 2 * edge0[y] + edge0[y1 - 1] + edge0[y1]) / 6,
                            m = es + (noise(j + side * 97, y, 5, 4, 41) - 128) * 56 / 128,
                            w = j < 3 ? 0 : (j - 3) * 256 / 25;
                        if (m > a) m = a;
                        if (m < 150) m = 150;
                        if (j < 3) m = (edge0[y] * (3 - j) + m * j) / 3; /* (row by row only on the join itself) */
                        m = m * 256 / 236 > 256 ? 256 : m * 256 / 236;  /* (edge amounts are of the cloud white) */
                        a = (m * (256 - w) + a * w) / 256;
                    } else if (j < 4)
                        a = (edge0[y] * (4 - j) + a * j) / 4;
                    a = a * 236 / 256;                           /* (the picture's cloud white) */
                    if (a > amount) amount = a;
                }
                for (int k = 0; k < 3; k++) p[k] = (esky[y][k] * (256 - amount) + WHITE[k] * amount) / 256;
            }
            if (y < grass_top - 2 || ic_g0 < 0) continue;
            {
                int yy = clampi(y, ic_g0 + 4, ic_g1); /* grass */
                grass_lum = (ic_grow[yy][0] * 3 + ic_grow[yy][1] * 6 + ic_grow[yy][2]) / 10;
                for (int x = 0; x < 3; x++) {
                    int px = side ? PW - 1 - x : x;
                    if (ic_k[y][px] == 1) {
                        grass_sum += ic_l[y][px];
                        grass_n++;
                    }
                }
                for (int j = 0; j < pad; j++) {
                    int *p = canvas[(size_t)y * pad + j],
                        grain = (noise(j + side * 900, y, 3, 2, 9) - 128) * 14 / 128,
                        gain = 256;
                    if (y < grass_top + (noise(j + side * 50, 0, 5, 1, 12) - 128) / 64) continue;
                    if (!side && y >= 352 && y < 364) { /* (there the edge is in the big chain's shadow: drawn below) */
                    } else if (grass_n && grass_lum > 0 && j < 30)
                        gain = 256 + (grass_sum / grass_n - grass_lum) * 256 / grass_lum * (30 - j) / 30;
                    for (int k = 0; k < 3; k++) p[k] = clampi((ic_grow[yy][k] + grain) * gain / 256, 0, 255);
                }
            }
        }
        /* the sky's first columns take what is left between the edge texel and the sky made there (a haze, a
         * cloud's own tone), fading out over 24 columns: no line at the join */
        for (int y = 0; y < grass_top - 3; y++) {
            int dl[3] = { 0, 0, 0 }, n = 0;
            for (int d = -2; d <= 2; d++) {
                int t = y + d;
                Rgb c;
                if (t < 0 || t >= grass_top - 3 || (ic_k[t][edge_x] != 4 && ic_k[t][edge_x] != 8)) continue;
                if (edge_cloud[t] > 40) continue;                /* (a cloud's rows: the puff) */
                c = rgb15(ic_p[t][edge_x]);
                if (c.b - c.r < 8) continue;                     /* (a chain's grey) */
                dl[0] += c.r - canvas[(size_t)t * pad][0];
                dl[1] += c.g - canvas[(size_t)t * pad][1];
                dl[2] += c.b - canvas[(size_t)t * pad][2];
                n++;
            }
            if (n < 3) continue;
            for (int j = 0; j < pad && j < 24; j++)
                for (int k = 0; k < 3; k++) {
                    int *p = canvas[(size_t)y * pad + j];
                    p[k] = clampi(p[k] + dl[k] / n * (24 - j) / 24, 0, 255);
                }
        }
        (void)profile;
        (void)skirt_rows;
        ic_ribs(canvas, pad, side);
        if (!side) /* the big chain's shadow on the grass.  The picture shows its start: a wedge from the lobe's foot
                    * that is rows 353-362 at the edge, both its sides coming down 0.65 rows a column outwards (measured
                    * on the ratio to the row's lit grass, columns 0-20).  It goes on along that line as the chain's own silhouette laid on the ground (the links and
                    * their holes, as the right chain's shadow in the picture has them): across the shadow = across the
                    * chain, 0.7 chain columns a column; 4 samples a texel; until the chain lies on it. */
            for (int j = 0; j < pad && j < 46; j++)
                for (int y = 346; y < IC_H; y++) {
                    int cov = 0, *p = canvas[(size_t)y * pad + j];
                    for (int sb = 0; sb < 4; sb++) {
                        int jj = j * 256 + 64 + 128 * (sb & 1),
                            yy = y * 256 + 64 + 128 * (sb >> 1),
                            c = 357 * 256 + 128 + jj * 166 / 256,
                            half = 5 * 256 + jj * 36 / 256,      /* (wider towards the viewer: the user's ask) */
                            t = (yy - c) * 256 / half,           /* -256..256 across the shadow */
                            u, v, k, xs, ys, in;
                        if (t < -256 || t > 256) continue;
                        u = (jj * 179 / 256 + 5 * 256) >> 8;     /* the chain's column out from the edge */
                        v = t * 23 / 256;                            /* (the links grow with it) */
                        k = (u + 17) / 17;
                        xs = -1 - u + 17 * k;
                        ys = 298 + 2 * u + 2 + v - 34 * k;
                        in = ic_chain(0, 1, xs, ys);
                        if (j < 3) in = 1;                           /* (solid at the edge, as the picture's) */
                        cov += in;
                    }
                    if (!cov) continue;
                    cov = cov >= 3 ? 256 : cov * 80;             /* (two tones and a hard rim, as the picture's) */
                    if (j > 36) cov = cov * (46 - j) / 10;
                    for (int k = 0; k < 3; k++) p[k] = p[k] * (256 - cov * 110 / 256) / 256;
                }
        for (int which = 0; which < (side ? 1 : 2); which++) { /* the chains: their own texels, link periods back */
            int dx = VEC[side][which][0],
                dy = VEC[side][which][1],
                ylim = IC_H;
            for (int j = 0; j < pad; j++) {
                int x = side ? PW + j : -1 - j;
                /* the chains hang (the user, 2026-12-15: "less taut, like the right one"): past the edge each
                 * column is lifted by a sag growing with the square of the way out, so a chain comes down
                 * steep at the edge and flatter towards the ground (the left big one 2 rows a column -> 1 at 60
                 * columns, the thin one 1 -> 0.45 at 150, and on at that) */
                int sag = side ? 0
                               : which ? (j <= 60 ? j * j / 120 : 30 + (j - 60))
                                       : (j <= 150 ? j * j * 3 / 1636 : 41 + (j - 150) * 11 / 20);
                for (int y = 0; y < ylim; y++)
                    for (int k = 1; k < 48; k++) {
                        int xs = side ? x - dx * k : x + dx * k,
                            ys = y + sag - dy * k;
                        if (xs < 0 || xs >= PW) continue;
                        {
                            int sx2 = xs, sy2 = ys,
                                ok = ic_chain_clean(side, which, xs, ys);
                            if (!ok && (side || which)) { /* a texel left out inside the steel (a tinted or bright one):
                                                           * its neighbour's, or the strip shows through as a dot */
                                static const int NB[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
                                int n = 0, first = -1;
                                for (int i = 0; i < 4; i++)
                                    if (ic_chain_clean(side, which, xs + NB[i][0], ys + NB[i][1])) {
                                        n++;
                                        if (first < 0) first = i;
                                    }
                                if (n >= 3) {
                                    sx2 = xs + NB[first][0];
                                    sy2 = ys + NB[first][1];
                                    ok = 1;
                                }
                            }
                            if (ok) {
                                Rgb c = rgb15(ic_p[sy2][sx2]);
                                int *p = canvas[(size_t)y * pad + j];
                                p[0] = c.r;
                                p[1] = c.g;
                                p[2] = c.b;
                            }
                        }
                        break;
                    }
            }
        }
        for (int y = 0; y < IC_H; y++)
            for (int j = 0; j < pad; j++) {
                const int *p = canvas[(size_t)y * pad + j];
                ext[(size_t)y * 2 * pad + (side ? pad + j : pad - 1 - j)] =
                    (u16)(clampi(p[0], 0, 248) >> 3 | (clampi(p[1], 0, 248) >> 3) << 5 |
                          (clampi(p[2], 0, 248) >> 3) << 10);
            }
    }
    free(canvas);
}

#ifndef WS_BACKDROP_MAIN
static u16 *ic_ext;
static int ic_pad = -1;
static u32 ic_sum;
static u16 ic_tex(const u16 *vram, int x, int y)
{
    if (y < 256) return x < 256 ? tex8(vram, 128, x, y, 128, 511) : tex8(vram, 256, x - 256, y, 128, 511);
    return x < 192 ? tex8(vram, 256, 64 + x, y - 256, 128, 511)
                   : tex8(vram, 256, 64 + x - 192, 128 + y - 256, 128, 511);
}
static u32 ic_check(const u16 *vram) /* the pages and the CLUT, sampled */
{
    u32 fnv = 2166136261u;
    for (int i = 0; i < 256; i++) fnv = (fnv ^ vram[(size_t)511 * 1024 + 128 + i]) * 16777619u;
    for (int y = 3; y < 256; y += 8)
        for (int x = 128; x < 384; x++) fnv = (fnv ^ vram[(size_t)y * 1024 + x]) * 16777619u;
    return fnv;
}
/* the picture's first sprite at frame row y: both strips for the frame's rows 16..239 */
static const u16 *ic_take(const u16 *vram, int pad, int y, int *rows)
{
    if (!ws_need_ic_take()) return 0;
    u32 check = ic_check(vram);
    int first_row = 16 - y;
    if (!ic_ext || ic_pad != pad || check != ic_sum) {
        ic_pad = pad;
        ic_sum = check;
        free(ic_ext);
        ic_ext = calloc((size_t)IC_H * 2 * pad, 2);
        if (!ic_ext) return 0;
        for (int yy = 0; yy < IC_H; yy++)
            for (int x = 0; x < PW; x++) ic_p[yy][x] = ic_tex(vram, x, yy);
        {
            WsCPart entry = { ic_ext, (size_t)IC_H * 2 * pad * 2 }; /* (made once: ws_cache) */
            u32 key = wsc_hash(check, ic_p, sizeof *ic_p * IC_H);
            if (!wsc_get("ic", 17, 1, pad, key, 0, &entry, 1)) {
                ic_measure();
                ic_gen(ic_ext, pad);
                wsc_put("ic", 17, 1, pad, key, 0, &entry, 1);
            }
        }
    }
    if (!ic_ext || first_row < 0 || first_row + PH > IC_H) return 0;
    port_ws_backdrop_dy = first_row;
    port_ws_backdrop_side = 3;
    *rows = PH;
    return ic_ext + (size_t)first_row * 2 * pad;
}
#endif
