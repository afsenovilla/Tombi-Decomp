// FUNC 80118970 272 X009
// MATCHING 80118970 272

typedef struct { short vx, vy, vz, pad; } SV;
typedef struct {
    unsigned char pad[0x24];
    unsigned short *anim;
    unsigned char pad28[0xb4 - 0x28];
    SV sv[4];
} P;
typedef struct { short v[8]; } E;

extern E ROTATING_PLANE_SPRITE_QUADS[];

/* Sets the shape of the platform's sprite for its current frame. */
void rotatingPlaneSpriteSetQuad(P *o)
{
    o->sv[0].vx = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[0];
    o->sv[0].vy = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[1];
    o->sv[0].vz = 0;
    o->sv[1].vx = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[2];
    o->sv[1].vy = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[3];
    o->sv[1].vz = 0;
    o->sv[2].vx = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[4];
    o->sv[2].vy = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[5];
    o->sv[2].vz = 0;
    o->sv[3].vx = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[6];
    o->sv[3].vy = ROTATING_PLANE_SPRITE_QUADS[*o->anim].v[7];
    o->sv[3].vz = 0;
}
