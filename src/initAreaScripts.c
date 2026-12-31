// FUNC 80018f68 284 MAIN0
// MATCHING 80018f68 284
extern int AREA_SOUND_BANK_LOADED;
extern unsigned short GAME;
extern unsigned short GAME_SELECTED_SECTION;
extern int WSS_DATA;
extern int DAT_1f8002bc;
extern char AREA_SCRIPT_CTX[];
extern void scriptReset(char *);
extern void openScriptFile(int, char *);
extern void scriptStart(char *, int);

/* Opens the scene script of the current area and section, if it has one. */
void initAreaScripts(void)
{
    int a;
    char *p;

    if (AREA_SOUND_BANK_LOADED == 0)
        return;
    p = AREA_SCRIPT_CTX;
    scriptReset(p);
    switch (GAME) {
    case 0:
        switch (GAME_SELECTED_SECTION) {
        case 0: case 1: case 2:
            a = WSS_DATA;
            goto L;
        }
        return;
    case 1:
        switch (GAME_SELECTED_SECTION) {
        case 0: case 1: case 2: case 3: case 4:
            a = WSS_DATA;
            goto L;
        }
        return;
    case 2:
        switch (GAME_SELECTED_SECTION) {
        case 0:
            a = DAT_1f8002bc;
            goto L;
        case 1: case 2:
            a = WSS_DATA;
            goto L;
        }
        return;
    default:
        return;
    }
L:
    openScriptFile(a, p);
    scriptStart(p, 0);
}
