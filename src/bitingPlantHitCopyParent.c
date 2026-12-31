// FUNC 8012fe84 20 X000
// MATCHING 8012fe84 20
/* Copies the angle of the previous part of the biting plant while it shakes after a hit. */
void bitingPlantHitCopyParent(char *p)
{
    *(unsigned int *)(p + 0x8c) = *(unsigned char *)(*(int *)(p + 0x90) + 0x8c);
}
