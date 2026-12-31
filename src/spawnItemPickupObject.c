// FUNC 8002b8cc 84 MAIN0
// MATCHING 8002b8cc 84
extern int DAT_8009c954;
extern char *ObjAlloc(void);

/* Spawns the item icon shown over the player when they obtain something, unless one is already on screen. */
void spawnItemPickupObject(char v)
{
    char *p;
    if (DAT_8009c954 == 0) {
        p = ObjAlloc();
        if (p != 0) {
            p[0] = 1;
            p[2] = 0xd;
            p[0xc] = v;
        }
    }
}
