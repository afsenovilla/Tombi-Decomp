// FUNC 80018d2c 60 MAIN0
// MATCHING 80018d2c 60
extern int *CAT8_OBJECT_LIST;
extern unsigned short CAT8_OBJECT_COUNT;

/* Adds an object to the list of visible category 8 objects. */
void ObjListPush_1F800230(int o)
{
    CAT8_OBJECT_LIST -= 1;
    CAT8_OBJECT_LIST[0] = o;
    CAT8_OBJECT_COUNT = CAT8_OBJECT_COUNT + 1;
}
