// FUNC 80124e00 20 X004
// MATCHING 80124e00 20
/* Copies the angle of the parent object. */
void copyParentB8cToD8c(char *p)
{
    *(unsigned *)(p + 0x8c) = *(unsigned char *)(*(char **)(p + 0x90) + 0x8c);
}
