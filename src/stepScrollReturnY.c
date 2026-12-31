// FUNC 80028420 72 MAIN0
// MATCHING 80028420 72
typedef struct S { char pad[0x24]; int v; char pad2[0x71-0x28]; char a, b, c; } S;

/* Slows the vertical scroll to 0 and then clears its state. Returns 1 when it has stopped. */
int stepScrollReturnY(S *o)
{
if (o->v != 0) {
    if (o->v > 0) o->v -= 0x80; else o->v += 0x80;
    return 0;
}
o->a = 0; o->b = 0; o->c = 0;
return 1;
}
