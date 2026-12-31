// FUNC 800f6f38 292 X014
// MATCHING 800f6f38 292
#include "TOBJ.H"
extern unsigned char *PLAYER_EXT;
extern int MulCosDup(int, int);
extern int MulNegSin(int, int);

/* Places the player on the circle of the swing. */
void playerSwingPlaceOnCircle(TObj *o, int p)
{
    int s;
    int ang;
    short r;
    if (o->animFrame & 1) {
        ang = 0x1bf; ang -= p;
        s = MulCosDup(ang & 0xff, PLAYER_EXT[1]);
        o->h->p.whole = s + (o->wb8 + o->d30);
        s = MulNegSin(ang & 0xff, PLAYER_EXT[1]);
        o->d84 = 0;
        o->d8c = 0x100 - (unsigned char)p;
        r = s + (o->wba + o->d34);
    } else {
        ang = p + 0xc0;
        s = MulCosDup(ang & 0xff, PLAYER_EXT[1]);
        o->h->p.whole = s + (o->wb8 + o->d30);
        s = MulNegSin(ang & 0xff, PLAYER_EXT[1]);
        o->d84 = 0;
        o->d8c = (unsigned char)p;
        r = s + (o->wba + o->d34);
    }
    o->y.p.whole = r;
}
