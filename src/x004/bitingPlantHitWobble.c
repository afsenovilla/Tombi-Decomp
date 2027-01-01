// FUNC 80124ad8 116 X004
// MATCHING 80124ad8 116
typedef struct O { char p0[3]; unsigned char t; char p1[2]; unsigned char s; char p2[0x94 - 7]; struct O *next; } O;
extern void bitingPlantHitWobbleStep(O *);
extern void bitingPlantHitCopyParent(O *);

/* Runs the step where the biting plant shakes after a hit, on its three parts. */
void bitingPlantHitWobble(O *o)
{
    int i;
    O *p;
    if (o->t == 0) {
        bitingPlantHitWobbleStep(o);
        i = 1;
        p = o->next;
        for (i = 1; i < 3; i++) { bitingPlantHitCopyParent(p); p->s = o->s; p = p->next; }
    }
}
