// FUNC 80069410 72 MAIN0
// MATCHING 80069410 72
// CC gcc-2.8.1
extern int (*_padFuncPort2Info)(void);
extern int _padSetAct(int a, int b, int c);

/* Psy-Q libpad: sets the buffer with the actuator values sent to the controller. */
int PadSetAct(int a, int b, int c)
{
    return _padSetAct(_padFuncPort2Info(), b, c);
}
