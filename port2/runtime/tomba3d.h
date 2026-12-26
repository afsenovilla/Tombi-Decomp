/* --tomba3d (runtime/tomba3d.c): what the GPU shim draws at the marker packet */
#ifndef PORT_TOMBA3D_H
#define PORT_TOMBA3D_H
#define PORT_T3D_MARK 0x00443354u   /* a no-op for the GPU: "T3D" */
#define PORT_T3D_W 64               /* the texture page's part used and the palettes under it, in VRAM words */
#define PORT_T3D_H 147
#define PORT_T3D_TRIS 1100
#define PORT_T3D_FEET 19            /* the ground under the player's position, in pixels */
/* x, y: the screen, with the part of a pixel; clut: the row of its palette */
typedef struct { float x[3], y[3], z; unsigned char rgb[3][3], uv[3][2]; unsigned short clut; } PortT3dTri;
const PortT3dTri *port_tomba3d_list(unsigned i, int *n, const unsigned short **tex);
int port_tomba3d_hides(void);
#endif
