// FUNC 80018980 56 MAIN0
// MATCHING 80018980 56
extern int **FREE_OBJECTS_UNLAYERED;
extern unsigned short FREE_OBJECT_COUNT_UNLAYERED;

/* Clears an unlayered object and returns it to its free list. */
void PoolFree_1F800210(int *p)
{
    p[0] = 0;
    p[1] = 0;
    FREE_OBJECT_COUNT_UNLAYERED++;
    *--FREE_OBJECTS_UNLAYERED = p;
}
