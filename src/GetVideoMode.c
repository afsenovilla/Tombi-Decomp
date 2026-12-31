// FUNC 80068f94 16 MAIN0
// MATCHING 80068f94 16
extern int VIDEO_MODE;

/* Returns the video mode stored by SetVideoMode (NTSC or PAL). */
int GetVideoMode(void)
{
    return VIDEO_MODE;
}
