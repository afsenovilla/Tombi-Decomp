// FUNC 800fb414 12 X011
// MATCHING 800fb414 12
/* Copies one of the object's angles (+0x88) to the drawing angle (+0x8C). */
void copyD88ToD8C(unsigned char *o)
{
    *(int *)(o + 0x8c) = o[0x88];
}
