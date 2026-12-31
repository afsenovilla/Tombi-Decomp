// FUNC 801168c0 64 X014
// MATCHING 801168c0 64
#include "TOBJ.H"
extern void stepScrollReturnY(TObj *);
extern void dampCameraAngle(TObj *);
extern void cameraFollowTargetY(TObj *);
extern void cameraFollowTargetYB(TObj *);

/* Camera of the Evil Pigs' rooms that goes back to its place. */
void sectionClearCameraReturn(TObj *o)
{
    stepScrollReturnY(o);
    dampCameraAngle(o);
    cameraFollowTargetY(o);
    cameraFollowTargetYB(o);
}
