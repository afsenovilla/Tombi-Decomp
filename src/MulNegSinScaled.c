// FUNC 8001fdac 48 MAIN0
// MATCHING 8001fdac 48
extern short negsintab[];

/* Like MulNegSin, with a table scaled by about 0.7 (amplitude 2867 instead of 4096). */
int MulNegSinScaled(int a, short b)
{
    return (negsintab[(short)a] * b * 16) >> 16;
}
