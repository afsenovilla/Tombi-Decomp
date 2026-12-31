// FUNC 8011c61c 12 X002
// MATCHING 8011c61c 12
#include "TOBJ.H"

/* Marks the object for removal. */
void stubFreeObj8011C61C(TObj *o)
{
    o->b04 = 3;
}
