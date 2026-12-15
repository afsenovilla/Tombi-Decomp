/* runtime/ws_backdrop.c: AREA16 s5, the bell tower (gen_bt; included there; docs/PORT.md "More rooms with picture
 * strips").  The same rules as the other rooms: integers only, position hashes, every colour one of the picture's own
 * (read at run time), nothing mirrored, a strip column does not depend on the strip's width.
 *
 * The picture (320 x 224 of a 256-row sprite pair at frame (0, 16) / (256, 16); it does not move with the camera): a
 * round tower seen from inside, looking up a little.  Both edges cut a square pillar that stands square to the view:
 * its shaded inner face (24 columns, foreshortened) and, at the edge, the sunlit face that looks at the camera (cream
 * at the left, burnt out to white at the right), 12 columns of it at the top, 5 at row 110, none from row 186.  The
 * strips go on with that face.  Measured on the picture (m = columns outwards from the edge texel):
 *   - the verticals meet at (160, -2200): the edge between the two faces is m = -12.0 + 0.067 y on both sides
 *     (rows 0-113), the inner face's far edge 24.4 columns further in (x 0.833 of the distance to column 159.4), so
 *     the pillar is 0.20 of its distance deep;
 *   - the horizon is row 147 (the capital's lines stand at rows 115.5 / 128 / 132 on the side pillars and at 128 /
 *     135.5 / 138 on the back ones, 1.67 times further away), which with the verticals gives a focal length of
 *     250-300 columns: the lit face, as wide as the pillar is deep, is 56 +- 6 columns.  Its far edge is
 *     m = 44.0 + 0.0924 y: inside a 16:9 strip down to row 97, and the sky stands beyond it;
 *   - the capital's lines are level on the lit face (the same rows on both sides): each row goes on with its own tone;
 *   - under row 136 the edge of the lit face bends outwards (the foot's curved corner): 0.10 columns a row at row
 *     160, 0.28 at row 184, where it leaves the picture; it goes on with that bend (bt_low256), the shaded face below
 *     it;
 *   - the floor is a disc: its far rim is the ellipse centre (159, 216.1), half axes 168 x 32.4 (fitted on the rim at
 *     columns 0-319, within half a row): it ends 9 columns into the left strip and 8 into the right one, round. */
#define BT_A10 1680 /* the floor's ellipse (x 10) */
#define BT_B10 324
#define BT_YC10 2161

static int bt_lum(u16 c) { return lum(rgb15(c)); }
static u16 bt_e(int side, int i, int y) { return pic[y][side ? PW - 1 - i : i]; } /* i columns in from the edge */
static int bt_ell(int dx, int y) /* inside the floor's disc, dx columns from column 159 */
{
    long long x = dx * 10,
              d = y * 10 - BT_YC10;
    return x * x * BT_B10 * BT_B10 + d * d * BT_A10 * BT_A10 < (long long)BT_A10 * BT_A10 * BT_B10 * BT_B10;
}
static int bt_dx(int side, int X) { return (side ? 160 : 159) + X; }
/* the lit face's far edge (m x 256): the shaft, the capital's shelf (rows 114-134) and the foot, which widen as the
   inner face's outline does (4 / 6.5 / 15 columns at rows 122 / 136 / 178, x 1.25 for the nearer face) */
static int bt_far256(int y)
{
    int f = 11264 + 2366 * y / 100;
    if (y >= 179) return f + 19 * 256 + (y - 178) * 230;
    if (y >= 159) return f + 8 * 256 + (y - 158) * (y - 158) * 704 / 100;
    return f + (y >= 135 ? 8 * 256 : y >= 128 ? 6 * 256 : y >= 114 ? 5 * 256 : 0);
}
/* the lower edge of the lit face from row 184 on (m x 256): where it left the picture, its slope and its bend */
static int bt_low256(int side, int y)
{
    int d = y - 184;
    return (side ? -238 : -46) + 70 * d + d * d * 41 / 40;
}

/* --- the lit face.  Its light: per row the clean texels next to the edge (the run brighter than the mean of the
   edge texel and the darkest of 14 columns, less the two next to the boundary), their mean (bt_mu, luminance x 16)
   and spread (bt_rd); a strip row's light (bt_tone) is the mean of the rows around it (+-2) that are the same tone
   within the row's own spread, so that a row's noise does not become a stripe and the mouldings' lines, level on
   this face, stay lines.  Away from the edge (8 columns) the foot's light band is held to BT_CAP, and under it
   (from row 173 at the left, where the edge columns show darker texels) the light is the shaft's (bt_shaft): those
   texels fade out as a shade in the corner.
   The right face is burnt out at the edge (plain white, 7 columns of it): there the light is a hot spot over the
   clip at the edge that falls, within BT_HOT columns, to the light the same face has on the left pillar (never
   over the right edge's own row tone, so the mouldings' lines keep theirs).
   Its stone: the marble of the picture's other stone faces (bt_stone: the side pillars' shaded inner faces, the
   mouldings' rows left out; laid twice as wide, as those faces are foreshortened), as texture over its own light
   (the texel's luminance over the mean of the 9 x 9 stone texels round it, x 256), quilted over the face
   (bt_tex_block) and lit again with the face's light.  At the join the texture has the contrast the picture's lit
   columns have (overexposed: a quarter of the shaded faces'), rising to BT_GAIN over 12 columns.  A texel's colour:
   that luminance on the face's own colours (bt_rc: per luminance step the face's most frequent colour, the picture's
   stone colours where it has none). */
#define BT_HOT 18
#define BT_GAIN 115
#define BT_CAP (236 * 16)
#define BT_TW 10 /* the stone's quilting block, its step */
#define BT_TS 7
static u16 (*bt_fc)[PH][14];
static u8 bt_fn[2][PH];
static int bt_last[2], bt_shaft[2], bt_g0, (*bt_mu)[PH], (*bt_rd)[PH], (*bt_tone)[PH];
static u16 (*bt_gp)[256];
static int bt_ngp[2], (*bt_gn)[256];
static u16 bt_rc[2][64], bt_rs[64]; /* colours by luminance / 4: the lit faces', the stone's */
static u16 (*bt_sr)[PW];            /* the stone's texture (x 256), 0 = not stone */
/* the same, twice as wide (the inner faces seen from the front) */
static u16 (*bt_sa)[2 * PW];
/* the windows a block may come from */
static short (*bt_cand)[2];
static int bt_ncand;
static long long *bt_cc;
static u8 *bt_use;
static int bt_ow;
static u16 *bt_t;                  /* the quilted texture: columns X 0..bt_ow-1, 0 = not set */
static int bt_row(int side, int y) /* the row whose texels stand for row y */
{
    int yr = y > bt_last[side] ? bt_last[side] : y;
    while (yr > 0 && bt_mu[side][yr] < 0) yr--;
    if (bt_mu[side][yr] < 0) {
        yr = y;
        while (yr < bt_last[side] && bt_mu[side][yr] < 0) yr++;
    }
    return yr;
}
static int bt_same(int side, int yr, int yy)
{
    if (yy < 0 || yy > bt_last[side] || bt_mu[side][yy] < 0) return 0;
    return abs(bt_mu[side][yy] - bt_mu[side][yr]) <= clampi(2 * bt_rd[side][yr], 3 * 16, 14 * 16);
}
/* one lit face measured per row: its clean texels next to the edge (bt_fc, bt_fn), their mean and spread (bt_mu,
   bt_rd), its colours (bt_gp, bt_gn) and the light a strip row takes (bt_tone; bt_shaft: the shaft's) */
static void bt_face(int side)
{
    int *mu = bt_mu[side],
        last = -1;
    bt_ngp[side] = 0;
    for (int y = 0; y < PH; y++) {
        int edge_l = bt_lum(bt_e(side, 0, y)),
            min_l = edge_l,
            n = 0,
            sum = 0,
            spread = 0;
        Rgb texel = rgb15(bt_e(side, 0, y));
        bt_fn[side][y] = 0;
        mu[y] = -1;
        bt_rd[side][y] = 0;
        for (int i = 1; i < 14; i++) {
            int l = bt_lum(bt_e(side, i, y));
            if (l < min_l) min_l = l;
        }
        /* (not this face: the shaded one, the sky) */
        if (edge_l < 130 || edge_l - min_l < 40 || texel.b > texel.r + 24) continue;
        while (n < 14 && bt_lum(bt_e(side, n, y)) >= (edge_l + min_l) / 2) n++;
        n -= 2; /* (the last ones are mixed with the edge) */
        if (n < 1) continue;
        for (int i = 0; i < n; i++) {
            u16 c = bt_e(side, i, y);
            int j = 0;
            bt_fc[side][y][i] = c;
            sum += bt_lum(c);
            while (j < bt_ngp[side] && bt_gp[side][j] != c) j++;
            if (j == bt_ngp[side] && j < 256) {
                bt_gp[side][j] = c;
                bt_gn[side][j] = 0;
                bt_ngp[side]++;
            }
            if (j < 256) bt_gn[side][j]++;
        }
        bt_fn[side][y] = (u8)n;
        mu[y] = sum * 16 / n;
        last = y;
        for (int i = 0; i < n; i++) spread += abs(bt_lum(bt_fc[side][y][i]) * 16 - mu[y]);
        bt_rd[side][y] = spread / n;
    }
    bt_last[side] = last;
    if (last < 0) return;
    for (int y = 0; y < PH; y++) {
        int yr = bt_row(side, y),
            tone_sum = 0,
            tone_n = 0;
        for (int yy = yr - 2; yy <= yr + 2; yy++)
            if (bt_same(side, yr, yy)) {
                tone_sum += mu[yy];
                tone_n++;
            }
        bt_tone[side][y] = tone_n ? tone_sum / tone_n : mu[yr];
    }
    {
        int tone_sum = 0,
            n = 0;
        for (int y = 96; y <= 110; y++)
            if (mu[y] >= 0) {
                tone_sum += bt_tone[side][y];
                n++;
            }
        bt_shaft[side] = n ? tone_sum / n : mu[last];
    }
}
/* under the foot's light band */
static int bt_under(int side, int y) { return bt_last[side] >= 6 && y >= bt_last[side] - 5; }
static int bt_light(int side, int X, int y) /* the face's light at strip column X (luminance x 16) */
{
    int tone = bt_under(side, y) ? bt_mu[side][bt_row(side, y)] : bt_tone[side][y],
        base, fade;
    if (!side) {
        /* away from the edge: the shaft's light under the band (the edge columns' darker texels there fade out), the
           band itself not burnt out */
        base = bt_under(0, y) ? bt_shaft[0] : tone > BT_CAP ? BT_CAP : tone;
        return X < 8 ? base + (tone - base) * (8 - X) / 8 : base;
    }
    /* (the user's call: the face's burnt-out white, as the picture shows it at the edge, carries on across the
       strip) */
    if (bt_last[0] < 0 || tone >= 240 * 16) return tone >= 240 * 16 ? tone + 14 * 16 : tone;
    /* the light the same face has at the left */
    base = bt_under(0, y) ? bt_shaft[0] : bt_tone[0][y] > BT_CAP ? BT_CAP : bt_tone[0][y];
    if (base > tone) base = tone;
    if (X >= BT_HOT) return base;
    if (tone >= 240 * 16) tone += 14 * 16; /* (clipped in the picture: brighter than white) */
    fade = (X - 1) * 256 / (BT_HOT - 1);
    fade = fade * fade * (768 - 2 * fade) / 65536;
    return tone + (base - tone) * fade / 256;
}
/* the stone texels of the picture and their texture */
static int bt_is_stone(int x, int y)
{
    u16 c = pic[y][x];
    int r = r5(c),
        g = g5(c),
        b = b5(c),
        luma = bt_lum(c);
    /* the side pillars' inner faces, less the mouldings */
    if ((x >= 36 && x < 285) || (y >= 111 && y < 142)) return 0;
    /* (not the dark groove along the left pillar's corner) */
    return r >= b && r - b <= 9 && abs(r - g) <= 3 && luma >= (x < 36 ? 105 : 55) && luma <= 236 &&
           !bt_ell(abs(x - 159), y);
}
static u8 (*bt_stone__st)[PW];
static int (*bt_stone__si)[PW + 1];
static int (*bt_stone__sl)[PW + 1];
static int (*bt_stone__sa)[2 * PW + 1];
static void bt_stone(void)
{
    u8 (*const stone)[PW] = bt_stone__st;
    int (*const stone_n)[PW + 1] = bt_stone__si,
        (*const stone_l)[PW + 1] = bt_stone__sl;
    long long dev = 0;
    int ndev = 0;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) stone[y][x] = (u8)bt_is_stone(x, y);
    for (int x = 0; x <= PW; x++) stone_n[0][x] = stone_l[0][x] = 0;
    for (int y = 0; y < PH; y++) {
        stone_n[y + 1][0] = stone_l[y + 1][0] = 0;
        for (int x = 0; x < PW; x++) {
            stone_n[y + 1][x + 1] = stone_n[y][x + 1] + stone_n[y + 1][x] - stone_n[y][x] + stone[y][x];
            stone_l[y + 1][x + 1] =
                stone_l[y][x + 1] + stone_l[y + 1][x] - stone_l[y][x] + (stone[y][x] ? bt_lum(pic[y][x]) : 0);
        }
    }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            int x0 = x - 4,
                x1 = x + 5,
                y0 = y - 4,
                y1 = y + 5,
                n, l;
            bt_sr[y][x] = 0;
            if (!stone[y][x] || x0 < 0 || y0 < 0 || x1 > PW || y1 > PH) continue;
            n = stone_n[y1][x1] - stone_n[y0][x1] - stone_n[y1][x0] + stone_n[y0][x0];
            l = stone_l[y1][x1] - stone_l[y0][x1] - stone_l[y1][x0] + stone_l[y0][x0];
            if (n < 81 || l <= 0) continue; /* (stone all round: no outline's shade in the mean) */
            bt_sr[y][x] = (u16)clampi(bt_lum(pic[y][x]) * 256 * n / l, 150, 370);
            dev += abs(bt_sr[y][x] - 256);
            ndev++;
        }
    {
        int (*const sa)[2 * PW + 1] = bt_stone__sa;
        for (int y = 0; y < PH; y++)
            for (int x = 0; x < 2 * PW; x++) {
                int a = bt_sr[y][x / 2],
                    c = x / 2 + 1 < PW ? bt_sr[y][x / 2 + 1] : 0;
                bt_sa[y][x] = (u16)(x & 1 ? (a && c ? (a + c) / 2 : 0) : a);
            }
        for (int x = 0; x <= 2 * PW; x++) sa[0][x] = 0;
        for (int y = 0; y < PH; y++) {
            sa[y + 1][0] = 0;
            for (int x = 0; x < 2 * PW; x++)
                sa[y + 1][x + 1] = sa[y][x + 1] + sa[y + 1][x] - sa[y][x] + (bt_sa[y][x] != 0);
        }
        for (int pass = 0; pass < 2; pass++) {
            int n = 0;
            for (int y = 0; y + BT_TW <= PH; y += 2)
                for (int x = 0; x + BT_TW <= 2 * PW; x++)
                    if (sa[y + BT_TW][x + BT_TW] - sa[y][x + BT_TW] - sa[y + BT_TW][x] + sa[y][x] == BT_TW * BT_TW) {
                        if (pass && bt_cand) {
                            bt_cand[n][0] = (short)x;
                            bt_cand[n][1] = (short)y;
                        }
                        n++;
                    }
            if (!pass) {
                free(bt_cand);
                free(bt_cc);
                free(bt_use);
                bt_cand = malloc((size_t)(n + 1) * sizeof *bt_cand);
                bt_cc = malloc((size_t)(n + 1) * sizeof *bt_cc);
                bt_use = malloc((size_t)n + 1);
            }
            bt_ncand = bt_cand && bt_cc && bt_use ? n : 0;
        }
    }
    /* the texture's gain at the join: the lit face's own spread over its light against the stone's (x 256) */
    {
        long long a = 0,
                  b = 0;
        for (int y = 0; y < 111; y++)
            if (bt_mu[0][y] > 0 && bt_fn[0][y] >= 3) {
                a += bt_rd[0][y];
                b += bt_mu[0][y];
            }
        bt_g0 = ndev && dev && b ? clampi((int)(a * 256 * 256 / b * ndev / dev), 32, BT_GAIN) : BT_GAIN / 2;
    }
}
static int bt_face_need(int X, int y) { return X >= 1 && y >= 0 && y < PH && X * 256 - 128 < bt_far256(y) + 256; }
static void bt_tex_block(int side, int Xa, int ya)
{
    int need = 0,
        nnear = 0,
        pick,
        chosen = -1,
        bx0, by0;
    long long best = -1;
    for (int by = 0; by < BT_TW; by++)
        for (int bx = 0; bx < BT_TW; bx++) need += bt_face_need(Xa + bx, ya + by);
    if (!need || !bt_ncand) return;
    for (int i = 0; i < bt_ncand; i++) {
        int sx = bt_cand[i][0],
            sy = bt_cand[i][1],
            n = 0;
        long long cand_cost = 0;
        for (int by = 0; by < BT_TW; by++) {
            int y = ya + by;
            if (y < 0 || y >= PH) continue;
            for (int bx = 0; bx < BT_TW; bx++) {
                int X = Xa + bx,
                    o, d;
                if (bx >= BT_TW - BT_TS && by >= BT_TW - BT_TS) break; /* (only the overlaps) */
                if (X < 1 || X >= bt_ow || !(o = bt_t[(size_t)y * bt_ow + X])) continue;
                d = o - bt_sa[sy + by][sx + (side ? bx : BT_TW - 1 - bx)];
                cand_cost += d * d;
                n++;
            }
        }
        /* (not the same window again and again; a first block: any) */
        cand_cost =
            (n ? cand_cost * 16 / n : 0) + (long long)bt_use[i] * 6000 + (long long)(hash3(i, Xa, ya + side) & 255);
        bt_cc[i] = cand_cost;
        if (best < 0 || cand_cost < best) best = cand_cost;
    }
    for (int i = 0; i < bt_ncand; i++) nnear += bt_cc[i] <= best + best / 6 + 64;
    pick = (int)(hash3(Xa, ya, 0x77 + side) % (u32)nnear);
    for (int i = 0, k = 0; i < bt_ncand; i++)
        if (bt_cc[i] <= best + best / 6 + 64 && k++ == pick) {
            chosen = i;
            break;
        }
    if (chosen < 0) return;
    bx0 = bt_cand[chosen][0];
    by0 = bt_cand[chosen][1];
    for (int i = 0; i < bt_ncand; i++) /* (it and the windows that share most of it) */
        if (abs(bt_cand[i][0] - bx0) < BT_TW / 2 && abs(bt_cand[i][1] - by0) < BT_TW / 2 && bt_use[i] < 40) bt_use[i]++;
    for (int by = 0; by < BT_TW; by++) {
        int y = ya + by;
        if (y < 0 || y >= PH) continue;
        for (int bx = 0; bx < BT_TW; bx++) {
            int X = Xa + bx,
                v = bt_sa[by0 + by][bx0 + (side ? bx : BT_TW - 1 - bx)],
                wt = 256;
            u16 *o;
            if (X < 1 || X >= bt_ow) continue;
            o = &bt_t[(size_t)y * bt_ow + X];
            if (*o) { /* the overlap: a cross-fade to the new block */
                int ov = BT_TW - BT_TS,
                    wx = bx < ov ? (bx + 1) * 256 / (ov + 1) : 256,
                    wy = by < ov ? (by + 1) * 256 / (ov + 1) : 256;
                wt = wx < wy ? wx : wy;
            }
            *o = (u16)((*o * (256 - wt) + v * wt) / 256);
        }
    }
}
/* the colours by luminance (steps of 4): the stone's (the mean colour of the picture's stone texels of that
   luminance, as the nearest of the picture's colours), the cream face's (its own most frequent colour per step,
   the stone's where it has none), the white face's (the cream one's, its own from luminance 240) */
static void bt_ramp(void)
{
    static int n[64], sr[64], sg[64], sb[64];
    int have[64];
    for (int i = 0; i < 64; i++) {
        n[i] = sr[i] = sg[i] = sb[i] = 0;
        have[i] = 0;
    }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++)
            if (bt_sr[y][x]) {
                Rgb k = rgb15(pic[y][x]);
                int b = lum(k) / 4;
                n[b]++;
                sr[b] += k.r;
                sg[b] += k.g;
                sb[b] += k.b;
            }
    for (int i = 0; i < 64; i++)
        if (n[i] >= 8) {
            Rgb k = { sr[i] / n[i], sg[i] / n[i], sb[i] / n[i] };
            bt_rs[i] = quant(k);
            have[i] = 1;
        }
    for (int side = 0; side < 2; side++) {
        int has[64], best_n[64];
        for (int i = 0; i < 64; i++) {
            has[i] = side ? 1 : have[i];
            best_n[i] = 0;
            bt_rc[side][i] = side ? bt_rc[0][i] : bt_rs[i];
        }
        for (int i = 0; i < bt_ngp[side]; i++) {
            int b = bt_lum(bt_gp[side][i]) / 4;
            if ((!side || b >= 60) && bt_gn[side][i] > best_n[b]) {
                best_n[b] = bt_gn[side][i];
                bt_rc[side][b] = bt_gp[side][i];
                has[b] = 1;
            }
        }
        for (int i = 0; i < 64 && !side; i++)
            if (!has[i]) {
                int d = 1;
                while (d < 64 && !((i - d >= 0 && has[i - d]) || (i + d < 64 && has[i + d]))) d++;
                bt_rc[0][i] = d < 64 ? bt_rc[0][i + d < 64 && has[i + d] ? i + d : i - d] : bt_e(0, 0, 0);
            }
    }
    for (int i = 0; i < 64; i++)
        if (!have[i]) {
            int d = 1;
            while (d < 64 && !((i - d >= 0 && have[i - d]) || (i + d < 64 && have[i + d]))) d++;
            bt_rs[i] = d < 64 ? bt_rs[i + d < 64 && have[i + d] ? i + d : i - d] : bt_e(0, 0, 0);
        }
}
static u16 bt_face_col(int side, int X, int y)
{
    int luma, tex, gain, light;
    if (bt_last[side] < 0) return bt_e(side, 0, y); /* (no lit face in this picture: the edge texel) */
    tex = bt_t[(size_t)y * bt_ow + X];
    if (!tex) tex = 256;
    /* (the white face keeps the contrast its edge columns have) */
    gain = side && bt_tone[1][y] >= 240 * 16 ? bt_g0 : X >= 13 ? BT_GAIN : bt_g0 + (BT_GAIN - bt_g0) * (X - 1) / 12;
    light = bt_light(side, X, y) / 16;
    luma = light * (65536 + (tex - 256) * gain) / 65536;
    if (luma > 243 && light < 240) luma = 243; /* (no burnt-out specks where the face is not) */
    /* at the join, and the white face's lines: the row's own texels */
    if (X <= 2 || (side && y <= bt_last[1] && bt_tone[1][y] < 240 * 16)) {
        int yr = bt_row(side, y),
            best_d = 5;
        u16 best = 0;
        for (int i = 0; i < bt_fn[side][yr]; i++) {
            int d = abs(bt_lum(bt_fc[side][yr][i]) - luma);
            if (d < best_d) {
                best_d = d;
                best = bt_fc[side][yr][i];
            }
        }
        if (best_d < 5) return best;
    }
    luma += (int)(hash3(pcol(side, X), y, 0xB9) & 3) - 1; /* (between two colours of the ramp) */
    return bt_rc[side][clampi(luma, 0, 252) / 4];
}

/* --- the shaded face under the lit one's lower edge: the stone's texture in the light the three edge columns have on
   that face per row (the rows where they are that face: bt_d0..bt_d1; below them the last rows' light) */
static int bt_d0[2], bt_d1[2];
static int bt_is_dark(int side, int i, int y)
{
    u16 c = bt_e(side, i, y);
    return bt_lum(c) < 130 && r5(c) >= b5(c) && !bt_ell((side ? 160 : 159) - i, y);
}
static void bt_dark_rows(int side)
{
    bt_d0[side] = bt_d1[side] = -1;
    for (int y = 150; y < PH; y++)
        if (bt_is_dark(side, 0, y) && bt_is_dark(side, 1, y) && bt_is_dark(side, 2, y)) {
            if (bt_d0[side] < 0) bt_d0[side] = y;
            bt_d1[side] = y;
        } else if (bt_d0[side] >= 0)
            break;
}
static int (*bt_dl)[PH]; /* that face's light per row (luminance x 16) */
static void bt_dark_light(int side)
{
    for (int y = 0; y < PH; y++) {
        int a = 0,
            n = 0,
            yc = clampi(y, bt_d0[side], bt_d1[side] - 2);
        for (int yy = yc - 2; yy <= yc + 2; yy++)
            if (yy >= bt_d0[side] && yy <= bt_d1[side])
                for (int i = 0; i < 3; i++) {
                    a += bt_lum(bt_e(side, i, yy));
                    n++;
                }
        bt_dl[side][y] = n ? a * 16 / n : 0;
    }
}
static u16 bt_dark_col(int side, int X, int y) /* the stone in that light */
{
    int tex = bt_t[(size_t)y * bt_ow + X],
        luma;
    if (bt_d0[side] < 0) return bt_e(side, 0, y);
    if (!tex) tex = 256;
    luma = bt_dl[side][y] * tex / 4096 + (int)(hash3(pcol(side, X), y, 0xD4) & 3) - 1;
    return bt_rs[clampi(luma, 0, 252) / 4];
}

/* --- the floor: the texel of the edge columns that lies as far inside the disc (the same ellipse through it, on the
   far rim's side), so the rim's rings go round the disc's end */
static u16 bt_floor_col(int side, int X, int y)
{
    int i = (int)(hash3(pcol(side, X), y, 0xF1) % 3),
        edge_dx = (side ? 160 : 159) - i,
        src_y;
    long long dx = bt_dx(side, X) * 10,
              dy = y * 10 - BT_YC10,
              one = 1 << 20;
    long long ring = dx * dx * one / ((long long)BT_A10 * BT_A10) + dy * dy * one / ((long long)BT_B10 * BT_B10) -
                     (long long)edge_dx * edge_dx * 100 * one / ((long long)BT_A10 * BT_A10);
    src_y = (BT_YC10 - BT_B10 * isqrt_i((int)(ring < 0 ? 0 : ring)) / 1024 + 5) / 10;
    src_y = clampi(src_y, 0, PH - 1);
    while (src_y < PH - 1 && !bt_ell(edge_dx, src_y)) src_y++; /* (a row of the floor) */
    return bt_e(side, i, src_y);
}

/* --- what stands beyond the pillar: the view the picture shows between its pillars (sky, a bank of cumulus on the
   horizon, far hills, a line of trees, the meadow with its bushes), drawn again rather than copied: the picture shows
   only three narrow pieces of it (60, 40 and 35 columns between pillars and chains), and a wide strip quilted from
   them repeats them.  Every colour is a texel of those views (bt_m: blue, green or the clouds' white, outside the
   floor, not next to anything else), by class (bt_class) and, inside a class, by luminance (bt_pick: the class's
   texels sorted, so a shade 0..255 is a percentile of the picture's own colours).  The shapes are position noise:
     - the sky: a texel of the same row of the picture's sky;
     - the clouds: a top line (rows 100-127, as the three views' tops) broken up by a density noise, solid below it
       down to the hills; lit from above (the density's vertical slope) with level streaks of shade, as the views';
     - the hills: a crest of rows 135-147 (146 in the middle view, 140 in the right one), ending on row 151-153;
     - the line of trees under them, 2 to 16 rows deep, darker downwards;
     - the meadow: the horizon is row 147 (see above), so a texel z rows under it lies on the ground at
       (A, B) = ((column - 160) / z, 1 / z); its shade is noise over (A, B): level streaks far away, wide patches
       near, as the ground would show them.  The bushes stand on that ground too, one to a cell of it at most
       (bt_bushes), so they are small and many far away and few and large near, drawn far to near. */
enum { BT_CLOUD, BT_HILL, BT_TREE, BT_GRASS, BT_NCL };
#define BT_HZ 147 /* the horizon's row */
static u8 (*bt_m)[PW];
static u32 *bt_cl[BT_NCL]; /* the classes' texels: luminance << 16 | colour, sorted */
static int bt_cn[BT_NCL];
static u16 *bt_sky; /* the sky's texels row by row */
static int bt_sky0[PH + 1];
static u16 *bt_o; /* the canvas: columns X 0..bt_ow-1 */
static int bt_need(int X, int y) { return X >= 1 && y >= 0 && y < PH && X * 256 + 384 > bt_far256(y); }
static u8 (*bt_mask__o)[PW];
static void bt_mask(void)
{
    u8 (*const o)[PW] = bt_mask__o;
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            u16 c = pic[y][x];
            int r = r5(c),
                g = g5(c),
                b = b5(c);
            o[y][x] = x >= 20 && x < 300 && !bt_ell(abs(x - 159), y) &&
                      (b > r || (g > r && g > b) || (r == g && g == b && r >= 27));
        }
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++)
            bt_m[y][x] = o[y][x] && (y == 0 || o[y - 1][x]) && (y == PH - 1 || o[y + 1][x]) && x > 0 && o[y][x - 1] &&
                         x < PW - 1 && o[y][x + 1];
}
/* a view texel's class (-2: the sky, -1: none) */
static int bt_class(u16 c, int y)
{
    int r = r5(c),
        g = g5(c),
        b = b5(c),
        l = bt_lum(c);
    if (y >= 134 && y < 154 && g > r && abs(g - b) <= 4 && r <= 18 && l >= 80 && l <= 170) return BT_HILL;
    if (b >= g && b >= r) {
        if (b - r >= 9) return y < BT_HZ ? -2 : -1;
        return r >= 20 && (b - r >= 4 || r >= 26) && y < BT_HZ ? BT_CLOUD : -1;
    }
    if (g <= r || y < 134) return -1;
    if (g - b <= 4) return -1;
    return l < 128 ? BT_TREE : BT_GRASS;
}
static u16 bt_skym[PH]; /* the sky's colour per row: the row's most frequent sky texel */
static void bt_sky_rows(void)
{
    u16 last = 0;
    for (int y = 0; y < PH; y++) {
        int best = 0;
        for (int i = bt_sky0[y]; i < bt_sky0[y + 1]; i++) {
            int n = 0;
            for (int j = bt_sky0[y]; j < bt_sky0[y + 1]; j++) n += bt_sky[j] == bt_sky[i];
            if (n > best) {
                best = n;
                last = bt_sky[i];
            }
        }
        bt_skym[y] = last;
    }
    for (int y = PH - 2; y >= 0; y--)
        if (!bt_skym[y]) bt_skym[y] = bt_skym[y + 1];
}
static void bt_lists(void)
{
    int ns = 0;
    for (int k = 0; k < BT_NCL; k++) bt_cn[k] = 0;
    for (int y = 0; y < PH; y++) {
        bt_sky0[y] = ns;
        for (int x = 0; x < PW; x++) {
            u16 c = pic[y][x] & 0x7FFF;
            int k;
            if (!bt_m[y][x]) continue;
            k = bt_class(c, y);
            if (k == -2)
                bt_sky[ns++] = c;
            else if (k >= 0)
                bt_cl[k][bt_cn[k]++] = (u32)bt_lum(c) << 16 | c;
        }
    }
    bt_sky0[PH] = ns;
    bt_sky_rows();
    for (int k = 0; k < BT_NCL; k++) qsort(bt_cl[k], (size_t)bt_cn[k], sizeof **bt_cl, samp_cmp);
#ifdef WS_BACKDROP_MAIN
    if (getenv("WSB_INFO"))
        for (int k = 0; k < BT_NCL; k++) {
            fprintf(stderr, "class %d: %d texels:", k, bt_cn[k]);
            for (int i = 0; i <= 16; i++) {
                u16 c = (u16)bt_cl[k][(size_t)i * (bt_cn[k] - 1) / 16];
                fprintf(stderr, " %d,%d,%d", r5(c), g5(c), b5(c));
            }
            fprintf(stderr, "\n");
        }
#endif
}
/* the class's colour of shade t (0 dark .. 255 light), dithered over its neighbours by the hash */
static u16 bt_pick(int k, int t, u32 h, int spread)
{
    int n = bt_cn[k],
        j = n / spread + 1,
        i;
    if (!n) return bt_e(0, 0, 0);
    i = clampi(t, 0, 255) * (n - 1) / 255 + (int)(h % (u32)(2 * j + 1)) - j;
    return (u16)bt_cl[k][clampi(i, 0, n - 1)];
}
static u16 bt_sky_col(int u, int y)
{
    int j = (int)(hash3(u, y, 0x5C) & 3);
    return bt_skym[clampi(y + (j == 0 ? -1 : j == 3 ? 1 : 0), 0, PH - 1)];
}
static int bt_fbm(int x, int y, int sx, int sy, int seed)
{
    return (noise(x, y, sx, sy, seed) * 8 + noise(x, y, sx / 2, sy / 2, seed + 1) * 4 +
            noise(x, y, sx / 4, sy / 4, seed + 2) * 2 + noise(x, y, sx / 8 + 1, sy / 8 + 1, seed + 3)) / 15;
}
static int bt_crest(int u) { return BT_HZ - noise(u, 0, 96, 1, 0xA1) * 10 / 255 - noise(u, 0, 27, 1, 0xA2) * 3 / 255; }
static int bt_ground(int u) { return 151 + noise(u, 0, 15, 1, 0xA3) * 2 / 255; }
/* the clouds: two rows of puffs (round, 7 to 19 columns in radius, one to a cell of BT_PC columns) riding on a slow
   line, the nearer row lower and in front, and the bank solid under the nearer row's line.  A puff is white on top
   and falls to the clouds' lilac shade towards its lower half, where the next puff's white top stands before it. */
#define BT_PC 13
/* how far inside the clouds (x 16; 28: wholly) and, there, the shade */
static int bt_cov(int u, int y, int *shade_o)
{
    int best = -100000,
        shade = 0,
        base = 137 - noise(u, 0, 80, 1, 0xD6) * 9 / 255,
        wob = noise(u, y, 6, 5, 0xDA) - 128;
    for (int layer = 0; layer < 2 && best < 24; layer++)
        for (int i = fdiv(u, BT_PC) - 2; i <= fdiv(u, BT_PC) + 2; i++) {
            u32 k = hash3(i, layer, 0xD1);
            int cx = i * BT_PC + (int)(k % BT_PC),
                line = layer ? 135 - noise(cx, 0, 70, 1, 0xD2) * 12 / 255
                             : 129 - noise(cx, 0, 120, 1, 0xD3) * 15 / 255 - noise(cx, 0, 33, 1, 0xD4) * 10 / 255,
                r = layer ? 6 + (int)((k >> 8) % 8) : 5 + (int)((k >> 8) % 8) + (int)((k >> 12) % 3) * 5,
                cy = line + (int)((k >> 16) % 7) + r / 3,
                dx = u - cx,
                dy = (y - cy) * 5 / 4, /* (a little flat) */
                d;
            if (abs(dx) > r + 2 || abs(dy) > r + 2) continue;
            d = r * 16 - isqrt_i((dx * dx + dy * dy) * 256) + wob * 3 / 16; /* (a ragged outline) */
            if (d > best) {
                best = d;
                /* white on top, a soft shade from the middle down; lit from the left a little */
                shade = 240 - clampi((y - (cy - r / 2)) * 90 / r, 0, 110) - dx * 14 / r;
            }
        }
    if (y >= base && best < 24) { /* the bank */
        int d = (y - base) * 16 + 8 + wob / 8;
        if (d > best) {
            best = d;
            shade = 215 + (y - base) * 2;
        }
    }
    *shade_o = shade;
    return best;
}
static u16 bt_cloud(int u, int y)
{
    u32 h = hash3(u, y, 0xC7);
    int shade, unused = 0,
        best = bt_cov(u, y, &shade),
        a;
    u16 sky = bt_sky_col(u, y),
        cloud;
    if (best < 28 && best > -48) /* cloud above it: not the outline but a fold between two puffs */
        for (int k = 2; k <= 7 && best < 28; k += k < 4 ? 2 : 3)
            if (bt_cov(u, y - k, &unused) >= 28) {
                shade = best > 0 ? shade - (28 - best) / 2 : unused - 30;
                best = 28;
            }
    if (best <= 0) return sky;
    /* level streaks of shade through the bank, as the views show them */
    shade -= clampi(noise(u, y, 44, 7, 0xD7) - 112, 0, 110) * clampi(y - 108, 0, 16) / 11;
    shade += (noise(u, y, 9, 5, 0xD9) - 128) / 7;
    cloud = bt_pick(BT_CLOUD, clampi(shade, 0, 236), h, 60);
    a = best * 256 / 28;
    if (a >= 256) return cloud;
    return quant(mix(rgb15(sky), rgb15(cloud), a));
}
/* the view without its bushes at column u (a picture column, or beyond), row y */
static u16 bt_back(int u, int y)
{
    u32 h = hash3(u, y, 0xC7);
    int crest = bt_crest(u),
        ground = bt_ground(u);
    if (y >= ground) {
        int z = y - BT_HZ,
            A = (u - 160) * 256 / z,
            B = 65536 / z,
            thick = 3 + noise(u, 0, 47, 1, 0xA4) * 10 / 255 + noise(u, 0, 7, 1, 0xA5) * 5 / 255,
            t;
        if (y < ground + thick) {
            int d = (y - ground) * 255 / thick;
            t = 215 - d * 150 / 255 + (noise(u, y, 5, 3, 0xA6) - 128) * 90 / 128;
            return bt_pick(BT_TREE, t, h, 14);
        }
        t = (noise(A, B, 330, 330, 0xB1) * 4 + noise(A, B, 120, 120, 0xB2) * 3 + noise(A, B, 44, 44, 0xB3)) / 8;
        t = 150 + (t - 128) * 7 / 4;
        return bt_pick(BT_GRASS, t, h, 10);
    }
    if (y >= crest) {
        int t = 105 + (bt_fbm(u, y, 14, 5, 0xA8) - 128) * 5 / 2 + (y - crest) * 5;
        return bt_pick(BT_HILL, clampi(t, 16, 225), h, 30);
    }
    return bt_cloud(u, y);
}
/* the bushes on the meadow, far to near: one to a cell of the ground at most */
#define BT_CA 640
#define BT_CB 640
static void bt_bushes(int side, int pad)
{
    int u0 = pcol(side, side ? 1 : pad) - 40,
        u1 = pcol(side, side ? pad : 1) + 40;
    for (int ib = 65536 / 6 / BT_CB; ib >= 1; ib--) {
        int zmax = 65536 / (ib * BT_CB) + 2,
            ia0 = fdiv((u0 - 160) * 256 / (zmax > 0 ? (u0 < 160 ? 5 : zmax) : 1), BT_CA) - 1,
            ia1 = fdiv((u1 - 160) * 256 / (u1 > 160 ? 5 : zmax), BT_CA) + 1;
        for (int ia = ia0; ia <= ia1; ia++) {
            u32 h = hash3(ia, ib, 0xE3);
            int A0, B0, z16, cx, cy, rho, rx16, ry16, nl;
            if ((h & 255) < 70) continue;
            A0 = ia * BT_CA + (int)((h >> 8) % BT_CA);
            B0 = ib * BT_CB + (int)((h >> 18) % BT_CB);
            z16 = 65536 * 16 / B0;
            cy = BT_HZ + z16 / 16;
            cx = 160 + (int)((long long)A0 * z16 / 4096);
            if (cx < u0 || cx > u1 || cy < bt_ground(cx) + 3) continue;
            rho = 30 + (int)(hash3(ia, ib, 0xE4) % 60);
            rx16 = rho * z16 / 256;
            if (rx16 < 12) rx16 = 12;
            ry16 = rx16 * 2; /* (the rows it may reach) */
            nl = rx16 >= 56 ? 3 + (int)(hash3(ia, ib, 0xE9) % 3) : 1;
            for (int y = cy - ry16 / 8 - 1; y <= cy + 1; y++)
                for (int u = cx - rx16 / 16 - 2; u <= cx + rx16 / 16 + 3; u++) {
                    int X = side ? u - (PW - 1) : -u,
                        best = -1 << 20,
                        t = 0;
                    if (X < 1 || X >= bt_ow || y < 0 || y >= PH) continue;
                    if (y > cy) { /* its shade on the grass */
                        if (abs(u - cx - 1) * 16 < rx16 * 3 / 4 && bt_o[(size_t)y * bt_ow + X])
                            bt_o[(size_t)y * bt_ow + X] = bt_pick(BT_TREE, 215, hash3(u, y, 0xE8), 12) | 0x8000;
                        continue;
                    }
                    for (int j = 0; j < nl; j++) { /* its lobes: a clump, wider than tall */
                        u32 q = hash3(h, j, 0xEA);
                        int lr = nl == 1 ? rx16 : rx16 * (9 + (int)(q % 5)) / 20,
                            lx = nl == 1 ? 0 : (j * 2 - (nl - 1)) * (rx16 - lr) / (nl - 1) + (int)((q >> 4) % 17) - 8,
                            lh = lr * (12 + (int)((q >> 10) % 5)) / 16,
                            nx = ((u - cx) * 16 - lx) * 256 / lr,
                            ny = ((y - cy) * 16 + lh) * 256 / lh,
                            e = nx * nx + ny * ny;
                        if (abs(nx) > 300 || abs(ny) > 300) continue;
                        if (lr >= 40) e = e * (190 + noise(u, y, 3, 3, 0xE6 + j) * 120 / 255) / 256;
                        if (e > 65536 || 65536 - e + (int)(q & 4095) < best) continue;
                        best = 65536 - e + (int)(q & 4095);
                        t = 150 - ny * 70 / 256 - nx * 35 / 256 + (noise(u, y, 2, 2, 0xE7) - 128) * 60 / 128;
                        if (y == cy) t -= 50;
                    }
                    if (best == -1 << 20) continue;
                    bt_o[(size_t)y * bt_ow + X] = bt_pick(BT_TREE, t, hash3(u, y, 0xE8), 16) | 0x8000;
                }
        }
    }
}

/* both strips: the stone's texture quilted and the view drawn, then per texel the floor, the lit face, the shaded face under
   it or the sky beyond the far edge */
static void gen_bt(int pad)
{
    if (!ws_need_gen_bt()) return;
    pal_make();
    bt_mask();
    bt_ow = pad + 16;
    bt_o = malloc((size_t)bt_ow * PH * sizeof *bt_o);
    bt_t = malloc((size_t)bt_ow * PH * sizeof *bt_t);
    bt_sky = malloc((size_t)PW * PH * sizeof *bt_sky);
    bt_cl[0] = malloc((size_t)BT_NCL * PW * PH * sizeof **bt_cl);
    if (!bt_o || !bt_t || !bt_sky || !bt_cl[0]) {
        free(bt_o);
        free(bt_t);
        free(bt_sky);
        free(bt_cl[0]);
        bt_o = bt_t = bt_sky = 0;
        bt_cl[0] = 0;
        return;
    }
    for (int k = 1; k < BT_NCL; k++) bt_cl[k] = bt_cl[0] + (size_t)k * PW * PH;
    bt_lists();
    bt_face(0);
    bt_face(1);
    bt_stone();
    bt_ramp();
    for (int side = 0; side < 2; side++) {
        bt_dark_rows(side);
        bt_dark_light(side);
        memset(bt_o, 0, (size_t)bt_ow * PH * sizeof *bt_o);
        memset(bt_t, 0, (size_t)bt_ow * PH * sizeof *bt_t);
        if (bt_ncand) memset(bt_use, 0, (size_t)bt_ncand);
        for (int Xa = 1 - (BT_TW - BT_TS); Xa <= pad; Xa += BT_TS)
            for (int ya = -(BT_TW - BT_TS); ya < PH; ya += BT_TS) bt_tex_block(side, Xa, ya);
        for (int y = 0; y < PH; y++)
            for (int X = 1; X <= pad; X++)
                if (bt_need(X, y)) bt_o[(size_t)y * bt_ow + X] = bt_back(pcol(side, X), y) | 0x8000;
        bt_bushes(side, pad);
        for (int y = 0; y < PH; y++)
            for (int X = 1; X <= pad; X++) {
                u16 c;
                if (bt_ell(bt_dx(side, X), y))
                    c = bt_floor_col(side, X, y);
                else {
                    /* lit, over the lower edge */
                    int lit_cov = y > 184 ? clampi(X * 256 + 128 - bt_low256(side, y), 0, 256) : 256;
                    /* inside the far edge */
                    int in_far = clampi(bt_far256(y) - (X * 256 - 128), 0, 256);
                    u16 face = bt_face_col(side, X, y),
                        sky = in_far < 256 ? bt_o[(size_t)y * bt_ow + X] : 0;
                    c = face;
                    if (lit_cov < 256)
                        c = lit_cov ? quant(mix(rgb15(bt_dark_col(side, X, y)), rgb15(face), lit_cov))
                                    : bt_dark_col(side, X, y);
                    if (in_far < 256 && sky) c = in_far ? quant(mix(rgb15(sky), rgb15(c), in_far)) : sky;
                }
                strip[(size_t)y * 2 * pad + (side ? pad + (X - 1) : pad - X)] = (u16)(c & 0x7FFF);
            }
    }
    free(bt_o);
    free(bt_t);
    free(bt_sky);
    free(bt_cl[0]);
    bt_sky = 0;
    bt_cl[0] = 0;
    free(bt_cand);
    free(bt_cc);
    free(bt_use);
    bt_o = bt_t = 0;
    bt_cand = 0;
    bt_cc = 0;
    bt_use = 0;
    bt_ncand = 0;
}
