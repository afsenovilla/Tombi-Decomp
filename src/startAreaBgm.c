// FUNC 8001eb64 32 MAIN0
// MATCHING 8001eb64 32
extern void openAreaBgm(int);

/* Opens and starts the music of the current area. */
void startAreaBgm(void)
{
#if defined(VERSION_PCPX_96084) /* PrePre 8 passes 1 */
    openAreaBgm(1);
#else
    openAreaBgm(-1);
#endif
}
