/* Icons for the Tomba items that have no item-menu icon (tomba_ap_sprites.c):
 * 12x12, drawn at 24x24 like the menu icons. Each character is a palette
 * entry of the icon's own palette ('.' transparent). (The game's own pickup
 * art is loaded per area, so it can't be borrowed for these.) */
#define BGR(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10)))

typedef struct FillerIcon {
    uint8_t id;
    const char* chars;          /* palette characters, index 1.. in order */
    uint16_t clut[8];           /* colours for those characters */
    const char* rows[12];
} FillerIcon;

static const FillerIcon kFillerIcons[] = {
    /* 1Up: a pink "1UP" badge */
    { 0xFE, "kPW", { BGR(8, 2, 6), BGR(30, 10, 20), BGR(31, 31, 31) },
      { "............",
        ".kkkkkkkkkk.",
        "kPPPPPPPPPPk",
        "kWWPWPWPWWWk",
        "kPWPWPWPWPWk",
        "kPWPWPWPWWWk",
        "kPWPWPWPWPPk",
        "kPWPWWWPWPPk",
        "kPPPPPPPPPPk",
        ".kkkkkkkkkk.",
        "............",
        "............" } },
    /* Max Vitality +1: a red heart with a plus */
    { 0xFF, "kRrWY", { BGR(3, 1, 1), BGR(28, 4, 4), BGR(18, 2, 2), BGR(31, 31, 31), BGR(31, 27, 6) },
      { "............",
        "..kkk..kkk..",
        ".kRRRkkRRRk.",
        "kRWRRRRRRRrk",
        "kRWRRYYRRRrk",
        "kRRRRYYRRRrk",
        "kRRYYYYYYRrk",
        ".kRYYYYYYrk.",
        "..kRRYYRrk..",
        "...kRYYrk...",
        "....krrk....",
        ".....kk....." } },
    /* Heal: a red heart */
    { 0xFB, "kRrW", { BGR(3, 1, 1), BGR(28, 4, 4), BGR(18, 2, 2), BGR(31, 31, 31) },
      { "............",
        "..kkk..kkk..",
        ".kRRRkkRRRk.",
        "kRWRRRRRRRrk",
        "kRWRRRRRRRrk",
        "kRRRRRRRRRrk",
        "kRRRRRRRRRrk",
        ".kRRRRRRRrk.",
        "..kRRRRRrk..",
        "...kRRRrk...",
        "....krrk....",
        ".....kk....." } },
    /* Apple */
    { 0xFD, "kRrWgb", { BGR(3, 1, 1), BGR(28, 4, 4), BGR(18, 2, 2), BGR(31, 31, 31), BGR(6, 24, 6), BGR(14, 8, 3) },
      { "......gg....",
        ".....ggg....",
        "....b.g.....",
        "..kkkbkkk...",
        ".kRRRkRRRk..",
        "kRWRRRRRRrk.",
        "kRWRRRRRRrk.",
        "kRRRRRRRRrk.",
        "kRRRRRRRRrk.",
        ".kRRRRRRrk..",
        "..kRRkRrk...",
        "...kk.kk...." } },
    /* AP Crystal */
    { 0xFC, "kWCB", { BGR(1, 3, 8), BGR(31, 31, 31), BGR(8, 26, 31), BGR(4, 12, 26) },
      { ".....kk.....",
        "....kWCk....",
        "...kWCCCk...",
        "..kWCCCCBk..",
        ".kWCCCCCBBk.",
        "kCCCCCCCBBBk",
        "kBBCCCCCBBBk",
        ".kBBCCCBBBk.",
        "..kBBCCBBk..",
        "...kBBBBk...",
        "....kBBk....",
        ".....kk....." } },
    /* Cry / Laugh: a face */
    { 0xFA, "kYy", { BGR(6, 4, 1), BGR(31, 27, 6), BGR(26, 18, 3) },
      { "...kkkkkk...",
        "..kYYYYYYk..",
        ".kYYYYYYYYk.",
        "kYYkYYYYkYyk",
        "kYYkYYYYkYyk",
        "kYYYYYYYYYyk",
        "kYkYYYYYYkyk",
        "kYYkYYYYkYyk",
        ".kYYkkkkYyk.",
        "..kYYYYYyk..",
        "...kkkkkk...",
        "............" } },
};

/* 24x24 pixels and palette of the icon for `id`; 0 if there is none. */
static int filler_icon(unsigned id, uint8_t* big, uint16_t* clut) {
    for (unsigned n = 0; n < sizeof kFillerIcons / sizeof *kFillerIcons; ++n) {
        const FillerIcon* f = &kFillerIcons[n];
        if (f->id != id) continue;
        memset(clut, 0, 16 * sizeof *clut);
        unsigned count = (unsigned)strlen(f->chars);
        for (unsigned k = 0; k < count && k < 8; ++k) clut[k + 1] = f->clut[k];
        for (unsigned y = 0; y < 24; ++y)
            for (unsigned x = 0; x < 24; ++x) {
                char c = f->rows[y / 2][x / 2];
                const char* at = c ? strchr(f->chars, c) : NULL;
                big[y * 24 + x] = (uint8_t)(c != '.' && at ? (at - f->chars) + 1 : 0);
            }
        return 1;
    }
    return 0;
}
