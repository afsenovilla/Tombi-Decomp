// FUNC 80120140 420 X003
// MATCHING 80120140 420
// VERSION SLPS_01144 x03 8011E5F0 420
#if defined(VERSION_SLPS_01144)
#define U8(p, o) (*(unsigned char *)((p) + (o)))
#define U16(p, o) (*(unsigned short *)((p) + (o)))
#define S16(p, o) (*(short *)((p) + (o)))
#define PTR(p, o) (*(unsigned char **)((p) + (o)))
extern short objectBoxOverlapSideFacing(unsigned char *, unsigned char *);
extern void decreaseObjectTimer(unsigned char *, int);
extern void spawnImpactEffect(int, int, int, int);

/* Contact of the player with the spiky lizard: hurts, or lets the player land on it when it is on its
 * back. */
void func_8011E5F0(unsigned char *a, unsigned char *b)
{
    short r = objectBoxOverlapSideFacing(a, b);
    if (r == -1)
        return;
    switch (U8(a, 0xac)) {
    case 1:
        if (r < 3) {
            b[0] = 4;
            b[4] = 2;
            b[5] = 1;
            b[6] = 0;
            b[0x69] = 0;
            if (b[3]) U16(b, 0x7a) = U16(b, 0x2e);
            U16(b, 0x2e) = U16(a, 0x2e) & 1;
            PTR(a, 0xd4) = b;
            U8(a, 0xac) = 2;
            spawnImpactEffect(2, S16(a, 0x12), S16(a, 0x16), S16(a, 0x1a));
            break;
        }
    case 0:
    case 3:
        if ((b[0] & 2) == 0) {
            if ((a[0] & 2) == 0) {
                int ah, bh;
                a[0] = 2;
                bh = S16(PTR(b, 0x40), 2);
                ah = S16(PTR(a, 0x40), 2);
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
                U16(a, 0x2e) = ah < bh;
                decreaseObjectTimer(a, 1);
            }
        }
        break;
    case 2:
        if (b[0] != 3) {
            int ah, bh;
            ah = S16(PTR(a, 0x40), 2);
            bh = S16(PTR(b, 0x40), 2);
            b[0] = 3;
            b[4] = 2;
            b[5] = 0;
            b[6] = 0;
            b[0x69] = 0;
            U16(b, 0x7a) = bh < ah;
        }
        break;
    }
}
#else
#define U8(p, o) (*(unsigned char *)((p) + (o)))
#define U16(p, o) (*(unsigned short *)((p) + (o)))
#define S16(p, o) (*(short *)((p) + (o)))
#define PTR(p, o) (*(unsigned char **)((p) + (o)))
extern short objectBoxOverlapSideFacing(unsigned char *, unsigned char *);
extern void decreaseObjectTimer(unsigned char *, int);
extern void spawnImpactEffect(int, int, int, int);
extern unsigned char DEBUG_INVINCIBLE;

/* Contact of the player with the spiky lizard: hurts, or lets the player land on it when it is on its
 * back. */
void spikyLizardContact(unsigned char *a, unsigned char *b)
{
    short r = objectBoxOverlapSideFacing(a, b);
    if (r == -1)
        return;
    if (U16(b, 0xb4) == 0)
        goto common;
    switch (U8(a, 0xac)) {
    case 1:
        if (r == 2) {
            b[0] = 2;
            b[4] = 2;
            b[5] = 1;
            b[6] = 0;
            U16(b, 0x2e) = U16(a, 0x2e) & 1;
            PTR(a, 0xe4) = b;
            U8(a, 0xac) = 2;
            spawnImpactEffect(2, S16(a, 0x12), S16(a, 0x16), S16(a, 0x1a));
            break;
        }
    case 0:
    case 3:
    common:
        if ((b[0] & 2) == 0) {
            if (DEBUG_INVINCIBLE == 0 && (a[0] & 2) == 0) {
                int ah, bh;
                a[0] = 2;
                bh = S16(PTR(b, 0x40), 2);
                ah = S16(PTR(a, 0x40), 2);
                a[4] = 2;
                a[5] = 0;
                a[6] = 0;
                U16(a, 0x2e) = ah < bh;
                decreaseObjectTimer(a, 1);
            }
        }
        break;
    case 2:
        if (b[0] != 3) {
            int ah, bh;
            b[0] = 3;
            ah = S16(PTR(a, 0x40), 2);
            bh = S16(PTR(b, 0x40), 2);
            b[4] = 2;
            b[5] = 0;
            b[6] = 0;
            U16(b, 0x7a) = bh < ah;
        }
        break;
    }
}
#endif
