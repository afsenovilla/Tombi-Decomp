// FUNC 8003e33c 60 MAIN0
// MATCHING 8003e33c 60
extern void FUN_8003e4ec(int, int, int, int, int, int); /* ObjSpawn */

/* Spawns a layer 5 object of type 1 without initial velocity. */
void ObjSpawnType1(short a, short b, int c)
{
FUN_8003e4ec(1, a, b, c, 0, 0);
}
