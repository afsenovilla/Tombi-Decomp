// FUNC 800745cc 16 MAIN0
// MATCHING 800745cc 16
extern short _svm_stereo_mono;

/* Psy-Q libsnd: selects stereo output. */
void SsSetStereo(void)
{
    _svm_stereo_mono = 0;
}
