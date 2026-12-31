// FUNC 800745b8 20 MAIN0
// MATCHING 800745b8 20
extern short _svm_stereo_mono;

/* Psy-Q libsnd: selects mono output. */
void SsSetMono(void)
{
    _svm_stereo_mono = 1;
}
