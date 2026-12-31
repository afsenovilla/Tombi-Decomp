// FUNC 80017fec 48 MAIN0
// MATCHING 80017fec 48
extern char CAT4_OBJECT_LIST_BUF[];
extern char *CAT4_OBJECT_LIST;
extern char *CAT4_OBJECT_LIST_SAVED;
extern short CAT4_OBJECT_COUNT_SAVED;
extern short CAT4_OBJECT_COUNT;

/* Empties the list of visible category 4 objects. */
void initLayer4DrawList(void)
{
    CAT4_OBJECT_LIST = CAT4_OBJECT_LIST_BUF;
    CAT4_OBJECT_LIST_SAVED = CAT4_OBJECT_LIST_BUF;
    CAT4_OBJECT_COUNT_SAVED = 0;
    CAT4_OBJECT_COUNT = 0;
}
