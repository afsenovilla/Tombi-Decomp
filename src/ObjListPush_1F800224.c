// FUNC 80018cf0 60 MAIN0
// MATCHING 80018cf0 60
#if defined(VERSION_PCPX_96084) /* PrePre 8 scratchpad layout */
#define CAT4_OBJECT_LIST D_1F80030C
#define CAT4_OBJECT_COUNT D_1F8002D8
#endif
extern int *CAT4_OBJECT_LIST;
extern unsigned short CAT4_OBJECT_COUNT;

/* Adds an object to the list of visible category 4 objects. */
void ObjListPush_1F800224(int v)
{
    int *p = CAT4_OBJECT_LIST - 1;
    CAT4_OBJECT_LIST = p;
    *p = v;
    CAT4_OBJECT_COUNT = CAT4_OBJECT_COUNT + 1;
}
