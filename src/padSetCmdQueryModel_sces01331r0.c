// VERSION SCES_01331_R0 sces01331r0 8006A91C 20
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/padSetCmdQueryModel_scus94236.c (padSetCmdQueryModel, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// USA version of PAL padSetCmdQueryModel.c (src/padSetCmdQueryModel.c): o[0x37]=>o[0x36]; o[0x36] = 0;=>o[0x35] = 0;.
/* Psy-Q libpad: queues the query about the controller's model and state (0x45). */
void padSetCmdQueryModel(char *o)
{
    o[0x36] = 0x45;
    *(int *)(o + 0x2c) = 0;
    o[0x35] = 0;
}
#endif
