// FUNC 80036f30 372 MAIN0
// MATCHING 80036f30 372
// VERSION SLPS_01144 slps01144 80037D64 300
#if defined(VERSION_SLPS_01144)
#include "TOBJ.H"
extern void weapon8to9Swing(TObj *);
extern void weapon8to9FollowTarget(TObj *);

/* Updates a grapple by its step: swinging, or hooked to an object. */
void func_80037D64(TObj *o)
{
    switch (o->step) {
    case 0:
        weapon8to9Swing(o);
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 1:
        weapon8to9Swing(o);
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 2:
        weapon8to9Swing(o);
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 3:
    case 4:
        weapon8to9FollowTarget(o);
        break;
    }
}
#else
#include "TOBJ.H"
extern void weapon8to9Swing(TObj *);
extern void weapon8to9FollowTarget(TObj *);

/* Updates a grapple by its step: swinging, or hooked to an object. */
void weapon8to9Update(TObj *o)
{
    switch (o->step) {
    case 0:
        weapon8to9Swing(o);
        if (o->state == 6 || o->state == 7)
            break;
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 1:
        weapon8to9Swing(o);
        if (o->state == 6 || o->state == 7)
            break;
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 2:
        weapon8to9Swing(o);
        if (o->state == 6 || o->state == 7)
            break;
        switch (o->animFrame) {
        case 0: case 1: case 2: case 3: o->d8c = 0; break;
        case 4: o->d8c = 0x20; break;
        case 5: o->d8c = 0xe0; break;
        case 6: o->d8c = 0x40; break;
        case 7: o->d8c = 0xc0; break;
        }
        break;
    case 3:
    case 4:
        weapon8to9FollowTarget(o);
        break;
    }
}
#endif
