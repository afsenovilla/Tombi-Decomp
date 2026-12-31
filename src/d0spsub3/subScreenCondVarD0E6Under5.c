// FUNC 800ee9e0 16 D0SPSUB3
// MATCHING 800ee9e0 16
extern unsigned char D_8009D0E6;

/* Item condition: a counter of the save data is below 5. Its meaning is not certain. */
int subScreenCondVarD0E6Under5(void)
{
    return D_8009D0E6 < 5;
}
