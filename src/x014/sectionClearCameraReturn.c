// FUNC 801168c0 64 X014
// MATCHING 801168c0 64
#include "TOBJ.H"
extern void stepScrollReturnY(TObj *);
extern void FUN_80028548(TObj *); /* dampCameraAngle */
extern void cameraFollowTargetY(TObj *);
extern void cameraFollowTargetYB(TObj *);

/* Camera of the Evil Pigs' rooms that goes back to its place. */
void sectionClearCameraReturn(TObj *o)
{
    stepScrollReturnY(o);
    FUN_80028548(o);
    cameraFollowTargetY(o);
    cameraFollowTargetYB(o);
}
