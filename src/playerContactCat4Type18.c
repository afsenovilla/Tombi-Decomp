// FUNC 80124f1c 32 X000
// MATCHING 80124f1c 32
extern void pushObjectOutOfObjectBoxA(void);

/* Contact of the player with a category 4 type 0x18 object: pushes them out. */
void playerContactCat4Type18(void)
{
    pushObjectOutOfObjectBoxA();
}
