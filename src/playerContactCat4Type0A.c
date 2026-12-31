// FUNC 80124fd4 32 X000
// MATCHING 80124fd4 32
extern void pushObjectOutOfObjectBoxC(void);

/* Contact of the player with a category 4 type 0xA object: pushes them out. */
void playerContactCat4Type0A(void)
{
    pushObjectOutOfObjectBoxC();
}
