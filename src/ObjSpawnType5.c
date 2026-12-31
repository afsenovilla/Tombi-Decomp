// FUNC 8003e474 60 MAIN0
// MATCHING 8003e474 60
extern void ObjSpawn(int, int, int, int, int, int);

/* Spawns a layer 5 object of type 5 (the one that flies to the player). */
void ObjSpawnType5(short x, short y, int z)
{
    ObjSpawn(5, x, y, z, 0, 0);
}
