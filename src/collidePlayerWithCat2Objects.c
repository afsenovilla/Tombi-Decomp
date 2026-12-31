// FUNC 80047484 1464 MAIN0
// MATCHING 80047484 1464
// VERSION SLPS_01144 slps01144 800525F0 1464
#if defined(VERSION_SLPS_01144)
// Japanese version of PAL main0 80047484 (collidePlayerWithCat2Objects.c): 228 -> 212.
#include "spad.h"
#include "gvars.h"
/* Debt: register asm("$20") on r (s3/s4 priority: hoisted const 2 has its live length doubled as a REG_EQUIV constant, so it loses to r).
   The two block-local `p` copies add block notes (luids) so the constant 2's lifetime passes loop.c's move threshold and it gets hoisted like in the game.
   Debt pass: tried `two` var with one/two sets, goto/do/for loops, r[i] indexing, orders; -dg: r 7 refs/267 vs const 2 7 refs/524 (doubled), needs ~3 more weighted refs on 2. */
#include "TOBJ.H"
#include "gamestate.h"
extern short LIST_COUNTER;
extern short playerPushOutOfObjectBox(TObj *, unsigned char *);
extern void playerTouchCat2Type0E(TObj *, unsigned char *);
extern void playerTouchCat2Type59(TObj *, unsigned char *);
extern void pushObjectOutOfObjectBoxA(TObj *, unsigned char *);
extern void func_8011C80C(TObj *, unsigned char *);
extern void func_8011C8C0(TObj *, unsigned char *);
extern void func_8011CA60(TObj *, unsigned char *);
extern void func_8011CC1C(TObj *, unsigned char *);
extern void func_8011CD6C(TObj *, unsigned char *);
extern void func_8011CE64(TObj *, unsigned char *);
extern void func_8011CF2C(TObj *, unsigned char *);
extern void func_8011D040(TObj *, unsigned char *);
extern void func_8011D138(TObj *, unsigned char *);
extern void func_8011DC34(TObj *, unsigned char *);
extern void func_8011DE58(TObj *, unsigned char *);
extern void func_8011E3B4(TObj *, unsigned char *);
extern void func_8011EFA4(TObj *, unsigned char *);
extern void func_8011F134(TObj *, unsigned char *);
extern void func_8011F508(TObj *, unsigned char *);
extern void func_8011F634(TObj *, unsigned char *);
extern void func_8011F6C8(TObj *, unsigned char *);
extern void func_8011F8CC(TObj *, unsigned char *);
extern void func_8011F9E0(TObj *, unsigned char *);
extern void func_8011FAD4(TObj *, unsigned char *);
extern void func_8011FC84(TObj *, unsigned char *);
extern void func_8011FD20(TObj *, unsigned char *);
extern void func_80120140(TObj *, unsigned char *);
extern void func_801203CC(TObj *, unsigned char *);
extern void func_801206F4(TObj *, unsigned char *);
extern void func_8012095C(TObj *, unsigned char *);
extern void func_80120C68(TObj *, unsigned char *);
extern void func_80120F34(TObj *, unsigned char *);
extern void func_80121180(TObj *, unsigned char *);
extern void func_801240A8(TObj *, unsigned char *);
extern void func_801242C0(TObj *, unsigned char *);
extern void func_80124348(TObj *, unsigned char *);
extern void func_801243D4(TObj *, unsigned char *);
extern void func_80124410(TObj *, unsigned char *);
extern void playerContactCat2Type07(TObj *, unsigned char *);
extern void func_801257F4(TObj *, unsigned char *);
extern void func_80125F30(TObj *, unsigned char *);
extern void func_80126010(TObj *, unsigned char *);
extern void func_801260F8(TObj *, unsigned char *);
extern void func_80126198(TObj *, unsigned char *);
extern void playerContactCat2Type06(TObj *, unsigned char *);
extern void func_801262F8(TObj *, unsigned char *);
extern void func_80126464(TObj *, unsigned char *);
extern void func_80126564(TObj *, unsigned char *);
extern void playerContactCat2Type09(TObj *, unsigned char *);
extern void func_8012687C(TObj *, unsigned char *);
extern void func_80126A70(TObj *, unsigned char *);
extern void func_80126BBC(TObj *, unsigned char *);

/* Tests the player against the category 2 objects (enemies, characters, things to grab) and runs the
 * contact handler of each type and area. */
void collidePlayerWithCat2Objects(TObj *o)
{
    register unsigned char **r asm("$20");
    unsigned char *q;
    short v;

    if (GVARS.playerLanded == 0) return;
    r = (*(unsigned char ***)&SPAD.p21c);
    LIST_COUNTER = SPAD.s246;
    while (LIST_COUNTER != 0) {
        q = *r;
        LIST_COUNTER = LIST_COUNTER - 1;
        r++;
        if (q[0] & 1) {
            switch (q[2]) {
            case 0:
                func_801262F8(o, q);
                break;
            case 1:
                func_80125F30(o, q);
                break;
            case 2:
                switch (GAME.selectedArea) {
                case 0: func_801257F4(o, q); break;
                case 1: func_801240A8(o, q); break;
                case 3: func_8011F8CC(o, q); break;
                case 4: func_8011EFA4(o, q); break;
                }
                break;
            case 4:
            case 0x1b:
                v = playerPushOutOfObjectBox(o, q);
                if (v != 0) {
                    if (*(unsigned char *)&o->wac == 1 && v == 1) {
                        q[0] = 2;
                        q[4] = 2;
                        q[5] = 1;
                        q[6] = 0;
                        q[0x69] = 0;
                        { TObj *p = o; *(unsigned char **)((char *)p + 0xd4) = q; }
                        { TObj *p = o; *(unsigned char *)&p->wac = 2; }
                    }
                    LIST_COUNTER = 0;
                }
                break;
            case 3:
            case 0x12:
                func_801260F8(o, q);
                break;
            case 6:
                playerContactCat2Type06(o, q);
                break;
            case 7:
                switch (GAME.selectedArea) {
                case 0: playerContactCat2Type07(o, q); break;
                case 4: func_8011F134(o, q); break;
                case 10: func_8012095C(o, q); break;
                }
                break;
            case 8:
                func_80126464(o, q);
                break;
            case 0x1f:
                if (GAME.selectedArea == 1) func_80124410(o, q);
                else func_8011DE58(o, q);
                break;
            case 9:
                playerContactCat2Type09(o, q);
                break;
            case 10:
                func_80120C68(o, q);
                break;
            case 0xb:
                func_8012687C(o, q);
                break;
            case 0xe:
                playerTouchCat2Type0E(o, q);
                break;
            case 0xf:
                func_80126A70(o, q);
                break;
            case 0x11:
                func_80126BBC(o, q);
                break;
            case 0x15:
                func_80126198(o, q);
                break;
            case 0x13:
                func_80126564(o, q);
                break;
            case 0x1a:
                func_801203CC(o, q);
                break;
            case 0x1c:
                func_80121180(o, q);
                break;
            case 0x17:
                func_80124348(o, q);
                break;
            case 0x16:
                func_801242C0(o, q);
                break;
            case 0x1d:
                func_8011FD20(o, q);
                break;
            case 0x1e:
                func_8011F6C8(o, q);
                break;
            case 0x21:
                func_80120F34(o, q);
                break;
            case 0x22:
                func_801243D4(o, q);
                break;
            case 0x28:
                func_80120140(o, q);
                break;
            case 0x29:
                func_8011F9E0(o, q);
                break;
            case 0x2b:
                func_80126010(o, q);
                break;
            case 0x24:
                func_8011FC84(o, q);
                break;
            case 0x37:
                func_8011FAD4(o, q);
                break;
            case 0x38:
                func_8011F634(o, q);
                break;
            case 0x39:
                func_8011F508(o, q);
                break;
            case 0x3a:
                func_801206F4(o, q);
                break;
            case 0x3b:
            case 0x3c:
            case 0x3d:
            case 0x3e:
            case 0x3f:
            case 0x40:
            case 0x41:
            case 0x42:
                func_8011D138(o, q);
                break;
            case 0x43:
                func_8011D040(o, q);
                break;
            case 0x46:
                func_8011C80C(o, q);
                break;
            case 0x47:
                func_8011CA60(o, q);
                break;
            case 0x48:
                func_8011CC1C(o, q);
                break;
            case 0x49:
                func_8011CD6C(o, q);
                break;
            case 0x4b:
                func_8011CE64(o, q);
                break;
            case 0x18:
            case 0x23:
            case 0x32:
            case 0x4e:
            case 0x55:
            case 0x58:
            case 0x59:
            case 0x5a:
                playerTouchCat2Type59(o, q);
                break;
            case 0x4f:
                func_8011CF2C(o, q);
                break;
            case 0x50:
                func_8011C8C0(o, q);
                break;
            case 0x53:
                func_8011E3B4(o, q);
                break;
            case 0x27:
                func_8011DC34(o, q);
                break;
            case 0x57:
                pushObjectOutOfObjectBoxA(o, q);
                break;
            }
        }
    }
}
#else
#include "spad.h"
#include "gvars.h"
/* Debt: register asm("$20") on r (s3/s4 priority: hoisted const 2 has its live length doubled as a REG_EQUIV constant, so it loses to r).
   The two block-local `p` copies add block notes (luids) so the constant 2's lifetime passes loop.c's move threshold and it gets hoisted like in the game.
   Debt pass: tried `two` var with one/two sets, goto/do/for loops, r[i] indexing, orders; -dg: r 7 refs/267 vs const 2 7 refs/524 (doubled), needs ~3 more weighted refs on 2. */
#include "TOBJ.H"
#include "gamestate.h"
extern short LIST_COUNTER;
extern short playerPushOutOfObjectBox(TObj *, unsigned char *);
extern void playerTouchCat2Type0E(TObj *, unsigned char *);
extern void playerTouchCat2Type59(TObj *, unsigned char *);
extern void pushObjectOutOfObjectBoxA(TObj *, unsigned char *);
extern void func_8011C80C(TObj *, unsigned char *);
extern void func_8011C8C0(TObj *, unsigned char *);
extern void func_8011CA60(TObj *, unsigned char *);
extern void func_8011CC1C(TObj *, unsigned char *);
extern void func_8011CD6C(TObj *, unsigned char *);
extern void func_8011CE64(TObj *, unsigned char *);
extern void func_8011CF2C(TObj *, unsigned char *);
extern void func_8011D040(TObj *, unsigned char *);
extern void func_8011D138(TObj *, unsigned char *);
extern void func_8011DC34(TObj *, unsigned char *);
extern void func_8011DE58(TObj *, unsigned char *);
extern void func_8011E3B4(TObj *, unsigned char *);
extern void func_8011EFA4(TObj *, unsigned char *);
extern void func_8011F134(TObj *, unsigned char *);
extern void func_8011F508(TObj *, unsigned char *);
extern void func_8011F634(TObj *, unsigned char *);
extern void func_8011F6C8(TObj *, unsigned char *);
extern void func_8011F8CC(TObj *, unsigned char *);
extern void a00L4Type18Active(TObj *, unsigned char *);
extern void func_8011FAD4(TObj *, unsigned char *);
extern void func_8011FC84(TObj *, unsigned char *);
extern void func_8011FD20(TObj *, unsigned char *);
extern void func_80120140(TObj *, unsigned char *);
extern void func_801203CC(TObj *, unsigned char *);
extern void func_801206F4(TObj *, unsigned char *);
extern void func_8012095C(TObj *, unsigned char *);
extern void func_80120C68(TObj *, unsigned char *);
extern void func_80120F34(TObj *, unsigned char *);
extern void func_80121180(TObj *, unsigned char *);
extern void func_801240A8(TObj *, unsigned char *);
extern void func_801242C0(TObj *, unsigned char *);
extern void func_80124348(TObj *, unsigned char *);
extern void func_801243D4(TObj *, unsigned char *);
extern void func_80124410(TObj *, unsigned char *);
extern void playerContactCat2Type07(TObj *, unsigned char *);
extern void komaPigContact(TObj *, unsigned char *);
extern void playerContactCat2Type01(TObj *, unsigned char *);
extern void playerContactCat2Type2B(TObj *, unsigned char *);
extern void playerContactCat2Type12(TObj *, unsigned char *);
extern void playerContactCat2Type15(TObj *, unsigned char *);
extern void playerContactCat2Type06(TObj *, unsigned char *);
extern void func_801262F8(TObj *, unsigned char *);
extern void playerContactCat2Type08(TObj *, unsigned char *);
extern void func_80126564(TObj *, unsigned char *);
extern void playerContactCat2Type09(TObj *, unsigned char *);
extern void func_8012687C(TObj *, unsigned char *);
extern void func_80126A70(TObj *, unsigned char *);
extern void func_80126BBC(TObj *, unsigned char *);

/* Tests the player against the category 2 objects (enemies, characters, things to grab) and runs the
 * contact handler of each type and area. */
void collidePlayerWithCat2Objects(TObj *o)
{
    register unsigned char **r asm("$20");
    unsigned char *q;
    short v;

    if (GVARS.playerLanded == 0) return;
    r = (*(unsigned char ***)&SPAD.p21c);
    LIST_COUNTER = SPAD.s246;
    while (LIST_COUNTER != 0) {
        q = *r;
        LIST_COUNTER = LIST_COUNTER - 1;
        r++;
        if (q[0] & 1) {
            switch (q[2]) {
            case 0:
                func_801262F8(o, q);
                break;
            case 1:
                playerContactCat2Type01(o, q);
                break;
            case 2:
                switch (GAME.selectedArea) {
                case 0: komaPigContact(o, q); break;
                case 1: func_801240A8(o, q); break;
                case 3: func_8011F8CC(o, q); break;
                case 4: func_8011EFA4(o, q); break;
                }
                break;
            case 4:
            case 0x1b:
                v = playerPushOutOfObjectBox(o, q);
                if (v != 0) {
                    if (*(unsigned char *)&o->wac == 1 && v == 1) {
                        q[0] = 2;
                        q[4] = 2;
                        q[5] = 1;
                        q[6] = 0;
                        q[0x69] = 0;
                        { TObj *p = o; *(unsigned char **)((char *)p + 0xe4) = q; }
                        { TObj *p = o; *(unsigned char *)&p->wac = 2; }
                    }
                    LIST_COUNTER = 0;
                }
                break;
            case 3:
            case 0x12:
                playerContactCat2Type12(o, q);
                break;
            case 6:
                playerContactCat2Type06(o, q);
                break;
            case 7:
                switch (GAME.selectedArea) {
                case 0: playerContactCat2Type07(o, q); break;
                case 4: func_8011F134(o, q); break;
                case 10: func_8012095C(o, q); break;
                }
                break;
            case 8:
                playerContactCat2Type08(o, q);
                break;
            case 0x1f:
                if (GAME.selectedArea == 1) func_80124410(o, q);
                else func_8011DE58(o, q);
                break;
            case 9:
                playerContactCat2Type09(o, q);
                break;
            case 10:
                func_80120C68(o, q);
                break;
            case 0xb:
                func_8012687C(o, q);
                break;
            case 0xe:
                playerTouchCat2Type0E(o, q);
                break;
            case 0xf:
                func_80126A70(o, q);
                break;
            case 0x11:
                func_80126BBC(o, q);
                break;
            case 0x15:
                playerContactCat2Type15(o, q);
                break;
            case 0x13:
                func_80126564(o, q);
                break;
            case 0x1a:
                func_801203CC(o, q);
                break;
            case 0x1c:
                func_80121180(o, q);
                break;
            case 0x17:
                func_80124348(o, q);
                break;
            case 0x16:
                func_801242C0(o, q);
                break;
            case 0x1d:
                func_8011FD20(o, q);
                break;
            case 0x1e:
                func_8011F6C8(o, q);
                break;
            case 0x21:
                func_80120F34(o, q);
                break;
            case 0x22:
                func_801243D4(o, q);
                break;
            case 0x28:
                func_80120140(o, q);
                break;
            case 0x29:
                a00L4Type18Active(o, q);
                break;
            case 0x2b:
                playerContactCat2Type2B(o, q);
                break;
            case 0x24:
                func_8011FC84(o, q);
                break;
            case 0x37:
                func_8011FAD4(o, q);
                break;
            case 0x38:
                func_8011F634(o, q);
                break;
            case 0x39:
                func_8011F508(o, q);
                break;
            case 0x3a:
                func_801206F4(o, q);
                break;
            case 0x3b:
            case 0x3c:
            case 0x3d:
            case 0x3e:
            case 0x3f:
            case 0x40:
            case 0x41:
            case 0x42:
                func_8011D138(o, q);
                break;
            case 0x43:
                func_8011D040(o, q);
                break;
            case 0x46:
                func_8011C80C(o, q);
                break;
            case 0x47:
                func_8011CA60(o, q);
                break;
            case 0x48:
                func_8011CC1C(o, q);
                break;
            case 0x49:
                func_8011CD6C(o, q);
                break;
            case 0x4b:
                func_8011CE64(o, q);
                break;
            case 0x18:
            case 0x23:
            case 0x32:
            case 0x4e:
            case 0x55:
            case 0x58:
            case 0x59:
            case 0x5a:
                playerTouchCat2Type59(o, q);
                break;
            case 0x4f:
                func_8011CF2C(o, q);
                break;
            case 0x50:
                func_8011C8C0(o, q);
                break;
            case 0x53:
                func_8011E3B4(o, q);
                break;
            case 0x27:
                func_8011DC34(o, q);
                break;
            case 0x57:
                pushObjectOutOfObjectBoxA(o, q);
                break;
            }
        }
    }
}
#endif
