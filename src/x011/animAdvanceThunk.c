// FUNC 8011379c 32 X011
// MATCHING 8011379c 32
extern void AnimAdvance(void);

/* Calls AnimAdvance. */
void animAdvanceThunk(void)
{
    AnimAdvance();
}
