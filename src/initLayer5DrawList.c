// FUNC 800180f8 48 MAIN0
// MATCHING 800180f8 48
extern char CAT5_OBJECT_LIST_BUF[];
extern char *CAT5_OBJECT_LIST;
extern char *CAT5_OBJECT_LIST_SAVED;
extern short CAT5_OBJECT_COUNT_SAVED;
extern short CAT5_OBJECT_COUNT;

/* Empties the list of visible category 5 objects. */
void initLayer5DrawList(void)
{
    CAT5_OBJECT_LIST = CAT5_OBJECT_LIST_BUF;
    CAT5_OBJECT_LIST_SAVED = CAT5_OBJECT_LIST_BUF;
    CAT5_OBJECT_COUNT_SAVED = 0;
    CAT5_OBJECT_COUNT = 0;
}
