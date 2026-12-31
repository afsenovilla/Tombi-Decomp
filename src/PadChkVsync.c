// FUNC 80068fa4 32 MAIN0
// MATCHING 80068fa4 32
extern void _padChkVsync(void);

/* Psy-Q libpad: returns and clears the "vertical blank seen" flag. */
void PadChkVsync(void)
{
    _padChkVsync();
}
