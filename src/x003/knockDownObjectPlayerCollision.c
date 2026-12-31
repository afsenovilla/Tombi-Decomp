// FUNC 8011f3f8 32 X003
// MATCHING 8011f3f8 32
extern void pushObjectOutOfObjectBoxA(void);

/* Collision of the player with an object that can be knocked down. */
void knockDownObjectPlayerCollision(void)
{
    pushObjectOutOfObjectBoxA();
}
