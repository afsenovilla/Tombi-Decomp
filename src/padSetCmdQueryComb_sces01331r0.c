// VERSION SCES_01331_R0 sces01331r0 8006A970 32
#if defined(VERSION_SCES_01331_R0)
// SCES_01331_R0 version: SCUS_94236 C of src/padSetCmdQueryComb_scus94236.c (padSetCmdQueryComb, twin score 1.000) [-O2 -G0] (tools/demo_sweep.py)
// USA version of PAL main0 8006ADA8 (padSetCmdConfigMode.c): PAL C of src/padSetCmdConfigMode.c (1.000 masked), edited (tools/jp_autofix.py edits) [-O2 -G0] (tools/demo_sweep.py)
/* Psy-Q libpad: queues the query about one actuator combination (0x47). */
void padSetCmdQueryComb(signed char *o, signed char v)
{
    o[0x36] = 0x47;
    *(signed char **)(o + 0x2c) = o + 0x24;
    o[0x24] = v;
    o[0x35] = 1;
}
#endif
