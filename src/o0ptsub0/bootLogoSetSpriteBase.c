// FUNC 800e8a14 24 O0PTSUB0
// MATCHING 800e8a14 24
extern char BOOT_LOGO_SPRITE_DATA[];
extern char *SEQ_DATA;

/* Sets the graphics of the logo shown at start-up. */
void bootLogoSetSpriteBase(void)
{
    SEQ_DATA = BOOT_LOGO_SPRITE_DATA;
}
