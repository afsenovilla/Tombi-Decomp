// FUNC 8006e024 36 MAIN0
// MATCHING 8006e024 36
typedef struct {
    int pad[9];
    unsigned char fb;
} S8006E024;

extern void SsUtSetReverbFeedback();

/* Psy-Q libsnd: sequence controller (NRPN) that sets the reverb feedback. */
void _SsSetNrpnVabAttr17(int a, int b, int c, S8006E024 s)
{
    SsUtSetReverbFeedback(s.fb);
}
