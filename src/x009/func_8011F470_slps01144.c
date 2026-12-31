// VERSION SLPS_01144 x09 8011F470 124
// FLAGS -O2 -G0
#if defined(VERSION_SLPS_01144)
extern int func_8011EAD4(int, int);
extern int func_8011ED08(int, int);
extern int func_8011EFD4(int, int);
extern int func_8011F1E0(int, int);
extern int func_80023384(int, int);
extern int func_80023534(int, int);
extern int func_8002374C(int, int);
extern int func_80023914(int, int);

/* Draws a whole model of area 9, one kind of polygon after another. */
int func_8011F470_slps01144(int a, int b)
{
    a = func_8011EAD4(a, b);
    a = func_8011ED08(a, b);
    a = func_8011EFD4(a, b);
    a = func_8011F1E0(a, b);
    a = func_80023384(a, b);
    a = func_80023534(a, b);
    a = func_8002374C(a, b);
    return func_80023914(a, b);
}
#endif
