// FUNC 801306f0 176 X000
// MATCHING 801306f0 176
// VERSION SLPM_80165 x00 80126268 176
#if defined(VERSION_SLPM_80165)
// Demo version of PAL x000 801306F0 (uploadThrownObjectFrame.c): VRAM spot x 0xc0, y 0x100 (PAL 0x1c0, 0xa0).
extern void FUN_8005f290(short *, int, int, int);
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, int, int, int, int);
extern int DAT_1f800350;
extern char SPRITE_UNPACK_BUFFER[];

/* Decompresses a frame of a thrown object and copies it to video memory. */
void uploadThrownObjectFrame(int a, int b)
{
    short r[4];
    r[0] = b * 0x20 + 0xc0;
    r[1] = 0x100;
    r[2] = 0x20;
    r[3] = 0x60;
    FUN_8005f290(r, 0, 0, 0);
    unpackSpriteFrame(*(int *)0x1f800350, (short)a, SPRITE_UNPACK_BUFFER, 0x10000c0);
    loadTIM(SPRITE_UNPACK_BUFFER, (short)(b * 0x20 + 0xc1), 0x100, 0xe0, 0x1f0);
}
#else
extern void FUN_8005f290(short *, int, int, int);
extern void unpackSpriteFrame(int, int, char *, int);
extern void loadTIM(char *, int, int, int, int);
extern int DAT_1f800350;
extern char SPRITE_UNPACK_BUFFER[];

/* Decompresses a frame of a thrown object and copies it to video memory. */
void uploadThrownObjectFrame(int a, int b)
{
    short r[4];
    r[0] = b * 0x20 + 0x1c0;
    r[1] = 0xa0;
    r[2] = 0x20;
    r[3] = 0x60;
    FUN_8005f290(r, 0, 0, 0);
    unpackSpriteFrame(DAT_1f800350, (short)a, SPRITE_UNPACK_BUFFER, 0xa001c0);
    loadTIM(SPRITE_UNPACK_BUFFER, (short)(b * 0x20 + 0x1c1), 0xa0, 0xe0, 0x1f0);
}
#endif
