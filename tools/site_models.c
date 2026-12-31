/* The turning 3D models of the website (tools/site_models.py builds and runs this; see there).

   Draws one of the port's Tombi! 2 models from any side, with the port's own code (port2/runtime/tomba3d.c, pigs3d.c, birds3d.c):
   the same meshes, poses and repainted palettes, with a depth buffer and smooth edges in place of the PlayStation's drawing order.
     MODEL=1 (Tomba), 2 (pig), 3 (Kokka bird), one program each, as the three files share their names.
     site_models DISC CLUTS WIDTH HEIGHT SCALE CX CY PITCH < jobs > pixels
   DISC: the player's Tombi! 2 disc; CLUTS: a file with the sprite's palettes (16 words each); a job is a line
     FIRST COUNT AT YAW PALETTE     (AT in the loop of COUNT poses from FIRST on; YAW in degrees; which of CLUTS)
   and gives WIDTH x HEIGHT RGBA pixels, straight alpha.  Tomba's poses under 1000 are the port's drawings (tomba3d_poses.inc) and
   those from 1000 on the second game's own. */
#include <math.h>
#include <stdarg.h>
#if MODEL == 1
#define T3D_FIT
#include "../port2/runtime/tomba3d.c"
#elif MODEL == 2
#include "../port2/runtime/pigs3d.c"
#else
#include "../port2/runtime/birds3d.c"
#endif
#include <stdio.h>
int port_frame, PLAYER_ANIM_TABLE[90];
char *CURRENT_OT;
void *NEXT_PRIM;
unsigned char *PLAYER_EXT;
/* The port's log function, for this program. */
void port_printf(const char *f, ...)
{
    va_list a;
    va_start(a, f);
    vfprintf(stderr, f, a);
    va_end(a);
}
#if MODEL == 2
/* Stand-in: no birds in this program. */
int port_birds3d_is(const unsigned char *b) { (void)b; return 0; }
/* Stand-in: no birds in this program. */
int port_birds3d_draw(void *o, int xy, int z, int s) { (void)o, (void)xy, (void)z, (void)s; return 0; }
#endif

#define SS 4                    /* samples across a pixel */
static int W, H;
static float zoom, cx, cy, tilt;
static float *depth;
static unsigned char *big;
static const unsigned short *texels;

/* Draws a triangle with its texture and depth. */
static void triangle(float (*p)[3], const unsigned char (*uv)[2], const unsigned char (*rgb)[3], int clut)
{
    int w = W * SS, h = H * SS;
    float X[3], Y[3], area;
    for (int j = 0; j < 3; j++) X[j] = (p[j][0] - cx) * zoom * SS + w / 2.0f, Y[j] = (p[j][1] - cy) * zoom * SS + h / 2.0f;
    area = (X[1] - X[0]) * (Y[2] - Y[0]) - (Y[1] - Y[0]) * (X[2] - X[0]);
    if (area <= 0) return;                                  /* seen from behind */
    int x0 = (int)fmaxf(0, floorf(fminf(X[0], fminf(X[1], X[2])))), x1 = (int)fminf(w - 1, ceilf(fmaxf(X[0], fmaxf(X[1], X[2]))));
    int y0 = (int)fmaxf(0, floorf(fminf(Y[0], fminf(Y[1], Y[2])))), y1 = (int)fminf(h - 1, ceilf(fmaxf(Y[0], fmaxf(Y[1], Y[2]))));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float a = ((X[1] - x - .5f) * (Y[2] - y - .5f) - (Y[1] - y - .5f) * (X[2] - x - .5f)) / area,
                  b = ((X[2] - x - .5f) * (Y[0] - y - .5f) - (Y[2] - y - .5f) * (X[0] - x - .5f)) / area, c = 1 - a - b;
            if (a < 0 || b < 0 || c < 0) continue;
            float z = a * p[0][2] + b * p[1][2] + c * p[2][2];
            if (z >= depth[y * w + x]) continue;
            int u = (int)(a * uv[0][0] + b * uv[1][0] + c * uv[2][0] + .01f), v = (int)(a * uv[0][1] + b * uv[1][1] + c * uv[2][1] + .01f);
            int t = texels[clut * PORT_T3D_W + (texels[v * PORT_T3D_W + u / 4] >> u % 4 * 4 & 15)];
            if (!t) continue;                               /* a hole */
            depth[y * w + x] = z;
            unsigned char *o = big + 4 * (y * w + x);
            for (int k = 0; k < 3; k++) {
                float l = (t >> 5 * k & 31) * 255 / 31.0f * (a * rgb[0][k] + b * rgb[1][k] + c * rgb[2][k]) / 128;
                o[k] = (unsigned char)(l > 255 ? 255 : l);
            }
            o[3] = 255;
        }
}
/* a face of a part, wherever the figure put it; the eye is a little above */
static void face(int n, short (*v)[3], const unsigned char (*uv)[2], const unsigned char (*rgb)[3], int clut, float (*r)[3], const float *at, float size)
{
    static const unsigned char half[2][3] = { { 0, 1, 2 }, { 1, 3, 2 } };
    float p[4][3], s = sinf(tilt), c = cosf(tilt);
    for (int j = 0; j < n; j++) {
        float q[3];
        for (int a = 0; a < 3; a++) q[a] = (r[a][0] * v[j][0] + r[a][1] * v[j][1] + r[a][2] * v[j][2]) * size + at[a];
        float y = q[1] * c - q[2] * s, z = q[1] * s + q[2] * c, k = FAR_AWAY / (FAR_AWAY + z);
        p[j][0] = q[0] * k, p[j][1] = y * k, p[j][2] = z;
    }
    for (int h = 0; h < n - 2; h++) {
        float P[3][3];
        unsigned char T[3][2], C[3][3];
        for (int j = 0; j < 3; j++) memcpy(P[j], p[half[h][j]], 12), memcpy(T[j], uv[half[h][j]], 2), memcpy(C[j], rgb[half[h][j]], 3);
        triangle(P, (const unsigned char (*)[2])T, (const unsigned char (*)[3])C, clut);
    }
}

#if MODEL == 1
static const Drawn MINE[] = {
#include "../port2/runtime/tomba3d_poses.inc"
};
/* Finds a pose made for the website. */
static const Drawn *mine(int k)
{
    for (unsigned i = 0; i < sizeof MINE / sizeof MINE[0]; i++) if (MINE[i].frame == k) return &MINE[i];
    return 0;
}
/* Fills in a pose by its number. */
static void pose_of(int k, Pose *p)
{
    if (k >= 1000) *p = poses[k - 1000];
    else if (mine(k)) unpack(p, mine(k), 0);
    p->x = p->y = 0;
}
/* where a loop of poses is at `at`, on a curve through them (Catmull-Rom): the second game's run has only four, and straight
   lines between those jerk at each one */
static void on_curve(Pose *o, int first, int count, float at)
{
    int k = (int)at;
    float t = at - k, w[4] = { ((2 - t) * t - 1) * t / 2, ((3 * t - 5) * t * t + 2) / 2, ((4 - 3 * t) * t + 1) * t / 2, (t - 1) * t * t / 2 };
    Pose p[4];
    for (int j = 0; j < 4; j++) pose_of(first + (k + j - 1 + count) % count, &p[j]);
    memset(o, 0, sizeof *o);
    for (int i = 0; i < PARTS; i++) {
        float n = 0;
        for (int j = 0; j < 4; j++) {
            float *q = p[j].rot[i], *was = p[j ? j - 1 : 0].rot[i];
            if (q[0] * was[0] + q[1] * was[1] + q[2] * was[2] + q[3] * was[3] < 0) for (int a = 0; a < 4; a++) q[a] = -q[a];
            for (int a = 0; a < 4; a++) o->rot[i][a] += w[j] * q[a];
        }
        for (int a = 0; a < 4; a++) n += o->rot[i][a] * o->rot[i][a];
        for (int a = 0; a < 4; a++) o->rot[i][a] /= sqrtf(n);
    }
}
/* the second game's standing pose, its shoulders lower: the arms turned down and set lower (the user, 2026-12-27: "Bájale un
   poco los hombros") */
#define STANDS 1000
#define RELAX 26                /* degrees */
#define LOWER 5
/* Draws the player's model. */
static void draw(int first, int count, float at, float yaw, const unsigned short *clut)
{
    Pose p;
    M3 rot[PARTS], base;
    float pos[PARTS][3], turn_y[4] = { cosf(yaw / 2), 0, sinf(yaw / 2), 0 };
    const Drawn *d = mine(first);
    int eyes = d ? d->eyes : LIDDED, mouth = d ? d->mouth : NONE, open = d ? d->open : 0;
    on_curve(&p, first, count, at);
    matrix(base, turn_y);
    for (int i = 0; i < PARTS; i++) {
        int up = tree[i][0];
        float at_y = tree[i][2];
        matrix(rot[i], p.rot[i]);
        if (first == STANDS && (i == 2 || i == 5)) {        /* the upper arms, with what hangs from them */
            float v = (i == 2 ? -RELAX : RELAX) * 0.0174533f;
            M3 down = { { 1, 0, 0 }, { 0, cosf(v), -sinf(v) }, { 0, sinf(v), cosf(v) } };
            mul(rot[i], down, rot[i]);
            at_y += LOWER;
        }
        mul(rot[i], up < 0 ? base : rot[up], rot[i]);
        for (int k = 0; k < 3; k++)
            pos[i][k] = up < 0 ? 0 : pos[up][k] + rot[up][k][0] * tree[i][1] + rot[up][k][1] * at_y + rot[up][k][2] * tree[i][3];
    }
    if (count > 1)                                          /* his four-pose gaits: up in each stride, down when the legs pass */
        for (int i = 0; i < PARTS; i++) pos[i][1] += 7 * cosf(at * 3.14159265f);
    texels = port_tomba3d_texture(clut, clut + 16);
    for (int e = 0; e < PARTS + (popping(eyes) != 0); e++) {
        int i = e < PARTS ? e : 1;
        const Mesh *g = e == PARTS ? &balls : &mesh[i == 1 && open_head(mouth) ? 18 : (i == 4 || i == 7) && open ? OPEN_HAND + (i == 7) : i];
        for (int f = 0; f < g->n; f++) {
            Face s = g->f[f];
            int row = s.clut;
            if (i == 1) for (int j = 0; j < s.n; j++) row = dress(&g->f[f], j, eyes, mouth, s.uv[j]);
            face(s.n, s.v, (const u8 (*)[2])s.uv, (const u8 (*)[3])s.c, row + CLUTS, rot[i], pos[i], i == 1 ? HEAD : 1);
        }
    }
}
/* Loads the player's model. */
static int ready(const char *disc) { port_tomba3d_path = disc; return load() > 0; }
#elif MODEL == 2
#define WINGED 1000             /* the purple pig that flies in the lava caves: its poses from here on */
#define WING_SIZE 1.6f
#define FLIGHT 200              /* from this pose on he flies forward; before it he hovers on the spot */

/* A wing (parts 16 and 17: a flat square, its root at (4, -21) and its tip at the corner across) out to its side and `up` radians
   over it.  The port's own (pigs3d.c, wings()) are fitted to the sprite, and are not to be seen from some sides. */
static void wing(int i, float yaw, float lean, float up, float (*rot)[3][3], float (*pos)[3])
{
    static const float S = 0.975f, T = 0.223f;
    float side = i == 16 ? -1 : 1, e[3] = { 0, yaw, lean * 0.4f }, base[3][3], to[3][3], m[3][3];
    float span[3] = { -0.3f, -sinf(up), side * cosf(up) }, back[3] = { -1, 0.35f, 0 }, n, d;
    n = sqrtf(span[0] * span[0] + span[1] * span[1] + span[2] * span[2]);
    for (int k = 0; k < 3; k++) span[k] /= n;
    d = span[0] * back[0] + span[1] * back[1] + span[2] * back[2];
    for (int k = 0; k < 3; k++) back[k] -= d * span[k];
    n = sqrtf(back[0] * back[0] + back[1] * back[1] + back[2] * back[2]);
    for (int k = 0; k < 3; k++) back[k] /= n;
    for (int k = 0; k < 3; k++) {
        float over = span[(k + 1) % 3] * back[(k + 2) % 3] - span[(k + 2) % 3] * back[(k + 1) % 3];
        to[k][0] = WING_SIZE * (-S * span[k] + T * back[k]);
        to[k][1] = WING_SIZE * (T * span[k] + S * back[k]);
        to[k][2] = -WING_SIZE * over;
    }
    port_t3d_euler(base, e);
    port_t3d_mul(m, base, to);
    memcpy(rot[i], m, sizeof m);
    for (int a = 0; a < 3; a++) {
        pos[i][a] = pos[0][a] + rot[0][a][0] * tree[i][1] + rot[0][a][1] * tree[i][2] + rot[0][a][2] * tree[i][3];
        pos[i][a] -= m[a][0] * 4 + m[a][1] * -21;                       /* the root on the shoulder */
    }
}

/* Draws the pigs' model. */
static void draw(int first, int count, float at, float yaw, const unsigned short *clut)
{
    Pose p;
    int flies = first >= WINGED, k0 = first % WINGED;
    float rot[PARTS][3][3], pos[PARTS][3], lean = flies ? k0 >= FLIGHT ? 650 : 0 : 0, beat = at / count * 6.2831853f;
    if (flies && k0 < FLIGHT) at = 0;                       /* only his wings move */
    mix(&p, &poses[k0 + (int)at], &poses[k0 + ((int)at + 1) % count], at - (int)at);
    figure(&p, yaw * 4096 / 6.2831853f, lean, rot, pos);
    if (flies)
        for (int i = 16; i < PARTS; i++) wing(i, yaw * 4096 / 6.2831853f, lean, 0.65f + 0.35f * cosf(beat), rot, pos);
    list[0].purple = (u8)flies;
    texels = port_pigs3d_texture(0, clut);
    for (int k = 0; k < 9; k++) rot[15][k / 3][k % 3] *= FORK_SIZE;
    for (int i = 0; i < (flies ? PARTS : 16); i++) {
        const Mesh *g = &mesh[i];
        for (int f = 0; f < g->n; f++) {
            Face s = g->f[f];
            for (int j = 0; j < 4; j++) for (int k = 0; k < 3; k++) s.c[j][k] = (u8)(i >= 16 ? 150 : 44 + (s.c[j][k] * 3 >> 2));      /* (the first game's light, as port_pigs3d_draw) */
            face(s.n, s.v, (const u8 (*)[2])s.uv, (const u8 (*)[3])s.c, s.clut + ROW_CLUT, rot[i], pos[i], 1);
        }
    }
}
/* Loads the pigs' model. */
static int ready(const char *disc) { port_pigs3d_path = disc; return load() > 0; }
#else
static void draw(int first, int count, float at, float yaw, const unsigned short *clut)       /* first: the sprite's drawings (birds3d_map.inc) */
{
    Pose p;
    float v[NUMBERS], rot[PARTS][3][3], pos[PARTS][3];
    const Kind *b = &kinds[RED_BIRD];
    int rows;
    const Line *l = line_of(RED_BIRD, first + (int)at), *m = line_of(RED_BIRD, first + ((int)at + 1) % count);
    if (!l || !m) return;
    between(&p, v, b->poses, l, m, at - (int)at);
    v[LOOK] = 0;
    figure(b, &p, v, yaw * 360 / 6.2831853f, 1, l->place == FOOT, rot, pos);
    texels = port_birds3d_texture(0, clut, &rows);
    for (int i = 0; i < PARTS; i++)
        for (int f = 0; f < b->faces[i]; f++) {
            PortT3dFace s = b->mesh[i][f];
            for (int j = 0; j < 4; j++) for (int k = 0; k < 3; k++) s.c[j][k] = (u8)(44 + (s.c[j][k] * 3 >> 2));
            face(s.n, s.v, (const u8 (*)[2])s.uv, (const u8 (*)[3])s.c, s.clut, rot[i], pos[i], 1);
        }
}
/* Loads the birds' model. */
static int ready(const char *disc) { port_birds3d_path = disc; return load(&kinds[RED_BIRD]) > 0; }
#endif

/* Draws the frames that the website's model view needs. */
int main(int c, char **v)
{
    static unsigned short cluts[64][16];
    FILE *f;
    int a, b, k;
    float t, yaw;
    if (c < 9 || !(f = fopen(v[2], "rb")) || !fread(cluts, 32, 64, f) || !ready(v[1])) return 1;
    W = atoi(v[3]), H = atoi(v[4]), zoom = (float)atof(v[5]), cx = (float)atof(v[6]), cy = (float)atof(v[7]), tilt = (float)atof(v[8]) * 0.0174533f;
    size_t n = (size_t)W * SS * H * SS;
    unsigned char *out = malloc((size_t)W * H * 4);
    depth = malloc(n * sizeof *depth);
    big = malloc(n * 4);
    while (scanf("%d %d %f %f %d", &a, &b, &t, &yaw, &k) == 5) {
        for (size_t i = 0; i < n; i++) depth[i] = 1e9f;
        memset(big, 0, n * 4);
        draw(a, b, t, yaw * 0.0174533f, cluts[k]);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                int s[4] = { 0, 0, 0, 0 };
                for (int i = 0; i < SS * SS; i++) {
                    const unsigned char *q = big + 4 * ((size_t)(y * SS + i / SS) * W * SS + x * SS + i % SS);
                    if (q[3]) s[0] += q[0], s[1] += q[1], s[2] += q[2], s[3]++;
                }
                for (int i = 0; i < 3; i++) out[4 * (y * W + x) + i] = (unsigned char)(s[3] ? s[i] / s[3] : 0);
                out[4 * (y * W + x) + 3] = (unsigned char)(s[3] * 255 / (SS * SS));
            }
        fwrite(out, 4, (size_t)W * H, stdout);
    }
    return 0;
}
