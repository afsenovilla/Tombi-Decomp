// FUNC 80050ea4 484 MAIN0
// MATCHING 80050ea4 484
// VERSION SLPM_80165 slpm80165 800408B4 428
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80050EA4 (drawCategory1Objects.c): no kind 0xd, no visibility test.
typedef struct { char p0[1]; unsigned char vis; char p1[8]; unsigned char k; } O;
extern short DRAW_FROZEN, ONSCREEN_OBJECT_COUNT_SAVED, G244;
extern unsigned short ONSCREEN_OBJECT_COUNT;
extern O **ONSCREEN_OBJECT_LIST_SAVED, **ONSCREEN_OBJECT_LIST;
extern void drawWeaponObject(O *), drawObjectSpriteRotated(O *), drawObjectSprtTinted(O *), drawObjectModelRotated(O *);

/* Draws the visible category 1 objects (the player's weapons). While the picture is frozen it repeats the
 * last list. */
void drawCategory1Objects(void)
{
    int n;
    O **pp;
    O *o;
    if (DRAW_FROZEN != 0) {
        n = ONSCREEN_OBJECT_COUNT_SAVED;
        pp = ONSCREEN_OBJECT_LIST_SAVED;
        if (n != 0) {
            do {
                o = *pp++;
                n--;
                switch (o->k) {
                case 0: drawWeaponObject(o); break;
                case 2: drawObjectSpriteRotated(o); break;
                case 0x11: drawObjectModelRotated(o); break;
                }
            } while (n != 0);
        }
    } else {
        ONSCREEN_OBJECT_COUNT_SAVED = ONSCREEN_OBJECT_COUNT;
        ONSCREEN_OBJECT_LIST_SAVED = ONSCREEN_OBJECT_LIST;
        if (ONSCREEN_OBJECT_COUNT != 0) {
            do {
                o = *ONSCREEN_OBJECT_LIST++;
                ONSCREEN_OBJECT_COUNT = ONSCREEN_OBJECT_COUNT - 1;
                switch (o->k) {
                case 0: drawWeaponObject(o); break;
                case 2: drawObjectSpriteRotated(o); break;
                case 0x11: drawObjectModelRotated(o); break;
                }
            } while (G244 != 0);
        }
    }
}
#else
typedef struct { char p0[1]; unsigned char vis; char p1[8]; unsigned char k; } O;
extern short DRAW_FROZEN, ONSCREEN_OBJECT_COUNT_SAVED, G244;
extern unsigned short ONSCREEN_OBJECT_COUNT;
extern O **ONSCREEN_OBJECT_LIST_SAVED, **ONSCREEN_OBJECT_LIST;
extern void drawWeaponObject(O *), drawObjectSpriteRotated(O *), drawObjectSprtTinted(O *), drawObjectModelRotated(O *);

/* Draws the visible category 1 objects (the player's weapons). While the picture is frozen it repeats the
 * last list. */
void drawCategory1Objects(void)
{
    int n;
    O **pp;
    O *o;
    if (DRAW_FROZEN != 0) {
        n = ONSCREEN_OBJECT_COUNT_SAVED;
        pp = ONSCREEN_OBJECT_LIST_SAVED;
        if (n != 0) {
            do {
                o = *pp++;
                n--;
                switch (o->k) {
                case 0: drawWeaponObject(o); break;
                case 2: drawObjectSpriteRotated(o); break;
                case 0xd: drawObjectSprtTinted(o); break;
                case 0x11: drawObjectModelRotated(o); break;
                }
            } while (n != 0);
        }
    } else {
        ONSCREEN_OBJECT_COUNT_SAVED = ONSCREEN_OBJECT_COUNT;
        ONSCREEN_OBJECT_LIST_SAVED = ONSCREEN_OBJECT_LIST;
        if (ONSCREEN_OBJECT_COUNT != 0) {
            do {
                o = *ONSCREEN_OBJECT_LIST++;
                ONSCREEN_OBJECT_COUNT = ONSCREEN_OBJECT_COUNT - 1;
                if (o->vis != 0) {
                    switch (o->k) {
                    case 0: drawWeaponObject(o); break;
                    case 2: drawObjectSpriteRotated(o); break;
                    case 0xd: drawObjectSprtTinted(o); break;
                    case 0x11: drawObjectModelRotated(o); break;
                    }
                }
            } while (G244 != 0);
        }
    }
}
#endif
