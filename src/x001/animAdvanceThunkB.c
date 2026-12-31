// FUNC 80136b2c 32 X001
// MATCHING 80136b2c 32
extern void AnimAdvance(void);

/* Calls AnimAdvance (second copy). */
void animAdvanceThunkB(void)
{
    AnimAdvance();
}
