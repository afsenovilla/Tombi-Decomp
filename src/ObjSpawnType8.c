// FUNC 8003e4b0 60 MAIN0
// MATCHING 8003e4b0 60
extern void FUN_8003e4ec(int, short, short, int, int, int); /* ObjSpawn */

/* Spawns a layer 5 object of type 8 without initial velocity. */
void ObjSpawnType8(short a, short b, int c)
{
    FUN_8003e4ec(8, a, b, c, 0, 0);
}
