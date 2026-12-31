// FUNC 80017f80 108 MAIN0
// MATCHING 80017f80 108
extern char CAT3_OBJECT_LIST_BUF[];
extern char *CAT3_OBJECT_LIST, *CAT3_OBJECT_LIST_SAVED;
extern short CAT3_OBJECT_COUNT_SAVED, CAT3_OBJECT_COUNT;
extern char LOAD_BUFFER[];
extern void initSpriteSlots(void);

/* Empties the list of visible category 3 objects, the message slots and the sprite cache. */
void initMainDrawList(void)
{
    int i = 7;
    int m = -1;
    int off = 0x3d4;
    CAT3_OBJECT_LIST = CAT3_OBJECT_LIST_BUF;
    CAT3_OBJECT_LIST_SAVED = CAT3_OBJECT_LIST_BUF;
    CAT3_OBJECT_COUNT_SAVED = 0;
    CAT3_OBJECT_COUNT = 0;
    do {
        *(short *)(LOAD_BUFFER + off) = m;
        i--;
        off -= 0x8c;
    } while (i >= 0);
    initSpriteSlots();
}
