// FUNC 800f5014 100 X018
// MATCHING 800f5014 100
typedef struct { char p[0xa]; char b0a; char b0b; char b0c; } S;
extern S *GRABBED_OBJECT, *PLAYER_EXT;
extern void g(int a, int b, int c, int d);
extern void h(int a, int b);

/* Plays a sound and stores the variant of the object that the player holds. No caller found. */
void copyGrabbedObjB0cToPlayerExt(short a)
{
    g(0, 0, 0xff, 2);
    h(3, a);
    PLAYER_EXT->b0a = GRABBED_OBJECT->b0c;
}
