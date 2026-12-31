// FUNC 80038024 40 MAIN0
// MATCHING 80038024 40
extern int SCRIPT_OBJECTS[64];
typedef struct S { char pad[0x88]; char a; char pad2; short b; } S;

/* Empties the script's object list and stops the context. */
void scriptReset(S *o)
{
int i;
for (i = 63; i >= 0; i--) SCRIPT_OBJECTS[i] = 0;
o->a = 0;
o->b = 0;
}
