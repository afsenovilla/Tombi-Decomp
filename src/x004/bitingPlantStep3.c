// FUNC 80124e14 116 X004
// MATCHING 80124e14 116
typedef struct O { char p0[3]; unsigned char t; char p1[2]; unsigned char s; char p2[0x94 - 7]; struct O *next; } O;
extern void bitingPlantBiteCarry(O *);
extern void bitingPlantBiteCarry(O *);

/* Runs the step where the biting plant bites the player, on its three parts. */
void bitingPlantStep3(O *o)
{
    int i;
    O *p;
    if (o->t == 0) {
        bitingPlantBiteCarry(o);
        i = 1;
        p = o->next;
        for (i = 1; i < 3; i++) { bitingPlantBiteCarry(p); p->s = o->s; p = p->next; }
    }
}
