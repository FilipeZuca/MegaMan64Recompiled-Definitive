#include "patches.h"
#include "misc_funcs.h"
#include "tag_helper.h"

// 3D trees (graphics menu): the palms of the city hall. The game draws each one as a piece of the terrain with three crossed
// pictures of the crown, two leaves in each, over two crossed pictures of the trunk. The model has the same six leaves, with the
// arch each one has in its picture, and the trunk shows the texture of the original. See terrain_trees.c for the other trees.

void recomp_interp(u32 id);
extern Gfx* D_801A90F0_1844F0; // the display list being written
float sinf(float x);
float cosf(float x);

#define PALM_PAGE (*(u8**)0x8017BB14) // texture page of the terrain piece being drawn (4 bit, 64 bytes per row)
#define PALM_CUTOUT_ON ((Gfx*)0x03000000) // display lists of the game: cut out, two sides
#define PALM_CUTOUT_OFF ((Gfx*)0x04000000)

// The list of the piece: vertices, PALM_CUTOUT_ON, and for each picture the commands that load it and its triangles.
#define PALM_LIST_COMMANDS 37
#define PALM_CROWN_WINDOW 8 // where the size of the first picture of the crown is
#define PALM_TRUNK_WINDOW 27 // where the commands that load the trunk start
#define PALM_WINDOW_COMMANDS 6
#define PALM_NO_LISTS 0x8000 // flags of a part, as in terrain_trees.c
#define PALM_LARGE_PAGE 0x80000000

#define PALM_UNIT 32 // the model is in 1/32ths of a game unit
#define PALM_SHADE 192.0f // the vertices of the pictures have this color
#define PALM_TEXEL 64 // units of the texture coordinates in a texel (the terrain draws with a scale of a half)

#define PALM_SIDES 8
#define PALM_JOINTS 13 // of the trunk
#define PALM_TRUNK_HEIGHT 416.0f
#define PALM_HEAD_RINGS 6
#define PALM_LEAVES 17
#define PALM_STATIONS 9 // along a leaf
#define PALM_ACROSS 5 // vertices across it
#define PALM_VERTICES (PALM_SIDES * (PALM_JOINTS * 2 + PALM_HEAD_RINGS + 1) + PALM_LEAVES * PALM_STATIONS * PALM_ACROSS)
#define PALM_BARK_COMMANDS (PALM_JOINTS * 2 * (PALM_SIDES + 1) + PALM_HEAD_RINGS * (PALM_SIDES + 1) + 1)
#define PALM_LEAF_COMMANDS (PALM_LEAVES * (2 + (PALM_STATIONS - 1) * (PALM_ACROSS - 1)) + 1)

static Vtx sPalmVertices[PALM_VERTICES];
static Gfx sPalmBark[PALM_BARK_COMMANDS];
static Gfx sPalmLeaves[PALM_LEAF_COMMANDS];
static Vtx* sNext = NULL; // the next free vertex, NULL = the model isn't built yet
static Gfx* sCommand;

static u32 palm_random(u32 x) {
    x = (x ^ (x >> 15)) * 0x2C1B3C6D;
    x = (x ^ (x >> 12)) * 0x297A2D39;
    return x ^ (x >> 15);
}

static float palm_noise(u32 x) { // -1 to 1
    return (float)(palm_random(x) & 0xFFFF) / 32768.0f - 1.0f;
}

static void palm_vertex(float x, float y, float z, float s, float t, float light) {
    Vtx* v = sNext++;
    s32 shade = (s32)(light * PALM_SHADE);
    v->v.ob[0] = (s16)(x * PALM_UNIT);
    v->v.ob[1] = (s16)(-y * PALM_UNIT); // down is positive
    v->v.ob[2] = (s16)(z * PALM_UNIT);
    v->v.flag = 0;
    v->v.tc[0] = (s16)(s * PALM_TEXEL);
    v->v.tc[1] = (s16)(t * PALM_TEXEL);
    v->v.cn[0] = v->v.cn[1] = v->v.cn[2] = shade > 254 ? 254 : shade;
    v->v.cn[3] = 255;
}

// A ring of the trunk or of the head over it. Every other one of its corners can stand out (ridge) and up (point).
static void palm_ring(float y, float radius, float ridge, float point, float t, float light) {
    static const float shown[4] = { 97.0f, 99.0f, 101.0f, 99.0f }; // the texture has its light stripe in the middle
    s32 i;
    for (i = 0; i < PALM_SIDES; i++) {
        float angle = (float)i * (2.0f * M_PI / PALM_SIDES), c = cosf(angle), s = sinf(angle);
        float r = radius + (i & 1 ? ridge : 0.0f);
        // The light comes from where the shadows of the game's effects expect it (rt64_render_context.cpp).
        palm_vertex(r * c, y + (i & 1 ? point : 0.0f), r * s, shown[i & 3], t, light * (1.0f + 0.14f * (0.78f * c + 0.625f * s)));
    }
}

static void join_palm_rings(void) {
    s32 i;
    gSPVertex(sCommand++, sNext - PALM_SIDES * 2, PALM_SIDES * 2, 0);
    for (i = 0; i < PALM_SIDES; i++) {
        s32 next = (i + 1) % PALM_SIDES;
        gSP2Triangles(sCommand++, i, next, PALM_SIDES + next, 0, i, PALM_SIDES + next, PALM_SIDES + i, 0);
    }
}

// The trunk grows in joints, each one wider at its top, up to the head of cut leaf stalks that the pictures show under the crown.
static void build_palm_bark(void) {
    static const float head[PALM_HEAD_RINGS][6] = { // height, radius, ridge, point, row of the texture, light
        { 408.0f, 15.0f, 0.0f, 0.0f, 62.0f, 0.62f },
        { 420.0f, 27.0f, 7.0f, -9.0f, 60.0f, 0.86f },
        { 436.0f, 29.0f, 9.0f, 0.0f, 57.0f, 1.00f },
        { 446.0f, 25.0f, 17.0f, 13.0f, 53.0f, 1.18f },
        { 448.0f, 14.0f, 9.0f, 8.0f, 50.0f, 0.66f },
        { 474.0f, 4.0f, 0.0f, 0.0f, 47.0f, 0.60f },
    };
    s32 i;
    for (i = 0; i < PALM_JOINTS; i++) { // from the ground up
        float from = (float)i / PALM_JOINTS, to = (float)(i + 1) / PALM_JOINTS;
        float radius = 13.0f + (i == 0 ? 1.4f : (i == 1 ? 0.7f : 0.0f)) + 0.5f * palm_noise(i + 40);
        palm_ring(from * PALM_TRUNK_HEIGHT - (i == 0 ? 2.0f : 0.0f), radius + (i == 0 ? 5.0f : 0.0f), 0.0f, 0.0f, 74.0f - 30.0f * from, 0.84f);
        if (i > 0) {
            join_palm_rings();
        }
        palm_ring(to * PALM_TRUNK_HEIGHT, radius + 2.2f, 0.0f, 0.0f, 74.5f - 30.0f * to, 1.06f);
        join_palm_rings();
    }
    for (i = 0; i < PALM_HEAD_RINGS; i++) {
        palm_ring(head[i][0], head[i][1], head[i][2], head[i][3], head[i][4], head[i][5]);
        if (i > 0) {
            join_palm_rings();
        }
    }
    gSPEndDisplayList(sCommand++);
}

// How high the rib of each leaf of the pictures is, from the trunk to the tip, and where the leaf goes.
typedef struct {
    float angle; // degrees
    s16 rib[PALM_STATIONS];
} PalmLeaf;

static const PalmLeaf sPictureLeaves[6] = {
    { 239.0f, { 462, 490, 515, 538, 541, 512, 462, 422, 398 } },
    { 59.0f, { 462, 484, 505, 528, 548, 532, 492, 446, 402 } },
    { 301.0f, { 462, 492, 524, 554, 564, 547, 524, 504, 488 } },
    { 121.0f, { 462, 488, 513, 542, 566, 559, 542, 518, 488 } },
    { 0.0f, { 450, 474, 500, 521, 536, 530, 496, 450, 412 } },
    { 180.0f, { 450, 466, 482, 503, 525, 539, 527, 486, 432 } },
};

// A leaf: a roof whose ridge is the rib, with the leaflets hanging from it to both sides.
static void add_palm_leaf(const s16* rib, float angle, float length, float width, float hang, float lift, u32 seed, float light) {
    static const float along[PALM_STATIONS] = { 0.0f, 24.0f, 48.0f, 72.0f, 96.0f, 120.0f, 144.0f, 168.0f, 190.0f };
    static const float wide[PALM_STATIONS] = { 4.0f, 14.0f, 28.0f, 40.0f, 45.0f, 43.0f, 36.0f, 24.0f, 8.0f };
    static const float drop[PALM_STATIONS] = { 6.0f, 30.0f, 52.0f, 70.0f, 78.0f, 70.0f, 48.0f, 26.0f, 10.0f };
    float c = cosf(angle), s = sinf(angle);
    float bend = 14.0f * palm_noise(seed), twist = 0.12f * palm_noise(seed + 1);
    s32 i, j;
    for (i = 0; i < PALM_STATIONS; i++) {
        float t = along[i] / 190.0f, out = along[i] * length, side = bend * t * t;
        float y = 450.0f + ((float)rib[i] - 450.0f) * lift;
        for (j = 0; j < PALM_ACROSS; j++) {
            static const float across[PALM_ACROSS] = { -1.0f, -0.6f, 0.0f, 0.6f, 1.0f };
            static const float down[PALM_ACROSS] = { 1.0f, 0.36f, 0.0f, 0.36f, 1.0f };
            float w = across[j] * wide[i] * width, r = out + 0.16f * wide[i] * down[j] * length;
            float sunny = (j < 2 ? -1.0f : (j > 2 ? 1.0f : 0.0f)) * (0.625f * c - 0.78f * s); // the side that faces the light
            w += side;
            palm_vertex(r * c - w * s, y - down[j] * drop[i] * hang * (1.0f + across[j] * twist), r * s + w * c, 127.0f * t,
                        1.0f + 30.0f * (j < 2 ? -across[j] : across[j]), light * (1.0f + 0.18f * sunny));
        }
    }
    for (i = 0; i < PALM_STATIONS - 1; i++) {
        s32 first = (i & 3) * PALM_ACROSS;
        if ((i & 3) == 0) {
            gSPVertex(sCommand++, sNext - (PALM_STATIONS - i) * PALM_ACROSS, 5 * PALM_ACROSS, 0);
        }
        for (j = 0; j < PALM_ACROSS - 1; j++) {
            s32 a = first + j;
            if (j < 2) {
                gSP2Triangles(sCommand++, a, a + 1, a + 6, 0, a, a + 6, a + 5, 0);
            } else {
                gSP2Triangles(sCommand++, a, a + 1, a + 5, 0, a + 1, a + 6, a + 5, 0);
            }
        }
    }
}

static void build_palm_leaves(void) {
    s32 i;
    for (i = 0; i < 6; i++) {
        add_palm_leaf(sPictureLeaves[i].rib, sPictureLeaves[i].angle * (M_PI / 180.0f), 1.0f, 1.0f, 1.0f, 1.0f, i * 4 + 100, 1.0f);
    }
    for (i = 0; i < 6; i++) { // shorter and lower ones between them
        const PalmLeaf* leaf = &sPictureLeaves[(i + 2) % 6];
        float angle = (30.0f + 60.0f * (float)i + 8.0f * palm_noise(i + 60)) * (M_PI / 180.0f);
        add_palm_leaf(leaf->rib, angle, 0.62f, 0.66f, 0.62f, 0.55f, i * 4 + 200, 0.78f);
    }
    for (i = 0; i < PALM_LEAVES - 12; i++) { // and the young ones in the middle
        const PalmLeaf* leaf = &sPictureLeaves[i];
        add_palm_leaf(leaf->rib, (72.0f * (float)i + 14.0f) * (M_PI / 180.0f), 0.30f, 0.34f, 0.36f, 0.62f, i * 4 + 300, 0.80f);
    }
    gSPEndDisplayList(sCommand++);
}

// Half of a leaf from above, from the trunk to the tip and from the rib to the ends of the leaflets, painted with the greens of
// the palette of the pictures (1 to 7, from light to dark; 0 is transparent).
#define PALM_LEAF_WIDTH 128
#define PALM_LEAF_HEIGHT 32
#define PALM_LEAFLETS 17
static u64 sPalmTexture[PALM_LEAF_WIDTH * PALM_LEAF_HEIGHT / 16];

static void paint_palm_leaf(void) {
    u8* texels = (u8*)sPalmTexture;
    s32 leaflet, x, y;
    for (leaflet = PALM_LEAFLETS - 1; leaflet >= -1; leaflet--) { // each one lies on the next
        float start = ((float)leaflet + 0.5f) * (118.0f / PALM_LEAFLETS) + 1.0f * palm_noise(leaflet + 21);
        float reach = 30.0f + 2.0f * palm_noise(leaflet + 41);
        float green = 0.5f * palm_noise(leaflet + 61) + (leaflet < 5 ? 0.45f * (float)(5 - leaflet) : 0.0f);
        for (y = 0; y < PALM_LEAF_HEIGHT; y++) {
            float t = (float)y / reach, middle = start + 13.0f * t * (1.4f - 0.4f * t);
            float half = 5.6f * __builtin_sqrtf(t < 1.0f ? 1.0f - t : 0.0f) + 0.4f;
            for (x = 0; x < PALM_LEAF_WIDTH; x++) {
                float d = ((float)x - middle) / half;
                s32 at = y * PALM_LEAF_WIDTH + x, color;
                if (t >= 1.0f || d < -1.0f || d > 1.0f) {
                    continue;
                }
                color = (s32)(1.6f + 4.6f * t + green + (d > 0.45f ? 1.4f : (d < -0.4f ? -0.5f : 0.3f)));
                if (y < 2) {
                    color = 2 + (x < 24);
                }
                color = color < 1 ? 1 : (color > 7 ? 7 : color);
                texels[at >> 1] = at & 1 ? (texels[at >> 1] & 0xF0) | color : (texels[at >> 1] & 0x0F) | color << 4;
            }
        }
    }
}

static Gfx sPalmTextureOn[] = {
    gsDPPipeSync(),
    gsDPSetTextureImage(G_IM_FMT_CI, G_IM_SIZ_8b, PALM_LEAF_WIDTH / 2, sPalmTexture),
    gsDPSetTile(G_IM_FMT_CI, G_IM_SIZ_8b, PALM_LEAF_WIDTH / 16, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPLoadSync(),
    gsDPLoadTile(G_TX_LOADTILE, 0, 0, (PALM_LEAF_WIDTH / 2 - 1) << 2, (PALM_LEAF_HEIGHT - 1) << 2),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_CI, G_IM_SIZ_4b, PALM_LEAF_WIDTH / 16, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, (PALM_LEAF_WIDTH - 1) << 2, (PALM_LEAF_HEIGHT - 1) << 2),
    gsSPEndDisplayList(),
};

static Mtx sPalmMatrix;

static void build_palm(void) {
    float m[4][4];
    bzero(m, sizeof(m));
    m[0][0] = m[1][1] = m[2][2] = 1.0f / PALM_UNIT;
    m[3][3] = 1.0f;
    guMtxF2L(m, &sPalmMatrix);
    sNext = sPalmVertices;
    sCommand = sPalmBark;
    build_palm_bark();
    sCommand = sPalmLeaves;
    build_palm_leaves();
    paint_palm_leaf();
}

static Gfx* sPalm = NULL; // the game's list of the palm being drawn

// Before the game draws one part of a terrain model (see terrain_trees_begin). TRUE = it is a palm, which gets a list with no
// pictures. The next parts may use the vertices it loads.
bool terrain_palm_begin(const u32* part, u8* vertices, u8* lists, Gfx** drawn) {
    static Gfx sRest[2];
    Gfx* list = (Gfx*)(lists + part[1]);
    const Vtx* first;
    sPalm = NULL;
    if ((part[0] & (PALM_NO_LISTS | PALM_LARGE_PAGE)) || part[1] == 0 || part[2] != 0 || list[0].words.w0 >> 24 != G_VTX ||
        list[1].words.w1 != (u32)PALM_CUTOUT_ON || list[PALM_CROWN_WINDOW].words.w0 != 0xF21000B0 ||
        list[PALM_TRUNK_WINDOW + PALM_WINDOW_COMMANDS - 1].words.w0 != 0xF21800B0 || list[PALM_LIST_COMMANDS - 1].words.w0 >> 24 != G_ENDDL) {
        return FALSE;
    }
    first = (Vtx*)(vertices + (list[0].words.w1 & 0xFFFFFF));
    if (first->v.ob[0] != -96 || first->v.ob[1] != -416 || first->v.ob[2] != -160) {
        return FALSE;
    }
    sRest[0] = list[0];
    sRest[1] = list[PALM_LIST_COMMANDS - 1];
    drawn[0] = sRest;
    sPalm = list;
    return TRUE;
}

// After it. tag = for the matrix of the model.
void terrain_palm_end(u32 tag) {
    s32 i;
    if (sPalm == NULL) {
        return;
    }
    if (sNext == NULL) {
        build_palm();
    }
    recomp_interp(tag);
    gSPMatrix(D_801A90F0_1844F0++, &sPalmMatrix, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
    gSPDisplayList(D_801A90F0_1844F0++, PALM_CUTOUT_ON);
    for (i = 0; i < PALM_WINDOW_COMMANDS; i++) {
        *D_801A90F0_1844F0++ = sPalm[PALM_TRUNK_WINDOW + i];
    }
    gSPDisplayList(D_801A90F0_1844F0++, sPalmBark);
    gSPDisplayList(D_801A90F0_1844F0++, sPalmTextureOn);
    gSPDisplayList(D_801A90F0_1844F0++, sPalmLeaves);
    gDPPipeSync(D_801A90F0_1844F0++);
    gDPSetTextureImage(D_801A90F0_1844F0++, G_IM_FMT_CI, G_IM_SIZ_8b, 64, PALM_PAGE); // as the game left it
    gSPDisplayList(D_801A90F0_1844F0++, PALM_CUTOUT_OFF);
    gSPPopMatrix(D_801A90F0_1844F0++, G_MTX_MODELVIEW);
    gEXPopMatrixGroup(D_801A90F0_1844F0++, G_MTX_MODELVIEW);
    sPalm = NULL;
}
