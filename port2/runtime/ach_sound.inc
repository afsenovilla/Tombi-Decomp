/* The pop-up's sound where Steam's is not (included by achievements.c): a short "tun-cu-TAN" played with the
 * instruments of the ending theme's sample bank, SOUND/SND_END.WVD of the player's disc (program 0 = the bells, 6 =
 * the pad, 4 = the bass), so nothing of it is shipped.  Rendered once, at the first pop-up, into 2.2 s of 44.1 kHz
 * stereo the way tools/audio.py render_song plays a SEQ (VAG samples, linear interpolation, the tones' SPU ADSR,
 * velocity / volumes / pan of the bank), then a small reverb, the level of Steam's own achievement sound (RMS) and a
 * fade at the end.  The user chose this one (2026-12-16; docs/ACHIEVEMENTS.md "The pop-up without Steam"). */
/* (no libm in the port: its own few functions) */
static double as_exp2(double x) {   /* 2^x */
    long long n = (long long)x;
    if (x < n) n--;
    double f = (x - n) * 0.69314718055994531, t = 1, r = 1;
    for (int k = 1; k < 20; k++) r += t *= f / k;
    for (; n > 0; n--) r *= 2;
    for (; n < 0; n++) r /= 2;
    return r;
}
static double as_sin(double x) {   /* |x| <= pi / 2 */
    double t = x, r = x;
    for (int k = 1; k < 12; k++) r += t *= -x * x / ((2 * k) * (2 * k + 1));
    return r;
}
/* Square root, without the maths library. */
static double as_sqrt(double x) {
    double r = x > 1 ? x : 1;
    if (x <= 0) return 0;
    for (int k = 0; k < 60; k++) r = 0.5 * (r + x / r);
    return r;
}
/* Loudest value of two channels. */
static float as_absmax(const float *a, const float *b, int n) {
    float m = 0;
    for (int k = 0; k < n; k++) {
        float x = a[k] < 0 ? -a[k] : a[k], y = b[k] < 0 ? -b[k] : b[k];
        if (x > m) m = x;
        if (y > m) m = y;
    }
    return m;
}

#define AS_RATE 44100
#define AS_LEN (AS_RATE * 22 / 10)

/* Reads a 16-bit value from a file. */
static unsigned as_u16(const unsigned char *p) { return p[0] | p[1] << 8; }
/* Reads a 32-bit value from a file. */
static unsigned as_u32(const unsigned char *p) { return as_u16(p) | as_u16(p + 2) << 16; }

/* SPU ADPCM -> float samples (+1 guard sample); *ls / *le = loop start / end, -1 when it plays once */
static float *as_vag(const unsigned char *d, unsigned n, int *len, int *ls, int *le) {
    static const int F[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
    float *out = malloc(((size_t)n / 16 * 28 + 2) * sizeof *out);
    int k = 0, s1 = 0, s2 = 0;
    *ls = *le = -1;
    if (!out) return 0;
    for (unsigned o = 0; o + 16 <= n; o += 16) {
        int sh = d[o] & 15, fl = d[o + 1], f = d[o] >> 4;
        if (f > 4) f = 4;
        if (sh > 12) sh = 9;
        if (fl == 7 && o) {
            int z = 1;
            for (int j = 2; j < 16; j++) z &= !d[o + j];
            if (z) break;
        }
        if ((fl & 4) && *ls < 0) *ls = k;
        for (int j = 2; j < 16; j++)
            for (int h = 0; h < 2; h++) {
                int nib = h ? d[o + j] >> 4 : d[o + j] & 15;
                if (nib & 8) nib -= 16;
                int s = ((nib * 4096) >> sh) + ((s1 * F[f][0] + s2 * F[f][1] + 32) >> 6);
                s = s < -32768 ? -32768 : s > 32767 ? 32767 : s;
                out[k++] = s / 32768.f;
                s2 = s1;
                s1 = s;
            }
        if (fl & 1) {
            if (fl & 2) *le = k;
            break;
        }
    }
    if (*ls < 0 || *le <= *ls) *ls = *le = -1;
    out[k] = *le > 0 ? out[*ls] : 0;   /* the sample after the last: across the loop point, or silence */
    *len = k;
    return out;
}

/* the SPU envelope (0..32767) of a note held n_on samples, one value per sample, then its release; returns its
   length (<= cap) */
static int as_env(float *e, int cap, unsigned a1, unsigned a2, int n_on) {
    int ar_exp = a1 >> 15, ash = (a1 >> 10) & 31, ast = (a1 >> 8) & 3, dsh = (a1 >> 4) & 15, sl = a1 & 15;
    int sexp = a2 >> 15, sdec = (a2 >> 14) & 1, ssh = (a2 >> 8) & 31, sst = (a2 >> 6) & 3, rexp = (a2 >> 5) & 1,
        rsh = a2 & 31;
    double lv = 0, SL = (sl + 1) * 0x800;
    int phase = 0, t = 0, cnt = 0;   /* 0 attack, 1 decay, 2 sustain, 3 release */
    while (t < cap) {
        if (t == n_on && phase < 3) phase = 3, cnt = 0;
        e[t++] = (float)(lv / 32767.0);
        int sh, w;
        double s;
        switch (phase) {
        case 0:
            sh = ash;
            w = 1 << (sh > 11 ? sh - 11 : 0);
            if (ar_exp && lv >= 0x6000) w *= 4;
            if (++cnt < w) break;
            cnt = 0;
            lv += (double)((7 - ast) << (sh < 11 ? 11 - sh : 0));
            if (lv >= 32767) lv = 32767, phase = 1;
            break;
        case 1:
            w = 1 << (dsh > 11 ? dsh - 11 : 0);
            if (lv <= SL) {
                phase = 2;
                break;
            }
            if (++cnt < w) break;
            cnt = 0;
            lv *= 1.0 - (double)(8 << (dsh < 11 ? 11 - dsh : 0)) / 32768.0;
            break;
        case 2:
            w = 1 << (ssh > 11 ? ssh - 11 : 0);
            if (!sdec && sexp && lv >= 0x6000) w *= 4;
            if (++cnt < w) break;
            cnt = 0;
            if (!sdec) {
                lv += (double)((7 - sst) << (ssh < 11 ? 11 - ssh : 0));
                if (lv > 32767) lv = 32767;
            } else {
                s = (double)((8 - sst) << (ssh < 11 ? 11 - ssh : 0));
                lv = sexp ? lv * (1.0 - s / 32768.0) : lv - s;
                if (lv < 2) return t;   /* the voice dies */
            }
            break;
        default:
            if (lv <= 2) return t;
            w = 1 << (rsh > 11 ? rsh - 11 : 0);
            if (++cnt < w) break;
            cnt = 0;
            s = (double)(8 << (rsh < 11 ? 11 - rsh : 0));
            lv = rexp ? lv * (1.0 - s / 32768.0) : lv - s;
            if (lv < 0) lv = 0;
        }
    }
    return t;
}

/* Makes the achievement's tune with the samples of the game. */
static short *ach_sound_render(unsigned *frames) {
    /* (start, end in 1/960 s: the ticks of the 120 bpm, 480 per beat SEQ the sound was made as; program, key, velocity) */
    static const struct { unsigned short t, end; unsigned char prog, key, vel; } NT[] = {
        {0, 96, 0, 79, 80},     {96, 192, 0, 86, 66},   {220, 1372, 0, 91, 127},   /* G5 D6 G6 */
        {220, 1468, 6, 55, 80}, {220, 1468, 6, 59, 80}, {220, 1468, 6, 62, 80},    /* G3 B3 D4 */
        {0, 96, 4, 43, 66},     {96, 192, 4, 38, 55},   {220, 1372, 4, 43, 127},   /* G2 D2 G2 */
    };
    static const unsigned char chvol[8] = {127, 0, 0, 0, 127, 0, 90};   /* CC7 of the channel of each program */
    unsigned n = 0;
    unsigned char *d = pa_read("SOUND/SND_END.WVD", &n);
    float *L = 0, *R = 0, *env = 0, *vag[256] = {0};
    int vlen[256], vls[256], vle[256];
    short *pcm = 0;
    if (!d || n < 64) goto out;
    {
        /* the bank: offset tables of bodies (VB) and headers (VAB) at the start (tools/audio.py split_wvd) */
        unsigned bt = as_u32(d), ht = as_u32(d + 4), bo, ho;
        if (bt + 8 > n || ht + 8 > n) goto out;
        bo = as_u32(d + bt);   /* (bank 0's offset = the table's own size) */
        ho = as_u32(d + ht);
        if (bt + bo + 4 <= n && !memcmp(d + bt + bo, "pBAV", 4)) {   /* (header table first) */
            unsigned x = bt; bt = ht; ht = x;
            bo = as_u32(d + bt);
            ho = as_u32(d + ht);
        }
        const unsigned char *h = d + ht + ho, *body = d + bt + bo;
        if (ht + ho + 32 + 128 * 16 > n || memcmp(h, "pBAV", 4)) goto out;
        int ps = as_u16(h + 18), vs = as_u16(h + 22), mvol = h[24];
        if (vs > 255 || ps > 128) goto out;
        const unsigned char *tones = h + 32 + 128 * 16, *sizes = tones + ps * 16 * 32;
        if ((unsigned)(sizes + 512 - d) > n) goto out;
        unsigned off = 0;
        for (int k = 1; k <= vs; k++) {
            unsigned sz = as_u16(sizes + 2 * k) * 8;
            if ((unsigned)(body - d) + off + sz > n) goto out;
            vag[k] = as_vag(body + off, sz, &vlen[k], &vls[k], &vle[k]);
            off += sz;
        }
        L = calloc(AS_LEN, sizeof *L);
        R = calloc(AS_LEN, sizeof *R);
        env = malloc(AS_LEN * sizeof *env);
        if (!L || !R || !env) goto out;
        for (unsigned i = 0; i < sizeof NT / sizeof NT[0]; i++) {
            /* the program: the gi-th program with tones; its tone records carry gi */
            int gi = -1, ntones = 0, pvol = 127, ppan = 64;
            for (int p = 0, g = 0; p < 128; p++) {
                const unsigned char *pr = h + 32 + p * 16;
                if (!pr[0]) continue;
                if (p == NT[i].prog) {
                    gi = g, ntones = pr[0], pvol = pr[1], ppan = pr[4];
                    break;
                }
                g++;
            }
            if (gi < 0 || gi >= ps) continue;
            int st = NT[i].t * AS_RATE / 960, n_on = NT[i].end * AS_RATE / 960 - st;
            for (int tn = 0; tn < ntones && tn < 16; tn++) {
                const unsigned char *t = tones + (gi * 16 + tn) * 32;
                int v = as_u16(t + 22);
                unsigned a1 = as_u16(t + 16), a2 = as_u16(t + 18);
                if (!v || v > vs || !vag[v] || NT[i].key < t[6] || NT[i].key > t[7]) continue;
                double r = as_exp2((NT[i].key - t[4] + t[5] / 128.0) / 12.0);
                int ne = as_env(env, AS_LEN - st, a1, a2, n_on);
                double g = NT[i].vel / 127.0 * chvol[NT[i].prog] / 127.0 * pvol / 127.0 * t[2] / 127.0 * mvol / 127.0;
                int pan = 64 + (t[3] - 64) + (ppan - 64);
                pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
                double a = pan / 127.0 * 1.5707963267948966, gl = g * as_sin(1.5707963267948966 - a) * 1.4142135623730951,
                       gr = g * as_sin(a) * 1.4142135623730951;
                const float *x = vag[v];
                int ls = vls[v], le = vle[v];
                for (int k = 0; k < ne; k++) {
                    double pos = k * r;
                    if (ls < 0) {
                        if (pos >= vlen[v]) break;   /* one shot: the voice ends with the sample */
                    } else if (pos >= le)
                        {
                        double q = (pos - ls) / (le - ls);
                        pos = ls + (pos - ls) - (double)(long long)q * (le - ls);
                    }
                    int i0 = (int)pos;
                    float fr = (float)(pos - i0), y = (x[i0] * (1 - fr) + x[i0 + 1] * fr) * env[k];
                    L[st + k] += (float)(y * gl);
                    R[st + k] += (float)(y * gr);
                }
            }
        }
        /* reverb: 4 feed-forward combs (11 echoes each) and 2 all-passes per channel, 28 % wet */
        static const int CD[4] = {1557, 1617, 1491, 1422};
        static const float CG[4] = {0.80f, 0.79f, 0.81f, 0.80f};
        float *acc = malloc(AS_LEN * sizeof *acc), *y = malloc(AS_LEN * sizeof *y);
        if (!acc || !y) {
            free(acc);
            free(y);
            goto out;
        }
        float pk = as_absmax(L, R, AS_LEN);
        if (pk <= 0) pk = 1;
        for (int c = 0; c < 2; c++) {
            float *s = c ? R : L;
            for (int k = 0; k < AS_LEN; k++) s[k] *= 0.89f / pk;   /* (render_song's level) */
            memset(acc, 0, AS_LEN * sizeof *acc);
            for (int j = 0; j < 4; j++) {
                int dl = CD[j] + c * 23;
                for (int k = 0; k < AS_LEN; k++) {
                    float v = s[k], g = 1;
                    for (int e = 1; e < 12 && k - dl * e >= 0; e++) g *= CG[j], v += s[k - dl * e] * g;
                    acc[k] += v / 4;
                }
            }
            for (int pass = 0; pass < 2; pass++) {
                int dl = pass ? 556 : 225;
                for (int k = 0; k < AS_LEN; k++)
                    y[k] = -0.5f * acc[k] + (k >= dl ? acc[k - dl] + 0.5f * y[k - dl] : 0);
                memcpy(acc, y, AS_LEN * sizeof *acc);
            }
            for (int k = 0; k < AS_LEN; k++) s[k] = s[k] * 0.86f + acc[k] * 0.28f;
        }
        free(acc);
        free(y);
        /* fade the last 0.3 s; level: RMS of Steam's sound (1279), peaks under 0.92 */
        int fl = AS_RATE * 3 / 10;
        double ms = 0;
        for (int k = 0; k < AS_LEN; k++) {
            if (k >= AS_LEN - fl) {
                float f = (float)(AS_LEN - 1 - k) / (fl - 1);
                L[k] *= f;
                R[k] *= f;
            }
            double m = (L[k] + R[k]) * 0.5;
            ms += m * m;
        }
        double gain = ms > 0 ? (1279.0 / 32767.0) / as_sqrt(ms / AS_LEN) : 1;
        pk = as_absmax(L, R, AS_LEN);
        if (pk * gain > 0.92) gain = 0.92 / pk;
        if (!(pcm = malloc((size_t)AS_LEN * 4))) goto out;
        for (int k = 0; k < AS_LEN; k++) {
            pcm[2 * k] = (short)(L[k] * gain * 32767);   /* (toward zero, like the mock-up) */
            pcm[2 * k + 1] = (short)(R[k] * gain * 32767);
        }
        *frames = AS_LEN;
    }
out:
    for (int k = 0; k < 256; k++) free(vag[k]);
    free(L);
    free(R);
    free(env);
    free(d);
    if (!pcm) port_printf("[port] achievement sound: SOUND/SND_END.WVD not usable, no sound\n");
    else if (port_verbose) port_printf("[port] achievement sound: made from SOUND/SND_END.WVD\n");
    return pcm;
}
