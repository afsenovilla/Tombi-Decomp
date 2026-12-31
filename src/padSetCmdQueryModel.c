// FUNC 8006adc8 20 MAIN0
// MATCHING 8006adc8 20
/* Psy-Q libpad: queues the query about the controller's model and state (0x45). */
void padSetCmdQueryModel(char *o)
{
    o[0x37] = 0x45;
    *(int *)(o + 0x2c) = 0;
    o[0x36] = 0;
}
