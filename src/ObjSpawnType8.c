// FUNC 8003e4b0 60 MAIN0
// MATCHING 8003e4b0 60
extern void ObjSpawn(int, short, short, int, int, int);

/* Spawns a layer 5 object of type 8 without initial velocity. */
void ObjSpawnType8(short a, short b, int c)
{
    ObjSpawn(8, a, b, c, 0, 0);
}
