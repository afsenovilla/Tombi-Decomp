// FUNC 8003e378 84 MAIN0
// MATCHING 8003e378 84
extern void FUN_8003e4ec(int, int, int, int, int, int); /* ObjSpawn */

/* Spawns an item (layer 5 type 2) at a position with an initial velocity. */
void spawnItemAtPos(short a, short b, int c, short d, short e)
{
    FUN_8003e4ec(2, a, b, c, d, e);
}
