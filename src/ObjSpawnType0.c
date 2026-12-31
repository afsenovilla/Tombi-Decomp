// FUNC 8003e300 60 MAIN0
// MATCHING 8003e300 60
extern void ObjSpawn();

/* Spawns a layer 5 object of type 0 without initial velocity. */
void ObjSpawnType0(short a, short b, int c)
{
    ObjSpawn(0, a, b, c, 0, 0);
}
