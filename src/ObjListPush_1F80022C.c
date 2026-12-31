// FUNC 80018da4 60 MAIN0
// MATCHING 80018da4 60
extern int *CAT7_OBJECT_LIST;
extern unsigned short CAT7_OBJECT_COUNT;

/* Adds an object to the list of visible category 7 objects. */
void ObjListPush_1F80022C(int a)
{
    *--CAT7_OBJECT_LIST = a;
    CAT7_OBJECT_COUNT++;
}
