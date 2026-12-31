// FUNC 8006957c 44 MAIN0
// MATCHING 8006957c 44
// FLAGS -O1 -G0
extern int D[];
extern void LA(), LB();

/* Psy-Q libpad: fills in the interrupt handler structure used at each vertical blank. */
void _padSetVsyncParam(void)
{
    D[1] = (int)LA;
    D[2] = (int)LB;
    D[0] = 0;
    D[3] = 0;
}
