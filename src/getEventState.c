// FUNC 8005aa60 20 MAIN0
// MATCHING 8005aa60 20
extern unsigned char SCRIPT_FLAGS[];

/* Returns the flag of an event (0 not started, 0xFF cleared). */
unsigned char getEventState(int i)
{
    return SCRIPT_FLAGS[i];
}
