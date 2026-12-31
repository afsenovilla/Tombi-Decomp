// FUNC 800ee680 80 X005
// MATCHING 800ee680 80
typedef struct S { char pad0[0x40]; int *h; char pad1[0x7c-0x44]; short velH; } S;
extern void playerAirAccelerateX(S *);
extern void ObjGravityStep(S *, int *);
extern void ObjAddVelY7E(S *);

/* Moves the player through the air: horizontal acceleration, gravity and both speeds. */
void ObjMotionStep(S *o)
{
int *h; playerAirAccelerateX(o); h = o->h; *h += o->velH << 8; ObjGravityStep(o, h); ObjAddVelY7E(o);
}
