// FUNC 8003c7c4 444 MAIN0
// MATCHING 8003c7c4 444
typedef struct {
    unsigned char kind;
    unsigned char a;
    unsigned char b;
    unsigned char id;
    unsigned char pad4;
    unsigned char flag;
} SpawnDesc;

extern int testSectionFlagBit(int);
extern void setSectionFlagBit(int);
extern void ObjSpawnType0(int, int, int);
extern void ObjSpawnType1(int, int, int);
extern void spawnItemAtPos(int, int, int, int, int);
extern void spawnItemDropAtPos(int, int, int, int, int);
extern void spawnItemBounce(int, int, int, int, int);
extern void ObjSpawnType5(int, int, int);
extern void FUN_80123e50(int, int, int, int);
extern void ObjSpawnType8(int, int, int);
extern void playSFX(int);

/* Spawns what a container or trigger holds (its descriptor chooses the kind) unless the section flag says
 * it was already taken. */
void applyItemEffect(SpawnDesc *d, int arg, short x, short y, int flag)
{
    if (testSectionFlagBit(d->id) == 0) {
        switch (d->kind) {
        case 0: ObjSpawnType0(d->a, d->b, arg); break;
        case 1: ObjSpawnType1(d->a, d->b, arg); break;
        case 2: spawnItemAtPos(d->a, d->b, arg, x, y); break;
        case 3: spawnItemDropAtPos(d->a, d->b, arg, x, y); break;
        case 4: spawnItemBounce(d->a, d->b, arg, x, y); break;
        case 5: ObjSpawnType5(d->a, d->b, arg); break;
        case 6: FUN_80123e50(arg, d->id, x, y); break;
        case 8: ObjSpawnType8(d->a, d->b, arg); break;
        }
        if (flag) setSectionFlagBit(d->id);
        if (d->flag == 0) playSFX(0x15);
    }
}
