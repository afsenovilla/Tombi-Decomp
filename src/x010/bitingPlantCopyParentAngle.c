// FUNC 80122070 20 X010
// MATCHING 80122070 20
/* Copies the angle of the previous part of the biting plant to this one. */
void bitingPlantCopyParentAngle(char *p)
{
    *(unsigned *)(p + 0x8c) = *(unsigned char *)(*(char **)(p + 0x90) + 0x8c);
}
