/* Force-included before every game source of the native-pointer port (port2/tools/gen2.py). */
#ifndef PORT_PRELUDE_H
#define PORT_PRELUDE_H
#define PORT 1
#define PORT2 1
/* software GTE (port/runtime/gte.c, compiled into port2 as it is) */
void port_gte_op(unsigned long op);
void port_gte_mtc2(int reg, unsigned long v);
unsigned long port_gte_mfc2(int reg);
void port_gte_ctc2(int reg, unsigned long v);
unsigned long port_gte_cfc2(int reg);
#ifdef __3DS__
#include "port_gte_inline.h"   /* (the GTE without calls where it can be) */
#define port_gte_mtc2(r, v) port_gte_mtc2_i(r, v)
#define port_gte_mfc2(r) port_gte_mfc2_i(r)
#define port_gte_ctc2(r, v) port_gte_ctc2_i(r, v)
#define port_gte_cfc2(r) port_gte_cfc2_i(r)
#define port_gte_op(op) port_gte_op_i(op)
#endif
#define PORT_GTE_UNSUPPORTED(ins) port_gte_unsupported(ins)
void port_gte_unsupported(const char *ins);
void *port_bios_tcb_table(void);
/* register-carried arguments (gen_port.py forward_short_calls): the caller's incoming argument i */
#define PORT_ARG(i) (((int *)__builtin_frame_address(0))[2 + (i)])
/* An address literal of the matching sources, resolved by gen2.py to a symbol (declared in port2_syms.h as an
   unsigned char array under the C name port_a_<symbol>, which never conflicts with the game's typed externs) plus
   an offset.  The result is an integer the source then casts as it always did. */
#define PORT_ADDR(a, o) ((unsigned long)((a) + (o)))
/* Ordering-table links.  The GPU packet tag holds a 24-bit address, and the game masks pointers with 0xFFFFFF
   when it links primitives (NEXT_PRIM, compactOrderingTable's `hole`).  Phase 1 (32-bit build): the game's data
   image is linked below 16 MB (-Wl,-Ttext-segment=0x100000, checked at start-up by port_check_layout), so the
   mask is the identity on every primitive address and the link stays a plain native pointer.  Phase 2 (64-bit)
   replaces these two macros with an index into a primitive arena. */
#define port_otaddr(p) ((unsigned long)(p) & 0xFFFFFFul)
#define port_otlink(p) port_otaddr(p)
#include "port2_syms.h"
extern int port_ws_cull;          /* --widescreen: extra screen columns each side the culls keep (shims/gpu.c); 0 = off */
extern int port_ws_xtra;          /* research: PORT_WSXTRA (shims/gpu.c), culls widened further to find what they miss */
extern int port_zoom_user_off, port_widescreen;   /* the zoom action off (shims/gpu.c): culls wider than the screen */
#define PORT_WS_HUD (port_zoom_user_off ? port_widescreen : port_ws_cull)   /* the screen's pad, for layouts (HUD) */
#define PORT_WSX(v) ((unsigned short)((v) + port_ws_cull + port_ws_xtra))
#define PORT_WSW(c) ((c) + 2 * (port_ws_cull + port_ws_xtra))
extern int port_zoom_top, port_zoom_bot;  /* --zoom-out (shims/gpu.c): rows shown above / below the frame */
/* the screen-Y culls widened by them; exactly the original test when they are 0 (a signed y stays signed) */
#define PORT_WSY(v) ((port_zoom_top | port_zoom_bot) ? (int)(unsigned short)((v) + port_zoom_top) : (v))
#define PORT_WSH(c) ((c) + port_zoom_top + port_zoom_bot)
#define PORT_WSO (2 * port_ws_cull)   /* object windows (world units): fixes.txt "object windows" */
/* the object windows up / down with --zoom-out (world units, twice the rows like PORT_WSO); 0 when it is off */
#define PORT_ZOB (2 * port_zoom_bot)
#define PORT_ZOH (2 * (port_zoom_top + port_zoom_bot))
extern int port_ws_side_margin(int right);   /* widescreen exit rooms (runtime/ws_exits.c): how far past its 4:3 limit Tomba walks */
#define PORT_WSL port_ws_side_margin(0)
#define PORT_WSR port_ws_side_margin(1)
#define PORT_WSM port_ws_side_margin(-1)
extern short port_ws_whm_x(short x, short d, short minx, short maxx); extern char *port_ws_whm_col(char *col, int x);   /* runtime/ws_exits.c: getCollisionPlaneAt past the edge */
extern int port_ws_exit_hold(int mode, int exit);   /* runtime/ws_exits.c: an edge exit fires at the wide frame's edge */
extern int port_funga_lane_flip;  /* runtime/funga.c; used by the playerStepLaneJump hooks, whose signature line differs per version */
extern int port_ws_backdrop_period(void *, int);   /* --widescreen: repeat a wrapping backdrop column (port2 main0_handwritten.c) */
/* the NTSC picture (--hz 60 unless --picture pal; docs/PORT.md "NTSC picture"): the US build's 320x224 screen.  The game
   values the PAL build changed for its 256-line picture (screen centre, camera offsets and clamps, HUD, menus...) take
   the US value through PORT_NTSC(pal, us) (port/fixes.txt) */
extern int port_ntsc;
#define PORT_NTSC(pal, us) (port_ntsc ? (us) : (pal))
#endif
