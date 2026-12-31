// VERSION SLPM_80165 slpm80165 8004FD7C 92
#if defined(VERSION_SLPM_80165)
// Demo-only helper: reloads the system list and switches the main task to mode 1.
extern char D_800A2A18[], D_8006EA60[];
extern int D_80089078;
extern char *TASK_C;
extern void clearMenuState(char *);
extern void func_80018650(char *, char *);
void func_8004FD7C_slpm80165(void)
{
    clearMenuState(D_800A2A18);
    func_80018650(D_800A2A18, D_8006EA60);
    D_80089078 = 0;
    *(short *)(TASK_C + 0x48) = 1;
    *(short *)(TASK_C + 0x4a) = 0;
}
#endif
