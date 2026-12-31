// FUNC 800f369c 68 X006
// MATCHING 800f369c 68
#include "TOBJ.H"

/* Starts the player's recoil in the air, with the lean of the side they face (second version). */
void playerEnterRecoilB(TObj *o)
{
    int v = 0x10;
    o->timer = 10;
    o->d84 = 0;
    if (o->animFrame & 1)
        v = 0xf0;
    *(unsigned char *)&o->wac = 1;
    o->b9c = 2;
    o->d88 = v;
    o->d8c = 0;
    o->state = 3;
}
