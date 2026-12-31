// FUNC 80126010 232 X000
// MATCHING 80126010 232
// VERSION SLPS_01144 x00 80124D58 232
// VERSION SLPM_80165 x00 8011C19C 252
// VERSION BETA_980203 x00 80129820 232
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 80126010 (playerContactCat2Type2B.c): 228 -> 212.
extern short objectBoxOverlapSide(void);

/* Contact of the player with a category 2 type 0x2B object: they bite it from above, or it makes them
 * fall. */
void playerContactCat2Type2B(unsigned char *o, unsigned char *s)
{
    short r;
    r = objectBoxOverlapSide();
    if (r != -1) {
        if (r == 3 && o[0xac] == 1) {
            s[0] = 2;
            s[4] = 2;
            s[5] = 0;
            s[6] = 0;
            s[0x69] = 0;
            *(unsigned char **)(o + 0xd4) = s;
            o[0xac] = 2;
        } else if ((s[0] & 2) == 0 && (o[0] & 2) == 0 && o[0x9c] == 0 && r < 2) {
            o[0] = 2;
            o[4] = 1;
            *(short *)(o + 0x2e) = r;
            o[5] = 0x35;
            o[6] = 0;
        }
    }
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80126010 (playerContactCat2Type2B.c): attached object at +0xd0 (PAL +0xe4); the grab also needs
// scratchpad byte 0x1F8001A4 clear.
extern short objectBoxOverlapSide(void);
extern unsigned char DEBUG_INVINCIBLE;

/* Contact of the player with a category 2 type 0x2B object: they bite it from above, or it makes them
 * fall. */
void playerContactCat2Type2B(unsigned char *o, unsigned char *s)
{
    short r;
    r = objectBoxOverlapSide();
    if (r != -1) {
        if (r == 3 && o[0xac] == 1) {
            s[0] = 2;
            s[4] = 2;
            s[5] = 0;
            s[6] = 0;
            s[0x69] = 0;
            *(unsigned char **)(o + 0xd0) = s;
            o[0xac] = 2;
        } else if (DEBUG_INVINCIBLE == 0 && (s[0] & 2) == 0 && (o[0] & 2) == 0 && o[0x9c] == 0 && r < 2) {
            o[0] = 2;
            o[4] = 1;
            *(short *)(o + 0x2e) = r;
            o[5] = 0x35;
            o[6] = 0;
        }
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80126010 (playerContactCat2Type2B.c): PAL C of src/playerContactCat2Type2B.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
extern short objectBoxOverlapSide(void);

/* Contact of the player with a category 2 type 0x2B object: they bite it from above, or it makes them
 * fall. */
void playerContactCat2Type2B(unsigned char *o, unsigned char *s)
{
    short r;
    r = objectBoxOverlapSide();
    if (r != -1) {
        if (r == 3 && o[0xac] == 1) {
            s[0] = 2;
            s[4] = 2;
            s[5] = 0;
            s[6] = 0;
            s[0x69] = 0;
            *(unsigned char **)(o + 0xd8) = s;
            o[0xac] = 2;
        } else if ((s[0] & 2) == 0 && (o[0] & 2) == 0 && o[0x9c] == 0 && r < 2) {
            o[0] = 2;
            o[4] = 1;
            *(short *)(o + 0x2e) = r;
            o[5] = 0x35;
            o[6] = 0;
        }
    }
}
#else
extern short objectBoxOverlapSide(void);

/* Contact of the player with a category 2 type 0x2B object: they bite it from above, or it makes them
 * fall. */
void playerContactCat2Type2B(unsigned char *o, unsigned char *s)
{
    short r;
    r = objectBoxOverlapSide();
    if (r != -1) {
        if (r == 3 && o[0xac] == 1) {
            s[0] = 2;
            s[4] = 2;
            s[5] = 0;
            s[6] = 0;
            s[0x69] = 0;
            *(unsigned char **)(o + 0xe4) = s;
            o[0xac] = 2;
        } else if ((s[0] & 2) == 0 && (o[0] & 2) == 0 && o[0x9c] == 0 && r < 2) {
            o[0] = 2;
            o[4] = 1;
            *(short *)(o + 0x2e) = r;
            o[5] = 0x35;
            o[6] = 0;
        }
    }
}
#endif
