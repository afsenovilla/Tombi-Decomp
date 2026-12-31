// VERSION SCUS_94236 scus94236 80031124 1284
// FLAGS -O2 -G0
// HEADERS tomba26
#if defined(VERSION_SCUS_94236)
// Ported from psx_tomba (main/game/message.c, printInfoMessage); MIT licence of the original project.
#define SKIP_ASM
#include "common.h"
#include "game.h"

// INCLUDE_ASM("nonmatchings/main/game/message", printInfoMessage);
/* Places the message, centred. */
static inline void placeInfoMessage(InfoMessage *o, s16 x, s16 y)
{
    o->lineY = 0;
    o->lineX = -((u16)o->width >> 1);
    S16(o, 0xC0) = y + o->lineY;
    S16(o, 0xBE) = x + o->lineX;
}

#if REGION != REGION_JP
/* Draws the text, with the second style for some messages. */
static inline void drawInfoMessageTitle(InfoMessage *o, s32 id)
{
    s32 i = 0;
    s8 c;

    do {
        c = D_8007D2D8[i];
        if (c == -1) {
            drawInfoMessageText(o, 0);
            return;
        }
        i++;
    } while (c != id);
    drawInfoMessageText(o, 1);
}
#endif

/* Shows an information message ("you got ...", event started, place name) in a free message slot, with its
 * sound. Returns the object. */
void *printInfoMessage(s32 id, s32 kind)
{
    s32 i;
    u8 *pair;
    u8 *index;
    s16 skip;
    InfoMessage *o;
    u16 *str;
    u16 tok;
    u16 *q;
    char *base;
    u16 half;

    D_8009BCAB = 0xFF;
    for (i = 2; i >= 0; i--) {
        if (MESSAGE_SLOTS[i].count == -1) {
            D_8009BCAB = i;
            MESSAGE_SLOTS[i].unk2 = i;
            break;
        }
    }
    if (D_8009BCAB == 0xFF) {
        return NULL;
    }
    if (kind == 1) {
        playSFX(0xC);
    }
    if ((u32)(kind - 2) < 2) {
        pair = D_8007CF6C[id];
        pair += GAME.selectedArea * 2;
        if (*pair == 0xFF) {
            pair = D_8007CF44;
            pair += GAME.selectedArea * 2;
        }
    } else {
        index = D_8007D288[GAME.selectedArea];
        index += id;
    }
    skip = 0;
    o = allocEffectObject();
    if (o != NULL) {
        o->active = 1;
        o->type = 0x1C;
        o->unkA = 0xC;
        o->tpage = 0x14;
        S16(o, 0x2C) = 0;
        o->unkF = 0;
        S32(o, 0x10) = 0xA00000;
        o->z = 0;
        o->id = id;
        o->kind = kind;
#if REGION == REGION_JP
        o->y.raw = (0xB4 - (2 - D_8009BCAB) * 20) << 16;
#else
        o->y.raw = (0xB4 - (3 - D_8009BCAB) * 20) << 16;
#endif
#if REGION == REGION_JP
        if ((u32)(kind - 2) < 2) {
            o->width = D_8007D1AC[id] + 0x10;
        } else if (kind == 0) {
            o->width = D_8007D05C[id] + 0x40;
        } else {
            o->width = D_8007D05C[id] + 0x4C;
        }
#else
        switch (kind) {
        case 0:
            o->width = D_8007D05C[id] + 0x60;
            break;
        case 1:
            o->width = D_8007D05C[id] + 0x78;
            break;
        case 2:
        case 3:
            o->width = D_8007D1AC[id] + 0x10;
            break;
        }
#endif
        S16(o, 0xC4) = 0x14;
        U16(o, 0xC6) = 0xFFFF;
        placeInfoMessage(o, o->x.p.whole, o->y.p.whole);
        i = 1;
        o->slot = D_8009BCAB;
        S16(o, 0x20) = i;
        S16(o, 0xCE) = 8;
#if REGION == REGION_JP
        S16(o, 0xD0) = 7;
#else
        S16(o, 0xD0) = 6;
#endif
        S16(o, 0x22) = 0;
        o->unkCC = i;
        MESSAGE_SLOTS[o->slot].count = 0;
        base = (char *)SPAD->wfm3Data;
        if ((u32)(kind - 2) < 2) {
            q = (u16 *)(pair[0] * 2 + (s32)base);
            o->text = q[8] + pair[1];
        } else {
            s16 c = *index;

            q = (u16 *)(base + (D_8007D274[GAME.selectedArea] * 2 + 0x10));
            if ((u8)c == 0xFF) {
                pair = D_8007CF44 + GAME.selectedArea * 2;
                q = (u16 *)(pair[0] * 2 + (s32)base);
                o->text = q[8] + pair[1];
            } else {
                o->text = c + *q;
            }
        }
#if REGION != REGION_JP
        if (kind == 1) {
#ifdef PORT2
            { extern int port_popup_part; port_popup_part = 0; drawInfoMessageTitle(o, id); port_popup_part = 1; }   /* split verb: its first part */
#else
            drawInfoMessageTitle(o, id);
#endif
        }
#endif
#ifdef PORT2
        /* "obtained" split by a line break: its first part before the name (runtime/msg_fixes.c, as PAL's printInfoMessage) */
        { extern int port_popup_split(int), port_popup_part;
          if ((kind == 0 || kind == 3) && port_popup_split((int)SPAD->wfm3Data)) { port_popup_part = 0; drawInfoMessageText(o, 2); port_popup_part = 1; } }
#endif
        base = (char *)SPAD->wfm3Data;
        base += *(s16 *)(base + 8);
        q = (u16 *)(base + (u16)o->text * 2);
        str = (u16 *)(base + *(s16 *)q);
        while (1) {
            tok = *str++;
            if ((u16)(tok + 2) < 2) {
#if REGION != REGION_JP
                if (kind == 0 || kind == 3) {
                    drawInfoMessageText(o, 2);
                }
#endif
#ifdef PORT2
                /* "used" / "equipped" split by a line break: its second part after the name */
                { extern int port_popup_split_idx(int, int), port_popup_last;
                  if (kind == 1 && port_popup_split_idx((int)SPAD->wfm3Data, port_popup_last)) drawInfoMessageText(o, port_popup_last); }
#endif
                return o;
            }
            if (skip == 0 || (s16)tok == -12) {
                switch ((s16)tok) {
#if REGION == REGION_JP
                case (s16)MSG_NEWLINE:
                    o->cursorX = o->left + 8;
                    o->cursorY += 0xD;
                    break;
#endif
                case (s16)MSG_CLEAR:
                    o->cursorX = o->left + 8;
                    o->cursorY = o->top + 8;
                    break;
#if REGION == REGION_JP
                case (s16)MSG_BOX:
                    {
                        u16 h = o->lineHeight;
                        u16 dx;
                        half = (u16)o->width >> 1;
                        o->width = *str++;
                        o->lineHeight = *str++;
                        dx = *str++;
                        o->lineY = 0;
                        o->lineX = -((u16)o->width >> 1);
                        o->cursorX = 8;
                        o->cursorY = 8;
                        {
                            s16 t = o->left + half;
                            o->left = dx + (t + o->lineX);
                        }
                        {
                            s16 t = o->top + h;
                            o->top = t + o->lineY;
                        }
                    }
                    break;
#else
                case (s16)MSG_BOX:
                    half = (u16)o->width >> 1;
                    str += 2;
                    o->lineY = 0;
                    o->lineX = -half;
                    {
                        s16 t = o->top + o->lineHeight;
                        o->top = t + o->lineY;
                    }
                    {
                        s16 t = o->left + half;
                        o->left = t + o->lineX;
                    }
                    break;
#endif
                case (s16)MSG_VOICE:
                    o->color = *str++;
                    break;
                case -12:
                    if (kind != 1) {
                        skip ^= 1;
                    }
                    break;
                default:
#if REGION == REGION_JP
                    {
                        u16 r;
                        id = MESSAGE_SLOTS[o->slot].count++;
                        r = ((s32 (*)(s32, s32, s32))loadMessageGlyph)(o->slot, tok & 0xFFF, 0);
                        if ((tok & 0x7000) == 0x4000) {
                            MESSAGE_GLYPHS[o->slot][id].id = r | 0x4000;
                            MESSAGE_GLYPHS[o->slot][id].x = (u16)o->width - 0x10;
                            MESSAGE_GLYPHS[o->slot][id].y = (u16)o->lineHeight - 0x10;
                        } else {
                            MESSAGE_GLYPHS[o->slot][id].id = r;
                            MESSAGE_GLYPHS[o->slot][id].x = (u16)o->cursorX;
                            MESSAGE_GLYPHS[o->slot][id].y = (u16)o->cursorY;
                        }
                        if ((tok & 0x7000) == 0x5000 || (tok & 0x7000) != 0x6000) {
                            o->cursorX += GLYPH_CACHE[(s16)r].w;
                        }
                    }
#else
                    drawMessageGlyph(o, (s16)tok);
#endif
                    break;
                case (s16)MSG_DELAY:
                case (s16)MSG_WAIT:
#if REGION != REGION_JP
                case (s16)MSG_NEWLINE:
#endif
                case (s16)MSG_CLOSE:
                case (s16)MSG_END:
                    break;
                }
            }
        }
    }
    return o;
}
#endif
