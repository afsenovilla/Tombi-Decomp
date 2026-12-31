// FUNC 8011fe08 48 X003
// MATCHING 8011fe08 48
extern void pushObjectOutOfObjectBoxE();

/* Contact of the player with a category 4 type 4 object: pushes them out unless it has a linked object. */
void playerContactCat4Type04(int a, char *p)
{
    if (*(int *)(p + 0x94) == 0)
        pushObjectOutOfObjectBoxE();
}
