// FUNC 80118638 468 X000
// MATCHING 80118638 468
#define H(o) (*(unsigned short *)(p + (o)))
#define SH(o) (*(short *)(p + (o)))
extern unsigned int FUN_8001f9e0(void); /* Rand */
extern int FUN_800202b4(char *); /* ObjCullRegister */

/* Step of the small fog clouds of area 0: they float and change shape slowly. */
void a00FogCloudDrift(char *p)
{
    short v;
    unsigned short t;
    switch ((unsigned char)p[5]) {
    case 0:
        p[5] = FUN_8001f9e0() & 1;
        H(0x20) = 0xa0;
        H(0x80) = 0x80;
        p[0xe] = 0;
        H(0x22) = 0;
        SH(0x7c) = -2;
        return;
    case 1:
        if (FUN_800202b4(p) == 0)
            return;
        t = H(0x20) - 1;
        H(0x20) = t;
        if ((short)t == -1) {
            H(0x20) = 0x140;
            p[5]++;
            return;
        }
        if (t & 1) {
            H(0xb4)--;
            H(0xbc)--;
            H(0xc4)++;
            H(0xcc)++;
        }
        break;
    case 2:
        if (FUN_800202b4(p) == 0)
            return;
        t = H(0x20) - 1;
        H(0x20) = t;
        if ((short)t == -1) {
            H(0x20) = 0x140;
            p[5]--;
            return;
        }
        if (t & 1) {
            H(0xb4)++;
            H(0xbc)++;
            H(0xc4)--;
            H(0xcc)--;
        }
        break;
    default:
        return;
    }
    **(int **)(p + 0x40) += SH(0x80) << 8;
    v = H(0x80) + H(0x7c);
    H(0x80) = v;
    if ((unsigned short)(v + 0x80) < 0x101)
        return;
    SH(0x7c) *= -1;
}
