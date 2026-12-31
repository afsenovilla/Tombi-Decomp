// FUNC 8011465c 48 X018
// MATCHING 8011465c 48
#include "TOBJ.H"
extern void scriptActorLeaveScene(TObj *o);

/* Actor of a scene script: leaves the scene if it is not doing anything else. */
void scriptActorLeaveSceneIfIdle(TObj *o)
{
    if (o->step == 0) scriptActorLeaveScene(o);
}
