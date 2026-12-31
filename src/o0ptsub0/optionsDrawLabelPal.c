// FUNC 800e985c 88 O0PTSUB0
// MATCHING 800e985c 88
typedef struct { short x, y, n, pad; int a; void *b; void *c; } MenuItem;
extern char OPTIONS_FONT[];
extern int OPTIONS_STRINGS[];
extern void titleDrawString(MenuItem *m, int a, int b, int c);

/* Draws a text of the options screens with a given palette. */
void optionsDrawLabelPal(short x, short y, int i, int c)
{
    MenuItem m;
    m.n = 9;
    m.x = x;
    m.y = y;
    m.a = OPTIONS_STRINGS[i];
    m.b = OPTIONS_FONT;
    titleDrawString(&m, 0, 1, c);
}
