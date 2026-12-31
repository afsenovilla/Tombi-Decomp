// FUNC 80126198 168 X000
// MATCHING 80126198 168
// VERSION SLPS_01144 x00 80124EE0 168
// VERSION SLPM_80165 x00 8011C338 168
// VERSION BETA_980203 x00 801299A8 168
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL x000 80126198 (playerContactCat2Type15.c): 228 -> 212.
extern short pushObjectOutOfObjectBoxA(void);
extern void spawnImpactEffect(int, int, int, int);

/* Contact of the player with a category 2 type 0x15 object: pushes them out, or they bite it from above. */
void playerContactCat2Type15(char *o, char *p)
{
    short r = pushObjectOutOfObjectBoxA();
    if (r != 0) {
        if (o[0xa6] & 2)
            o[0xa6] = o[0xa6] + 2;
        if (r == 1 && o[0xac] == r) {
            p[0] = 2;
            p[4] = 2;
            p[5] = 0;
            p[6] = 0;
            p[0x69] = 0;
            *(char **)(o + 0xd4) = p;
            o[0xac] = 2;
            spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
        }
    }
}
#elif defined(VERSION_SLPM_80165)
// Demo version of PAL x000 80126198 (playerContactCat2Type15.c): attached object at +0xd0 (PAL +0xe4).
extern short pushObjectOutOfObjectBoxA(void);
extern void spawnImpactEffect(int, int, int, int);

/* Contact of the player with a category 2 type 0x15 object: pushes them out, or they bite it from above. */
void playerContactCat2Type15(char *o, char *p)
{
    short r = pushObjectOutOfObjectBoxA();
    if (r != 0) {
        if (o[0xa6] & 2)
            o[0xa6] = o[0xa6] + 2;
        if (r == 1 && o[0xac] == r) {
            p[0] = 2;
            p[4] = 2;
            p[5] = 0;
            p[6] = 0;
            p[0x69] = 0;
            *(char **)(o + 0xd0) = p;
            o[0xac] = 2;
            spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
        }
    }
}
#elif defined(VERSION_BETA_980203)
// Beta version of PAL x000 80126198 (playerContactCat2Type15.c): PAL C of src/playerContactCat2Type15.c, edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
extern short pushObjectOutOfObjectBoxA(void);
extern void spawnImpactEffect(int, int, int, int);

/* Contact of the player with a category 2 type 0x15 object: pushes them out, or they bite it from above. */
void playerContactCat2Type15(char *o, char *p)
{
    short r = pushObjectOutOfObjectBoxA();
    if (r != 0) {
        if (o[0xa6] & 2)
            o[0xa6] = o[0xa6] + 2;
        if (r == 1 && o[0xac] == r) {
            p[0] = 2;
            p[4] = 2;
            p[5] = 0;
            p[6] = 0;
            p[0x69] = 0;
            *(char **)(o + 0xd8) = p;
            o[0xac] = 2;
            spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
        }
    }
}
#else
extern short pushObjectOutOfObjectBoxA(void);
extern void spawnImpactEffect(int, int, int, int);

/* Contact of the player with a category 2 type 0x15 object: pushes them out, or they bite it from above. */
void playerContactCat2Type15(char *o, char *p)
{
    short r = pushObjectOutOfObjectBoxA();
    if (r != 0) {
        if (o[0xa6] & 2)
            o[0xa6] = o[0xa6] + 2;
        if (r == 1 && o[0xac] == r) {
            p[0] = 2;
            p[4] = 2;
            p[5] = 0;
            p[6] = 0;
            p[0x69] = 0;
            *(char **)(o + 0xe4) = p;
            o[0xac] = 2;
            spawnImpactEffect(2, *(short *)(o + 0x12), *(short *)(o + 0x16), *(short *)(o + 0x1a));
        }
    }
}
#endif
