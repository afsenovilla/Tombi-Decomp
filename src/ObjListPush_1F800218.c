// FUNC 80018c2c 60 MAIN0
// MATCHING 80018c2c 60
extern int **ONSCREEN_OBJECT_LIST;
extern unsigned short ONSCREEN_OBJECT_COUNT;

/* Adds an object to the list of visible category 1 objects. */
void ObjListPush_1F800218(int *p)
{
    *--ONSCREEN_OBJECT_LIST = p;
    ONSCREEN_OBJECT_COUNT++;
}
