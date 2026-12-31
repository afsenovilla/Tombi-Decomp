/* tools/tomba3d_fit: legs PART OF IN OUT WEIGHT [frames]: the legs again, and nothing else, with joints that only bend as a
   leg's do: a knee is a hinge, a foot hardly turns on its shin.  The fit's first legs matched the drawings with any turn, so
   one foot spun or one leg went its own way between two drawings.  WEIGHT: how much they must be like the neighbours'; what a
   drawing hides (most have one leg behind the other) follows the other leg. */
#include "fit.h"
static unsigned rs = 1;
/* Random number from 0 to 1. */
static float rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (float)(rs & 0xffffff) / 16777216.f; }
/* Random number near 0, with a bell shape. */
static float gau(void) { return (rnd() + rnd() + rnd() - 1.5f) * 1.6f; }
/* turns in degrees round x (out to the side), y (on the bone), z (forward and back) of the hip, knee and ankle; the right leg's are
   mirrored, so that both have the same limits */
typedef struct { float a[2][3][3]; } Legs;
static const float LIM[3][3][2] = { { { -8, 45 }, { -38, 8 }, { -112, 50 } }, { { 0, 0 }, { 0, 0 }, { 0, 100 } }, { { -10, 10 }, { -18, 8 }, { -48, 62 } } };
static const int FIRST[2] = { 9, 12 };
/* Keeps the legs' angles inside their limits. */
static void clampl(Legs *l)
{
    for (int s = 0; s < 2; s++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++)
        l->a[s][j][k] = fmaxf(LIM[j][k][0], fminf(LIM[j][k][1], l->a[s][j][k]));
}
/* Reads the legs' angles of a pose. */
static void take(const P *p, Legs *l)
{
    for (int s = 0; s < 2; s++) for (int j = 0; j < 3; j++) {
        const float *q = p->q[FIRST[s] + j];
        float n = sqrtf(q[1] * q[1] + q[2] * q[2] + q[3] * q[3]), t = 2 * atan2f(n, fabsf(q[0])) * 57.29578f, g = n > 1e-6f ? t / n * (q[0] < 0 ? -1 : 1) : 0;
        for (int k = 0; k < 3; k++) l->a[s][j][k] = q[1 + k] * g * (s && k < 2 ? -1 : 1);
    }
    clampl(l);
}
/* Writes the legs' angles in a pose. */
static void put(P *p, const Legs *l)
{
    for (int s = 0; s < 2; s++) for (int j = 0; j < 3; j++) {
        float v[3], t = 0, *q = p->q[FIRST[s] + j];
        for (int k = 0; k < 3; k++) v[k] = l->a[s][j][k] * (s && k < 2 ? -1 : 1) / 57.29578f, t += v[k] * v[k];
        t = sqrtf(t);
        q[0] = cosf(t / 2);
        for (int k = 0; k < 3; k++) q[1 + k] = t > 1e-6f ? v[k] / t * sinf(t / 2) : 0;
    }
}
/* Cost of the legs going through each other. */
static float legs_apart(const float (*a)[3], const float (*b)[3])
{
    float c = 0;
    static const float W[3] = { 1, 1, 0.6f };
    for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) { float d = (a[j][k] - b[j][k]) / 57.29578f; c += W[j] * d * d; }
    return c;
}
/* Cost of some legs for a sprite. */
static float score(P *p, const Legs *l, const Spr *s, Buf *b, const Legs *nb[2], float nw)
{
    put(p, l);
    float c = image_cost(p, s, b) + 5 * legs_apart(l->a[0], l->a[1]);
    for (int i = 0; i < 2; i++) if (nb[i]) c += nw * (legs_apart(l->a[0], nb[i]->a[0]) + legs_apart(l->a[1], nb[i]->a[1]));
    M3 rot[NP]; float pos[NP][3]; int done = 0;
    for (int h = 0; h < nh; h++) if (hint[h].frame == s->frame && hint[h].part >= 8) {
        int k = hint[h].part; float w[3], o[2];
        if (!done) skel(p, rot, pos), done = 1;
        for (int a = 0; a < 3; a++) w[a] = pos[k][a] + rot[k][a][0] * MARK[k][0] + rot[k][a][1] * MARK[k][1] + rot[k][a][2] * MARK[k][2];
        proj(w, o);
        float dx = o[0] - hint[h].x, dy = o[1] - hint[h].y, d = dx * dx + dy * dy;
        c += hint[h].w * 4 * (d < 100 ? d : 100 + (sqrtf(d) - 10) * 20);
    }
    return c;
}
static Legs lib[2400];
static int nlib;
/* Fits only the legs of the poses. */
int main(int c, char **v)
{
    static P in[400]; static u8 have[400]; static Legs was[400]; static int nbr[400][2];
    init(getenv("T2_DISC")); sprites(); hints("tools/tomba3d_fit/hints.txt");
    int part = atoi(v[1]), of = atoi(v[2]), k = 0;
    float nw = atof(v[5]);
    loadp(v[3], in, have);
    for (int f = 0; f < 400; f++) if (have[f]) take(&in[f], &was[f]);
    for (int i = 0; i < pose_n; i += 3) {
        P p; int bad = 0;
        for (int j = 0; j < NP; j++) for (int a = 0; a < 4; a++) { p.q[j][a] = poses[i].rot[j][a]; if (!(fabsf(p.q[j][a]) <= 1.01f)) bad = 1; }
        if (!bad) take(&p, &lib[nlib++]);
    }
    memset(nbr, 255, sizeof nbr);
    FILE *f = fopen("build/t3dfit/nbr.txt", "r"), *o = fopen(v[4], "w");
    for (int a, b, d; fscanf(f, "%d %d %d", &a, &b, &d) == 3;) nbr[a][0] = b, nbr[a][1] = d;
    fclose(f);
    Buf *b = malloc(sizeof *b);
    for (int i = 0; i < nspr; i++) {
        const Spr *s = &spr[i]; int fr = s->frame, want = c < 7;
        for (int j = 6; j < c; j++) if (atoi(v[j]) == fr) want = 1;
        if (!want || !have[fr] || k++ % of != part) continue;
        rs = (unsigned)fr * 31 + 7;
        cur_frame = fr;
        P p = in[fr]; const Legs *nb[2] = { 0, 0 };
        Legs best = was[fr], top[4]; float tc[4], bc;
        for (int j = 0; j < 2; j++) if (nbr[fr][j] >= 0 && have[nbr[fr][j]]) nb[j] = &was[nbr[fr][j]];
        for (int j = 0; j < 4; j++) top[j] = best, tc[j] = j ? 1e9f : score(&p, &best, s, b, nb, nw);
        for (int m = 0; m < nlib + 2; m++) {
            Legs t = m < nlib ? lib[m] : nb[m - nlib] ? *nb[m - nlib] : best;
            float e = score(&p, &t, s, b, nb, nw); int w = 1;
            for (int j = 2; j < 4; j++) if (tc[j] > tc[w]) w = j;
            if (e < tc[w]) tc[w] = e, top[w] = t;
        }
        bc = 1e9f;
        for (int j = 0; j < 4; j++) {
            Legs l = top[j]; float e = tc[j]; int n = 700;
            for (int r = 0; r < n; r++) {
                Legs t = l; float a = 22 * (1 - 0.9f * (float)r / (float)n);
                int both = rnd() < 0.3f, side = rnd() * 2;
                for (int g = 0; g < 1 + (rnd() < 0.6f) + (rnd() < 0.3f); g++) {
                    int joint = rnd() * 3, ax = rnd() < 0.7f ? 2 : rnd() * 3; float d = gau() * a;
                    t.a[side][joint][ax] += d;
                    if (both) t.a[!side][joint][ax] += d;
                }
                if (rnd() < 0.04f) memcpy(t.a[side], t.a[!side], sizeof t.a[0]);
                clampl(&t);
                float q = score(&p, &t, s, b, nb, nw);
                if (q < e) e = q, l = t;
            }
            if (e < bc) bc = e, best = l;
        }
        float before = image_cost(&in[fr], s, b);
        put(&p, &best);
        fprintf(stderr, "%d image %.0f -> %.0f\n", fr, before, image_cost(&p, s, b));
        save(o, fr, &p);
    }
    fclose(o);
}
