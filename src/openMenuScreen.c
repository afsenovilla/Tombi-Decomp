// FUNC 8001c9a8 88 MAIN0
// MATCHING 8001c9a8 88
typedef struct S { char pad[0x4c]; unsigned short a; unsigned short b; } S;
extern S *TASK_C;
extern unsigned short DAT_1f8003b8[];
extern unsigned short DAT_1f8003ba[];
extern char MENU_STATE[];
extern char DAT_800a45d9[];
extern short DAT_800a45ea[];
extern short DAT_800a45ee[];

/* Leaves play for menu screen x (inventory, map or save), remembering where to return. */
void openMenuScreen(short x)
{
    S *s = TASK_C;
    unsigned short a = s->a;
    unsigned short b = s->b;
    MENU_STATE[0] = 0;
    DAT_800a45d9[0] = 0;
    DAT_800a45ea[0] = x;
    DAT_800a45ee[0] = 0;
    s->a = 3;
    s->b = 0;
    DAT_1f8003b8[0] = a;
    DAT_1f8003ba[0] = b;
#ifdef PORT2
    {   /* --zoom-out: the menu screen's frame (the screen's own width) before it lays itself out (gpu.c zoom_room) */
        extern void port_zoom_update(void);
        port_zoom_update();
    }
#endif
}
