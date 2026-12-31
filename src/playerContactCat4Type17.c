// FUNC 80124efc 32 X000
// MATCHING 80124efc 32
extern void pushObjectOutOfObjectBoxA(void);

/* Contact of the player with a category 4 type 0x17 object: pushes them out. */
void playerContactCat4Type17(void)
{
    pushObjectOutOfObjectBoxA();
}
