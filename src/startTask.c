// FUNC 8001715c 92 MAIN0
// MATCHING 8001715c 92
// VERSION SLPS_01144 slps01144 800166E4 92
extern void setTaskEntry(void *);
extern void ThreadCreate(int, int);
#if defined(VERSION_PCPX_96084)
#define TASK_ENTRY 0x801fc00c /* PrePre 8 task table */
#else
#define TASK_ENTRY 0x801fd80c
#endif
/* Starts task i. */
void startTask(int i)
{
    int k = i * 0x70;
    setTaskEntry((void *)(k + TASK_ENTRY));
    ThreadCreate(i, *(int *)(k + TASK_ENTRY));
}
