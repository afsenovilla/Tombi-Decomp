// VERSION PCPX_96084 tomba 8009204C 32
// FLAGS -O2 -G0
#if defined(VERSION_PCPX_96084)
extern int func_800927A4_pcpx96084(char *, char *, int);

/* Checks if two file names of the CD are the same. */
int func_8009204C_pcpx96084(char *a, char *b)
{
    return func_800927A4_pcpx96084(a, b, 12) == 0;
}
#endif
