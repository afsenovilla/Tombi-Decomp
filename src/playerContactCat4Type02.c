// FUNC 80124f3c 104 X000
// MATCHING 80124f3c 104
// VERSION PCPX_96084 tomba 8006AC1C 104
// ASPSX.PCPX_96084 2.34
extern short pushObjectOutOfObjectBoxC(void);

/* Contact of the player with a category 4 type 2 object: pushes them out and stores the side of the push. */
void playerContactCat4Type02(int a, char *o)
{
    short s;
    short v;
    if (*(int *)(o + 0x94) == 0 && (s = pushObjectOutOfObjectBoxC(), 0 < s)) {
        if (s == 1)
            v = 2;
        else if (s == 3)
            v = 3;
        else
            return;
        *(short *)(o + 0x2e) = v;
    }
}
