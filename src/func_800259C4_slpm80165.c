// VERSION SLPM_80165 slpm80165 800259C4 1580
#if defined(VERSION_SLPM_80165)
// Demo version: JP C of src/func_80026B7C_slps01144.c (func_80026B7C_slps01144) (1.000 masked) [-O2 -G0] (tools/demo_sweep.py)
typedef struct { char c[8]; } B8;

/* Unpacks the polygon lists of a model from their compact form to the form that the drawing code uses. */
void func_800259C4_slpm80165(char *p, char *q)
{
    int n;
    int u0 = (int)p;
    int u1 = (int)p;
    int u2 = (int)p;
    int u3 = (int)p;
    int u4 = (int)p;
    int u5 = (int)p;
    int u6 = (int)p;
    int u7 = (int)p;
    int u8 = (int)p;
    int u9 = (int)p;
    int u10 = (int)p;
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 16);
        *(B8 *)(q + 8) = *(B8 *)(p + 24);
        *(B8 *)(q + 16) = *(B8 *)(p + 32);
        p += 40; q += 32; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 20);
        *(B8 *)(q + 8) = *(B8 *)(p + 28);
        *(B8 *)(q + 16) = *(B8 *)(p + 36);
        *(B8 *)(q + 24) = *(B8 *)(p + 44);
        p += 52; q += 40; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 24);
        *(B8 *)(q + 8) = *(B8 *)(p + 32);
        *(B8 *)(q + 16) = *(B8 *)(p + 40);
        p += 48; q += 48; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 32);
        *(B8 *)(q + 8) = *(B8 *)(p + 40);
        *(B8 *)(q + 16) = *(B8 *)(p + 48);
        *(B8 *)(q + 24) = *(B8 *)(p + 56);
        p += 64; q += 64; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 4);
        *(B8 *)(q + 8) = *(B8 *)(p + 12);
        *(B8 *)(q + 16) = *(B8 *)(p + 20);
        *(B8 *)(q + 24) = *(B8 *)(p + 28);
        p += 40; q += 32; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 4);
        *(B8 *)(q + 8) = *(B8 *)(p + 12);
        *(B8 *)(q + 16) = *(B8 *)(p + 20);
        *(B8 *)(q + 24) = *(B8 *)(p + 28);
        *(B8 *)(q + 32) = *(B8 *)(p + 36);
        p += 48; q += 40; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 12);
        *(B8 *)(q + 8) = *(B8 *)(p + 20);
        *(B8 *)(q + 16) = *(B8 *)(p + 28);
        *(B8 *)(q + 24) = *(B8 *)(p + 36);
        *(B8 *)(q + 32) = *(B8 *)(p + 44);
        *(B8 *)(q + 40) = *(B8 *)(p + 52);
        p += 64; q += 48; n--;
    } while (n); }
    n = *(int *)p; p += 4;
    if (n) { do {
        *(B8 *)(q + 0) = *(B8 *)(p + 16);
        *(B8 *)(q + 8) = *(B8 *)(p + 24);
        *(B8 *)(q + 16) = *(B8 *)(p + 32);
        *(B8 *)(q + 24) = *(B8 *)(p + 40);
        *(B8 *)(q + 32) = *(B8 *)(p + 48);
        *(B8 *)(q + 40) = *(B8 *)(p + 56);
        *(B8 *)(q + 48) = *(B8 *)(p + 64);
        *(B8 *)(q + 56) = *(B8 *)(p + 72);
        p += 84; q += 64; n--;
    } while (n); }
}
#endif
