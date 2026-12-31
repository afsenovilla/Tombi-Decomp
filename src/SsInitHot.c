// FUNC 8006c544 48 MAIN0
// MATCHING 8006c544 48
extern void ResetCallback(void);
extern void SpuInit(void);
extern void _SsInit(void);

/* Psy-Q libsnd: initialises the sound system without clearing the sound memory. */
void SsInitHot(void)
{
    ResetCallback();
    SpuInit();
    _SsInit();
}
