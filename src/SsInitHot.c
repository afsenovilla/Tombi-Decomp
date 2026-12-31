// FUNC 8006c544 48 MAIN0
// MATCHING 8006c544 48
extern void FUN_800683cc(void); /* ResetCallback */
extern void SpuInit(void);
extern void FUN_8006c45c(void); /* _SsInit */

/* Psy-Q libsnd: initialises the sound system without clearing the sound memory. */
void SsInitHot(void)
{
    FUN_800683cc();
    SpuInit();
    FUN_8006c45c();
}
