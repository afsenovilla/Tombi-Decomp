// FUNC 800f18d0 16 D0SPSUB
// MATCHING 800f18d0 16
extern unsigned char D_800A6102;

/* Item condition: a variable of the player is not 0. Its meaning is not certain. */
int subScreenCondVar6102Set(void)
{
    return D_800A6102 != 0;
}
