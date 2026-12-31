// VERSION PCPX_96084 tomba 8009DE08 40
// FLAGS -O2 -G0
#if defined(VERSION_PCPX_96084)
extern short SpuIsTransferCompleted(short);

/* Checks if the transfer to the sound memory is complete. */
short func_8009DE08_pcpx96084(short v)
{
    return SpuIsTransferCompleted(v);
}
#endif
