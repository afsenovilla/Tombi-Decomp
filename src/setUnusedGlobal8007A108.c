// FUNC 800371b0 16 MAIN0
// MATCHING 800371b0 16
extern int D_8007A108;

/* Writes a global variable that nothing reads. No caller found. */
void setUnusedGlobal8007A108(int a)
{
    D_8007A108 = a;
}
