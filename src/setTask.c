// FUNC 80017328 88 MAIN0
// MATCHING 80017328 88
// wip: only the order of the prologue differs (gcc puts the lw of the global before the subu sp)
extern short *TASK_C;
extern void FUN_8005b9c4(void); /* EnterCriticalSection */
extern void FUN_8005b9a4(int); /* CloseTh */
extern void FUN_8005b9d4(void); /* ExitCriticalSection */
extern void FUN_8005b9b4(int); /* ChangeTh */

/* Makes the current task restart at another function. */
void setTask(int a)
{
    short *p = TASK_C;
    *p = 3;
    *(int *)(p + 6) = a;
    FUN_8005b9c4();
    FUN_8005b9a4(*(int *)(TASK_C + 2));
    FUN_8005b9d4();
    FUN_8005b9b4(0xff000000);
}
