// FUNC 80017328 88 MAIN0
// MATCHING 80017328 88
// wip: only the order of the prologue differs (gcc puts the lw of the global before the subu sp)
extern short *TASK_C;
extern void EnterCriticalSection(void);
extern void CloseTh(int);
extern void ExitCriticalSection(void);
extern void ChangeTh(int);

/* Makes the current task restart at another function. */
void setTask(int a)
{
    short *p = TASK_C;
    *p = 3;
    *(int *)(p + 6) = a;
    EnterCriticalSection();
    CloseTh(*(int *)(TASK_C + 2));
    ExitCriticalSection();
    ChangeTh(0xff000000);
}
