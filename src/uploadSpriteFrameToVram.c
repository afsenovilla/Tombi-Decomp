// FUNC 80037c80 320 MAIN0
// MATCHING 80037c80 320
// VERSION SLPM_80165 slpm80165 80035CD8 324
#if defined(VERSION_SLPM_80165)
// Demo version of PAL main0 80037C80 (uploadSpriteFrameToVram.c): only types 0 and 1.
typedef struct { short x, y, w, h; } RECT;
typedef struct { char p0[2]; unsigned char type; char p3[0x24 - 3]; unsigned short *anim; } O;
extern int WPP_DATA, DAT_1f800350;
extern unsigned short DAT_1f8001f4;
extern short FRAME_BUFFER_INDEX;
extern char *PLAYER_EXT;
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, short, int, int, int);
extern void ClearImage(RECT *, int, int, int);

/* Decompresses the current sprite frame of the object and copies it to video memory for the frame being
 * drawn. */
void uploadSpriteFrameToVram(O *o)
{
    RECT r;
    switch (o->type) {
    case 0:
        unpackSpriteFrame(WPP_DATA, *o->anim, (char *)0x801fb000, 0);
        r.y = 2;
        r.w = 0x10;
        r.h = 0x50;
        r.x = DAT_1f8001f4 << 4;
        ClearImage(&r, 0, 0, 0);
        break;
    case 1:
        unpackSpriteFrame(DAT_1f800350, *o->anim, (char *)0x801fb000, 0);
        r.y = 2;
        r.w = 0xe;
        r.h = 0x3a;
        r.x = DAT_1f8001f4 << 4;
        ClearImage(&r, 0, 0, 0);
        break;
    }
    loadTIM((char *)0x801fb000, DAT_1f8001f4 * 16 + 1, 4, 0x80, 0x1e0);
    *(unsigned short *)(PLAYER_EXT + FRAME_BUFFER_INDEX * 2 + 0x28) = *o->anim;
}
#else
typedef struct { short x, y, w, h; } RECT;
typedef struct { char p0[2]; unsigned char type; char p3[0x24 - 3]; unsigned short *anim; } O;
extern int WPP_DATA, DAT_1f800350;
extern unsigned short DAT_1f8001f4;
extern short FRAME_BUFFER_INDEX;
extern char *PLAYER_EXT;
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, short, int, int, int);
extern void ClearImage(RECT *, int, int, int);

/* Decompresses the current sprite frame of the object and copies it to video memory for the frame being
 * drawn. */
void uploadSpriteFrameToVram(O *o)
{
    RECT r;
    switch (o->type) {
    case 0:
        unpackSpriteFrame(WPP_DATA, *o->anim, (char *)0x801fb000, 0);
        r.y = 2;
        r.w = 0x10;
        r.h = 0x50;
        r.x = DAT_1f8001f4 << 4;
        ClearImage(&r, 0, 0, 0);
        break;
    case 1:
    case 2:
    case 3:
        unpackSpriteFrame(DAT_1f800350, *o->anim, (char *)0x801fb000, 0);
        r.y = 2;
        r.w = 0xe;
        r.h = 0x3a;
        r.x = DAT_1f8001f4 << 4;
        ClearImage(&r, 0, 0, 0);
        break;
    }
    loadTIM((char *)0x801fb000, DAT_1f8001f4 * 16 + 1, 4, 0x80, 0x1e0);
    *(unsigned short *)(PLAYER_EXT + FRAME_BUFFER_INDEX * 2 + 0x28) = *o->anim;
}
#endif
