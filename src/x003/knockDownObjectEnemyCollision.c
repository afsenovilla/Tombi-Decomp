// FUNC 801203d0 52 X003
// MATCHING 801203d0 52
extern short pushObjectOutOfObjectBoxB();

/* Collision of an enemy with an object that can be knocked down. */
void knockDownObjectEnemyCollision(void)
{
    if (pushObjectOutOfObjectBoxB() != 0)
        *(short *)0x1f80019e = 0;
}
