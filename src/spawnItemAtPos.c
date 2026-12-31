// FUNC 8003e378 84 MAIN0
// MATCHING 8003e378 84
extern void ObjSpawn(int, int, int, int, int, int);

/* Spawns an item (layer 5 type 2) at a position with an initial velocity. */
void spawnItemAtPos(short a, short b, int c, short d, short e)
{
    ObjSpawn(2, a, b, c, d, e);
}
