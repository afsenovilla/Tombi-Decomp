// FUNC 8004258c 56 MAIN0
// MATCHING 8004258c 56
typedef struct { char p0[0x98]; short t; } TO;

/* Subtracts d from the object's timer without going below 0. */
void decreaseObjectTimer(TO *o, unsigned char d)
{
    if (o->t) {
        o->t -= d;
        if (o->t <= 0) o->t = 0;
    }
}
