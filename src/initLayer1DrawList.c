// FUNC 80017f50 48 MAIN0
// MATCHING 80017f50 48
extern char OBJECT_POOL[];
extern char *CAT2_OBJECT_LIST;
extern char *CAT2_OBJECT_LIST_SAVED;
extern short CAT2_OBJECT_COUNT_SAVED;
extern short CAT2_OBJECT_COUNT;

/* Empties the list of visible category 2 objects. */
void initLayer1DrawList(void)
{
    CAT2_OBJECT_LIST = OBJECT_POOL;
    CAT2_OBJECT_LIST_SAVED = OBJECT_POOL;
    CAT2_OBJECT_COUNT_SAVED = 0;
    CAT2_OBJECT_COUNT = 0;
}
