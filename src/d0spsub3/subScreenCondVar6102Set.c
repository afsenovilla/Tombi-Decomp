// FUNC 800ee9f0 16 D0SPSUB3
// MATCHING 800ee9f0 16
extern unsigned char D_800A6102;

/* Item condition: the player is swimming under water (playerStepSwimUnderwater sets +0xCA). Only the Jewel of
 * Fire (item 0x62) uses it. */
int subScreenCondVar6102Set(void)
{
    return D_800A6102 != 0;
}
