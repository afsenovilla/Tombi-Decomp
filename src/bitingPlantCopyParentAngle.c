// FUNC 8012f36c 20 X000
// MATCHING 8012f36c 20
/* Copies the angle of the previous part of the biting plant to this one. */
void bitingPlantCopyParentAngle(char *p)
{
    *(unsigned *)(p + 0x8c) = *(unsigned char *)(*(char **)(p + 0x90) + 0x8c);
}
