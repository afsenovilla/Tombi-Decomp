// FUNC 8011d264 40 X001
// MATCHING 8011d264 40
typedef struct { short w[17]; } S22;
extern S22 D_800A4480[];

/* Returns the angle of a link of the rope. */
int getRopeChainLinkAngle(int i)
{
    return -D_800A4480[i].w[5] & 0xfff;
}
