// FUNC 8006b020 140 MAIN0
// MATCHING 8006b020 140
// CC gcc-2.8.1
typedef struct {
    char pad0[0x37];
    unsigned char b37;
    char pad38[4];
    unsigned char *p3c;
} S;
extern int (*_padFuncGetTxd)(S *, int);
extern int _padSioExchangeByte(S *, int);

/* Psy-Q libpad: sends one command byte and checks the reply. */
int _padSendCmdByte(S *s)
{
    int r;
    int a = 0;
    if ((*s->p3c >> 4) == 8) a = s->b37 == 0;
    r = _padSioExchangeByte(s, (unsigned char)_padFuncGetTxd(s, a));
    if (r == 0x5a || r == 0 || r < 0) return r;
    return -4;
}
