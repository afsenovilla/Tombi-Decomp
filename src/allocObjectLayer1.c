// FUNC 800182ac 128 MAIN0
// MATCHING 800182ac 128
extern short FREE_OBJECT_COUNT_LAYER1;
extern int **FREE_OBJECTS_LAYER1;
extern unsigned short SPAWN_AXIS_SWAP;

/* Takes an object from the layer 1 pool. Returns 0 when it is empty. */
int *allocObjectLayer1(void)
{
    int *o;
    short n = FREE_OBJECT_COUNT_LAYER1;
    if (n > 0) {
        FREE_OBJECT_COUNT_LAYER1 = n - 1;
        o = *FREE_OBJECTS_LAYER1++;
        if ((SPAWN_AXIS_SWAP & 1) == 0) {
            o[0x10] = (int)(o + 4);
            o[0x11] = (int)(o + 6);
        } else {
            o[0x11] = (int)(o + 4);
            o[0x10] = (int)(o + 6);
        }
        return o;
    }
    return 0;
}
