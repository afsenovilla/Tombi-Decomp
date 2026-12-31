// FUNC 801174b0 1828 X001
// MATCHING 801174b0 1828
#include "camera.h"
#include "spad.h"
#include "gamestate.h"
typedef struct { char p[3]; unsigned char n; int e[1]; } Q;

extern int getScrollOffsetX(void);

/* Chooses the pieces of scenery of areas 1 and 7 to draw, by the section and the camera position. */
void selectArea1VisibleModels(Q *q, unsigned char *base)
{
    short lo, hi, a, b, i, t;
    int cnt = base[0];
    int *off = (int *)(base + 4);

    switch (GAME.selectedSection) {
    case 0:
        if (GAME.disableSelectMenu) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + 0x50) / 80;
            hi = lo + 8;
        } else if (CAMERA_SCROLL.rotY == 0) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + 0x78) / 80;
            hi = lo + 9;
        } else {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + getScrollOffsetX() - 0x28) / 80;
            hi = lo + 0xc;
        }
        break;
    case 1:
        if (GAME.disableSelectMenu) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x50) / 80;
            hi = lo + 8;
        } else if (CAMERA_SCROLL.rotY == 0) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + 0x64) / 80;
            hi = lo + 9;
        } else {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + getScrollOffsetX() + 0x64) / 80;
            hi = lo + 0xa;
        }
        break;
    case 2:
        if (CAMERA_SCROLL.rotY == 0) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x78) / 80;
            hi = lo + 0x11;
            if (lo < 0) lo = 0;
            if (hi >= 0x21) hi = 0x20;
            t = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x50) / 80;
            a = t + 0x21;
            b = t + 0x2c;
            if (a < 0x21) a = 0x21;
            if (b >= 0x3f) b = 0x3e;
            for (i = a; i <= b; i++) {
                q->e[q->n] = (int)base + off[i];
                q->n++;
            }
        } else {
            short *px = &(*(short*)((char*)&SPAD.i174 + 2));
            { int u = getScrollOffsetX() - 0x118;
            lo = (*px + u) / 80; }
            hi = lo + 0x12;
            if (lo < 0) lo = 0;
            if (hi >= 0x21) hi = 0x20;
            t = (*px + getScrollOffsetX() - 0xa0) / 80;
            a = t + 0x21;
            b = t + 0x2f;
            if (a < 0x21) a = 0x21;
            if (b >= 0x3f) b = 0x3e;
            for (i = a; i <= b; i++) {
                q->e[q->n] = (int)base + off[i];
                q->n++;
            }
        }
        if ((*(short*)&SPAD.s17a) + SPAD.se6 < -0x59) {
            if (CAMERA_SCROLL.rotX >= 0) break;
            if ((*(short*)&SPAD.s17a) < -0x77) break;
        }
        t = ((*(short*)((char*)&SPAD.i174 + 2)) - 0xdc) / 80;
        a = t + 0x3f;
        b = t + 0x46;
        if (a < 0x3f) a = 0x3f;
        if (b >= cnt) b = cnt - 1;
        for (i = a; i <= b; i++) {
            q->e[q->n] = (int)base + off[i];
            q->n++;
        }
        break;
    case 3:
        if (GAME.disableSelectMenu) {
            lo = (*(short*)((char*)&SPAD.i174 + 2)) / 80;
            hi = lo + 9;
        } else if (CAMERA_SCROLL.rotY == 0) {
            lo = (*(short*)((char*)&SPAD.i174 + 2)) / 80;
            hi = lo + 9;
        } else {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + getScrollOffsetX()) / 80;
            hi = lo + 9;
        }
        break;
    case 4:
        if (GAME.disableSelectMenu) {
            if ((*(short*)((char*)&SPAD.i168 + 2)) >= 0xf3d) {
                lo = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x5dc) / 80;
                hi = lo + 8;
            } else {
                hi = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x384) / 80;
                lo = hi - 0x12;
            }
        } else if (CAMERA_SCROLL.rotY == 0) {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) - 0x636) / 80;
            hi = lo + 9;
        } else {
            lo = ((*(short*)((char*)&SPAD.i174 + 2)) + getScrollOffsetX() - 0x65e) / 80;
            hi = lo + 0xa;
        }
        break;
    }
    if (lo < 0) lo = 0;
    if (hi >= cnt) hi = cnt - 1;
    for (i = lo; i <= hi; i++) {
        q->e[q->n] = (int)base + off[i];
        q->n++;
    }
}
