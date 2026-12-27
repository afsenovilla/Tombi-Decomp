/* --tomba3d (runtime/tomba3d.c): what the GPU shim draws at the marker packet */
#ifndef PORT_TOMBA3D_H
#define PORT_TOMBA3D_H
#define PORT_T3D_MARK 0x00443354u   /* a no-op for the GPU: "T3D" */
#define PORT_T3D_W 64               /* the texture page's part used and the palettes under it, in VRAM words */
#define PORT_T3D_H 195
#define PORT_T3D_TRIS 1100
/* x, y: the screen, with the part of a pixel; clut: the row of its palette */
typedef struct { float x[3], y[3], z; unsigned char rgb[3][3], uv[3][2]; unsigned short clut; } PortT3dTri;
const PortT3dTri *port_tomba3d_list(unsigned i, int *n, unsigned *clut);     /* clut[2]: the sprite's two palettes */
const unsigned short *port_tomba3d_texture(const unsigned short *upper, const unsigned short *lower);
int port_tomba3d_hides(void);
/* --pigs3d (runtime/pigs3d.c): the same drawing, one marker per pig; clut = the palette the sprite would use */
#define PORT_PIG_MARK 0x00474950u   /* "PIG" */
#define PORT_PIG_H 244
#define PORT_PIG_TRIS 1100
const PortT3dTri *port_pigs3d_list(unsigned i, int *n, unsigned *clut);
int port_pigs3d_spun(unsigned i);
const unsigned short *port_pigs3d_texture(unsigned i, const unsigned short *clut);
float port_t3d_root(float a);                       /* sqrt, no libm */
void port_t3d_turned(float *o, const float *r);     /* the disc's angles as a quaternion, and that as a matrix */
void port_t3d_matrix(float (*o)[3], const float *q);
/* --birds3d (runtime/birds3d.c): as the pigs */
#define PORT_BIRD_MARK 0x00445242u  /* "BRD" */
#define PORT_BIRD_H 37
#define PORT_BIRD_TRIS 320
const PortT3dTri *port_birds3d_list(unsigned i, int *n, unsigned *clut);
int port_birds3d_spun(unsigned i);
const unsigned short *port_birds3d_texture(const unsigned short *clut);
int port_birds3d_is(const unsigned char *bank);       /* is it the Kokka bird's sprite bank? */
int port_birds3d_draw(void *obj, int xy, int z, int size);
/* --tomba3d's weapons (runtime/weapons3d.c) */
#define PORT_WPN_MARK 0x004E5057u   /* "WPN" */
#define PORT_WPN_H 29
#define PORT_WPN_TRIS 400
const PortT3dTri *port_weapon3d_list(unsigned i, int *n, const unsigned short **tex);
int port_weapon3d_spun(unsigned i);
int port_tomba3d_hand(float *x, float *y);          /* the model's hand nearest to (x, y), when he was drawn in this frame */
const char *port_tomba3d_disc(void);                /* the disc of --tomba3d, once it has been read well; or 0 */
/* one part of a model file, as it is on the disc; the number of faces, or -1 */
typedef struct { short v[4][3]; unsigned char c[4][3], uv[4][2]; unsigned short clut, page; unsigned char n; } PortT3dFace;
int port_t3d_part(const unsigned char *m, unsigned size, int i, PortT3dFace **out);
unsigned char *port_t3d_file(const char *path, const char *dir, const char *name, unsigned *size);
int port_t3d_images(const unsigned char *b, unsigned size, unsigned short (*v)[1024]);
float port_t3d_sine(float a);
void port_t3d_euler(float (*o)[3], const float *r);
void port_t3d_mul(float (*o)[3], float (*a)[3], float (*b)[3]);
#endif
