// FUNC 800ee680 80 X002
// MATCHING 800ee680 80
typedef struct S { char pad0[0x40]; int *h; char pad1[0x7c-0x44]; short velH; } S;
extern void playerAirAccelerateX(S *);
extern void FUN_8010f0f4(S *, int *); /* ObjGravityStep */
extern void FUN_8001fd94(S *); /* ObjAddVelY7E */

/* Moves the player through the air: horizontal acceleration, gravity and both speeds. */
void ObjMotionStep(S *o)
{
int *h; playerAirAccelerateX(o); h = o->h; *h += o->velH << 8; FUN_8010f0f4(o, h); FUN_8001fd94(o);
}
