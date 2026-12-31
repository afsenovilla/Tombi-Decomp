// FUNC 800ee920 40 X008
// MATCHING 800ee920 40
typedef struct { char p[0x14]; int y; char q[0xad-0x18]; unsigned char f; } O;

/* Moves the player 0x7C units down unless they are in the air. */
void playerShiftDown7C(O *o)
{
    if (o->f == 0) o->y += 0x7c000;
}
