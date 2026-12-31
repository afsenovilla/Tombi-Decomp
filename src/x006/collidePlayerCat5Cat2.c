// FUNC 8011e514 56 X006
// MATCHING 8011e514 56

extern char PLAYER[];
extern void collidePlayerWithCat5Objects(void *);
extern void collidePlayerWithCat2Objects(void *);

/* Checks the player against the items and the enemies. */
void collidePlayerCat5Cat2(void)
{
    char *p = PLAYER;

    collidePlayerWithCat5Objects(p);
    collidePlayerWithCat2Objects(p);
}
