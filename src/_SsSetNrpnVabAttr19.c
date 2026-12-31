// FUNC 8006e06c 36 MAIN0
// MATCHING 8006e06c 36
typedef struct { char pad[0x24]; unsigned char b; } S;
extern void SsUtSetReverbDelay();

/* Psy-Q libsnd: sequence controller (NRPN) that also calls SsUtSetReverbDelay, with the value of its
 * structure. */
void _SsSetNrpnVabAttr19(int a, int b, int c, S s)
{
    SsUtSetReverbDelay(s.b);
}
