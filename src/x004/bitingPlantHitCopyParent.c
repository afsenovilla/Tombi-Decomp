// FUNC 80124e00 20 X004
// MATCHING 80124e00 20
/* Copies the angle of the previous part of the biting plant while it shakes after a hit. */
void bitingPlantHitCopyParent(char *p)
{
    *(unsigned *)(p + 0x8c) = *(unsigned char *)(*(char **)(p + 0x90) + 0x8c);
}
