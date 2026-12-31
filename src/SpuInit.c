// FUNC 80074b6c 32 MAIN0
// MATCHING 80074b6c 32
extern void _SpuInit(int);

/* Psy-Q libspu: initialises the sound processor and clears its state. */
void SpuInit(void)
{
    _SpuInit(0);
}
