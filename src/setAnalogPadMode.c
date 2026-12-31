// FUNC 80025b98 92 MAIN0
// MATCHING 80025b98 92
extern char PAD_BUFFERS;
extern unsigned short DAT_1f8003da;
extern int PadInfoMode(int, int, int);
extern void PadSetMainMode(int, int, int);

/* Puts the controller in digital or analogue mode at start-up, when it allows it. */
void setAnalogPadMode(void)
{
    if (PAD_BUFFERS == 0 && PadInfoMode(0, 2, 0) != 0 && DAT_1f8003da == 7)
        PadSetMainMode(0, 1, 0);
}
