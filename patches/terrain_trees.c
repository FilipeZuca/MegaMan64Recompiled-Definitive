#include "patches.h"
#include "misc_funcs.h"
#include "tag_helper.h"

// 3D trees (graphics menu): the trees of the terrain are flat pictures that cross each other. With the option on, the
// triangles of those pictures are left out of the display list of their terrain piece and a solid model takes their place.
// The model wraps the same picture around a trunk and layers of branches, so its colors and its silhouette are the ones of the
// original tree, with or without the HD textures.

void recomp_interp(u32 id);
bool terrain_palm_begin(const u32* part, u8* vertices, u8* lists, Gfx** drawn);
void terrain_palm_end(u32 tag);
extern Gfx* D_801A90F0_1844F0; // the display list being written
float sinf(float x);
float cosf(float x);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define GAME_FRAMES (*(u32*)0x8016281C) // drawn since the game started

#define TREE_PAGE (*(u8**)0x8017BB14) // texture page of the terrain piece being drawn (4 bit)
#define TREE_TILE_MATRIX (*(u16**)0x8017BE34) // of the terrain model being drawn, to the view (Mtx)
// Texels of the trees, the same in the page of every area that has them.
#define TREE_PAGE_HAS_TREES ((*(u32*)(TREE_PAGE + 200 * 128 + 72) & 0xFFFFFF) == 0x878787)
#define TREE_LARGE_PAGE 0x80000000 // flag of a part: its page is 256x256
// The others are 128x128, with everything at half the size. Left of the leaves the picture is clear: a page with a flat
// color there (the library's floor) has no trees.
#define TREE_SMALL_PAGE_HAS_TREES (*(u32*)(TREE_PAGE + 100 * 64 + 36) == 0x88888888 && *(TREE_PAGE + 100 * 64 + 32) == 0)
#define TREE_TILE_HALF 0x401 // in the second word of SetTile: the texture coordinates are shifted by one
#define TREE_NO_LISTS 0x8000 // another one
// Display lists the game puts around cut out pieces that have two sides, and after them.
#define TREE_CUTOUT_ON ((Gfx*)0x03000000)
#define TREE_CUTOUT_OFF ((Gfx*)0x04000000)
#define TREE_WINDOW_COMMANDS 6 // each picture starts with SetTile, sync, LoadTile, sync, SetTile, SetTileSize
#define TREE_TEXEL 64 // units of the texture coordinates in a texel (the terrain draws with a scale of a half)
#define TREE_ROWS 94 // height of the picture of a tree, in texels
#define TREE_SPLIT 47 // the picture is cut in two here, because of the size of the texture memory
#define TREE_SPLIT_HIGH 43 // or here
#define TREE_HALF 23 // from the trunk to the side of the picture

#define TREE_SIDES 16
#define TREE_SIDES_FAR 8
#define TREE_LEAVES 4.8f // half of the width of a clump of leaves, in texels
#define TREE_LEAVES_FAR 6.0f // fewer and larger ones
s32 gTreeFar = 6000, gTreeFlat = 12000; // units from the camera to the trees with less detail and to the ones that stay as the game draws them
#define TREE_VIEW 4.0f // half of the width of the view at a distance of 1, with room for the widest screens and fields of view
#define TREE_VIEW_ROOM 500 // units, for the sides of a tree
#define TREE_SHADOW_X 0.666f // length of the shadow of something 1 tall (scene_light_direction in rt64_render_context.cpp)
#define TREE_SHADOW_Z 0.534f
#define TREE_SHADOW_REACH 4500 // units from the camera that the shadow maps always cover
// The part under a lone tree, which is drawn after the tree: flags, in the woods and in the open.
#define GROUND_WOODS 0x7D080019
#define GROUND_OPEN 0x7C00001C
#define GROUND_COMMANDS 10
#define FLAT_PICTURES (*(u8**)0x800CEA24) // of the terrain that is only a flat square: 8 rows of 8, of 16x16 texels
#define TREE_SHAPES 3 // so neighbors aren't identical
#define TREE_LAYERS 5
#define TREE_TRUNK_RINGS 6
#define TREE_CLUMPS 320 // of leaves
#define CLUMP_VERTICES 10
#define CLUMP_VERTICES_FAR 6 // without the ones that stand behind the middle
#define CLUMPS_PER_LOAD 3 // the most that fit in the vertex cache
#define CLUMPS_PER_LOAD_FAR 5
#define CLUMP_COMMANDS 3 // to draw one
#define TREE_VERTICES (TREE_CLUMPS * CLUMP_VERTICES + TREE_SIDES * (TREE_LAYERS * 3 + 2 + TREE_TRUNK_RINGS))
#define TREE_SHADE 192.0f // the vertices of the pictures have this color
#define TREE_COMMANDS 400
#define TREE_UNIT 64 // the models are in 1/64ths of a texel
#define TREE_CAMERA_ROOM 24 // units between the leaves and the camera
#define TREE_MATRICES 512
#define TREE_PARTS 1024
#define TREES_PER_PART 6
#define TREE_LIST_POOL 16384

#define WALL_PICTURE 2 // the first picture of a forest wall
#define WALL_DEPTH (5 * 256) // a texel to the front of a wall, in 1/256ths of a game unit: it can't reach where one walks
#define WALL_DEPTH_STEPS 8
#define WALL_SHADE 195 // of the wall behind its trees, of 255. It fades out from WALL_FADE to gTreeFlat
#define WALL_FADE 7000 // units from the camera

s32 gTrees = -1; // live switch (tools/re/poke.py): -1 = as the menu says
s32 gTreesLog = 0;
static s32 sPageScale = 1; // of the part being drawn: 2 = its page is a small one

// The pictures in the page. Each one has its trunk in the middle, and half of it is enough to wrap the model. The last two are
// the trees in the front of the forest walls: the wall stays there, darker, and each of its trees gets a model.
typedef struct {
    s16 left;
    s16 center; // twice the texel
    s16 right;
    s16 top;
    float bottom; // row of the end of the leaves
} TreePicture;

static const TreePicture sPictures[] = {
    { 176, 399, 223, 160, 86.0f },
    { 128, 303, 175, 160, 80.0f },
    { 128, 318, 191, 1, 77.5f },
    { 191, 451, 254, 1, 77.5f },
};

#define TREE_PICTURES 4
#define TREE_KINDS (TREE_SHAPES * 2) // the second half are the same shapes with less detail
#define TREE_MODELS (TREE_PICTURES * 2 * 2 * TREE_KINDS)

typedef struct {
    s16 x, y, z; // of the foot of the trunk, in the terrain piece
    s16 width, height; // of a texel, in 1/256ths of a game unit
    s16 depth; // the same, to the front and to the back
    s16 alongX, alongZ; // where the right side of the picture is, 4096 = 1
    u8 halves; // 1 = upper, 2 = lower
    u8 side[2]; // for each half, 1 = the picture was loaded from the trunk to the right, 0 = to the left
    u8 high; // cut at TREE_SPLIT_HIGH
    u8 picture;
    Gfx* window[2]; // commands that load each half of the picture
} Tree;

typedef struct {
    Gfx* list; // of the game
    u32 sum; // of what is in it
    Gfx* rest; // the same list without the trees, NULL if there are none
    s32 count;
    Tree trees[TREES_PER_PART];
} TreePart;

static TreePart sParts[TREE_PARTS];
static s32 sPartCount = 0;
static Gfx sListPools[2][TREE_LIST_POOL]; // the frame being drawn can still need the lists and matrices of one while the other fills
static Gfx* sListPool = sListPools[0];
static s32 sListPoolUsed = 0;
static Mtx sMatrixPools[2][TREE_MATRICES];
static Mtx* sMatrices = sMatrixPools[0];
static Tree sPlaces[TREE_MATRICES]; // the trees that the matrices are for
static u8 sSizes[TREE_MATRICES];
static s32 sMatrixCount = 0;
static TreePart* sDrawnParts[2]; // the two lists of the part being drawn
static Tree sTrees[TREES_PER_PART * 2]; // of the part being drawn
static s32 sTreeCount;
static u32 sTileTag; // of the terrain model being drawn
static s32 sTileTrees; // drawn of it so far
static bool sTileShadow; // they cast one
static s32 sDrawn = FALSE;

// A layer of branches, as the picture shows it: rows from the top and, at three of them, texels from the trunk to the leaves.
typedef struct {
    float from, shoulder, middle, to;
    float shoulderRadius, middleRadius, edgeRadius;
} TreeLayer;

static const TreeLayer sLayers[TREE_PICTURES][TREE_LAYERS] = {
    {
        { 16.0f, 17.5f, 20.5f, 24.5f, 5.5f, 8.2f, 10.5f },
        { 25.0f, 26.5f, 33.0f, 39.0f, 12.0f, 14.5f, 15.8f },
        { 40.0f, 41.2f, 42.6f, 51.0f, 16.8f, 17.2f, 18.6f },
        { 52.0f, 53.4f, 62.0f, 69.5f, 20.0f, 22.0f, 21.6f },
        { 70.5f, 72.0f, 76.5f, 81.0f, 20.6f, 20.6f, 17.4f },
    },
    {
        { 0.0f, 2.0f, 8.0f, 15.0f, 5.5f, 10.5f, 10.8f },
        { 16.0f, 17.6f, 25.0f, 32.0f, 13.5f, 16.8f, 16.4f },
        { 33.0f, 34.4f, 40.0f, 46.0f, 17.6f, 20.2f, 19.4f },
        { 47.0f, 48.4f, 56.0f, 63.0f, 21.8f, 23.0f, 21.8f },
        { 64.0f, 65.4f, 70.5f, 75.5f, 20.8f, 21.2f, 17.4f },
    },
    {
        { -1.5f, 0.2f, 7.0f, 15.0f, 5.0f, 7.8f, 9.2f },
        { 16.0f, 17.4f, 22.0f, 28.0f, 10.2f, 12.6f, 14.6f },
        { 29.0f, 30.4f, 36.0f, 43.0f, 15.2f, 17.4f, 18.0f },
        { 44.0f, 45.4f, 52.0f, 59.0f, 18.6f, 19.6f, 21.2f },
        { 60.0f, 61.4f, 67.0f, 73.0f, 21.2f, 20.6f, 17.0f },
    },
    {
        { -3.0f, -1.2f, 4.5f, 12.0f, 6.4f, 9.2f, 10.8f },
        { 13.0f, 14.4f, 21.0f, 28.0f, 11.8f, 14.4f, 17.0f },
        { 29.0f, 30.4f, 36.0f, 43.0f, 17.6f, 19.4f, 20.0f },
        { 44.0f, 45.4f, 52.0f, 59.0f, 20.4f, 21.6f, 22.4f },
        { 60.0f, 61.4f, 67.0f, 73.0f, 22.4f, 21.6f, 17.0f },
    },
};

typedef struct {
    bool built;
    Vtx vertices[TREE_VERTICES];
    Gfx lists[2][TREE_COMMANDS]; // of each half
    Gfx leaves[(TREE_CLUMPS / CLUMPS_PER_LOAD + 1) * (1 + CLUMPS_PER_LOAD * CLUMP_COMMANDS) + 1];
} TreeModel;

static TreeModel sModels[TREE_MODELS];
static u32 sFrameBuilt; // the last frame that built one of them

// A clump of leaves: a piece of the skin of the tree, bent around it.
typedef struct {
    float row, angle, radius; // of its middle
    float size; // from the middle to a side
    float lean; // how much its lower end stands out, in texels per texel
    float drop; // rows per texel
    float turn; // the same for one of its sides
    float rollC, rollS;
} TreeClump;

// The model being built.
static struct {
    Vtx* vertex; // the next free one
    Gfx* lists[2];
    s32 center, sign; // of the picture, in units of the texture coordinates
    s32 picture;
    s32 split; // row
    s32 seed, sides, clumpVertices, clumpsPerLoad;
    float lastShown; // row of the picture at the last ring
    Gfx* leaves;
    TreeClump clumps[TREE_CLUMPS];
    s32 clumpCount;
    float bodyRow[TREE_LAYERS * 3 + 1], bodyRadius[TREE_LAYERS * 3 + 1]; // of the rings of the body
    s32 bodyRings;
} sBuild;

static u32 tree_random(u32 x) {
    x = (x ^ (x >> 15)) * 0x2C1B3C6D;
    x = (x ^ (x >> 12)) * 0x297A2D39;
    return x ^ (x >> 15);
}

static float tree_noise(u32 x) { // -1 to 1
    return (float)(tree_random(x) & 0xFFFF) / 32768.0f - 1.0f;
}

// How far the leaves go at a row of a layer.
static float leaf_radius(const TreeLayer* layer, float row) {
    if (row < layer->middle) {
        float t = (row - layer->shoulder) / (layer->middle - layer->shoulder);
        return layer->shoulderRadius + (t < 0.0f ? 0.0f : t) * (layer->middleRadius - layer->shoulderRadius);
    }
    return layer->middleRadius + (row - layer->middle) / (layer->to - layer->middle) * (layer->edgeRadius - layer->middleRadius);
}

// Adds a vertex at a height (in rows), an angle and a distance from the trunk, which shows the texel of the picture that is
// that far from its trunk in that row.
static void add_vertex(float row, float angle, float radius, float texel, float shown, float light) {
    Vtx* v = sBuild.vertex++;
    float c = cosf(angle), s = sinf(angle);
    // The light comes from where the shadows of the game's effects expect it (rt64_render_context.cpp).
    s32 shade = (s32)(light * (1.0f + 0.12f * (0.78f * c + 0.625f * s)) * TREE_SHADE);
    v->v.ob[0] = (s16)(radius * c * TREE_UNIT);
    v->v.ob[1] = (s16)((row - TREE_ROWS) * TREE_UNIT);
    v->v.ob[2] = (s16)(radius * s * TREE_UNIT);
    v->v.flag = 0;
    v->v.tc[0] = (s16)(sBuild.center + (s32)(sBuild.sign * texel * TREE_TEXEL));
    v->v.tc[1] = (s16)((sPictures[sBuild.picture].top + shown) * TREE_TEXEL);
    v->v.cn[0] = v->v.cn[1] = v->v.cn[2] = shade > 254 ? 254 : shade;
    v->v.cn[3] = 255;
}

// Joins the last two rings of vertices.
static void join_rings(s32 half) {
    s32 i;
    gSPVertex(sBuild.lists[half]++, sBuild.vertex - sBuild.sides * 2, sBuild.sides * 2, 0);
    for (i = 0; i < sBuild.sides; i++) {
        s32 next = (i + 1) % sBuild.sides;
        if (i & 1) { // so both sides of a ridge are alike
            gSP2Triangles(sBuild.lists[half]++, i, next, sBuild.sides + next, 0, i, sBuild.sides + next, sBuild.sides + i, 0);
        } else {
            gSP2Triangles(sBuild.lists[half]++, i, next, sBuild.sides + i, 0, next, sBuild.sides + next, sBuild.sides + i, 0);
        }
    }
}

static float side_angle(s32 side) {
    return (float)side * (2.0f * M_PI) / (float)sBuild.sides;
}

// A ring of the body, which shows the picture between the leaves.
static void add_ring(float row, float radius, float shown, float light) {
    float inner = shown > sPictures[sBuild.picture].bottom - 9.0f ? 9.0f : 0.0f; // out of the branches of the trunk
    float texel = radius - 1.0f > inner ? radius - 1.0f : inner; // short of the transparent texels
    s32 i;
    for (i = 0; i < sBuild.sides; i++) {
        // From the trunk to the side of the picture and back all around the tree: about a texel for a texel.
        s32 step = i & 3;
        add_vertex(row, side_angle(i), radius, inner + (texel - inner) * (float)(step == 3 ? 1 : step) * 0.5f, shown, light);
    }
    if (sBuild.bodyRings > 0) {
        join_rings(shown <= sBuild.split && sBuild.lastShown <= sBuild.split ? 0 : 1);
    }
    sBuild.lastShown = shown;
    sBuild.bodyRow[sBuild.bodyRings] = row;
    sBuild.bodyRadius[sBuild.bodyRings++] = radius;
}

static float body_radius(float row) {
    s32 i;
    for (i = 1; i < sBuild.bodyRings; i++) {
        if (row < sBuild.bodyRow[i]) {
            float t = (row - sBuild.bodyRow[i - 1]) / (sBuild.bodyRow[i] - sBuild.bodyRow[i - 1]);
            return sBuild.bodyRadius[i - 1] + (t < 0.0f ? 0.0f : t) * (sBuild.bodyRadius[i] - sBuild.bodyRadius[i - 1]);
        }
    }
    return 0.0f; // under it
}

// The leaves: four clumps, from the light ones at the top of a layer to the dark ones under it, painted with the greens of
// the palette of the pictures (5 to 12, from light to dark; 0 is transparent).
#define LEAVES_SIZE 64
#define CLUMP_SIZE 32
#define CLUMP_LEAVES 60
static u64 sLeaves[LEAVES_SIZE * LEAVES_SIZE / 16];
static u64 sWallLeaves[LEAVES_SIZE * LEAVES_SIZE / 16];

static void paint_leaves(void) {
    static const u8 wall[16] = { 0, 1, 2, 3, 4, 4, 5, 5, 6, 6, 7, 10, 13, 13, 14, 15 }; // the same greens in the palette of the walls
    static const float greens[4] = { 5.6f, 7.1f, 8.9f, 10.0f };
    u8* texels = (u8*)sLeaves;
    s32 clump, leaf, x, y;
    for (clump = 0; clump < 4; clump++) {
        for (leaf = 0; leaf < CLUMP_LEAVES; leaf++) { // each one lies on the ones above it
            u32 seed = clump * 256 + leaf * 4 + 7;
            float down = ((float)leaf + 0.5f) / CLUMP_LEAVES;
            float bulge = (down - 0.52f) / 0.62f;
            float centerX = 16.0f + tree_noise(seed + 1) * 11.5f * __builtin_sqrtf(1.0f - bulge * bulge);
            float centerY = 4.0f + down * 23.0f + tree_noise(seed) * 1.5f;
            float radius = 2.9f + 0.7f * tree_noise(seed + 2);
            bool middle = leaf == 0; // behind all the others, so there are no holes
            float green = greens[clump] + 1.7f * (down - 0.45f) + 0.6f * tree_noise(seed + 3);
            for (y = 1; y < CLUMP_SIZE - 1; y++) {
                for (x = 1; x < CLUMP_SIZE - 1; x++) {
                    float dx = ((float)x - centerX) / radius, dy = ((float)y - centerY) / (radius * 0.8f);
                    if (middle) {
                        dx = ((float)x - 16.0f) / 9.0f;
                        dy = ((float)y - 16.0f) / 9.0f;
                    }
                    if (dx * dx + dy * dy <= 1.0f) {
                        s32 color = (s32)(green + (dy > 0.35f ? 1.5f : (dy < -0.4f ? -0.1f : 0.5f)));
                        s32 at = ((clump >> 1) * CLUMP_SIZE + y) * LEAVES_SIZE + (clump & 1) * CLUMP_SIZE + x;
                        color = color < 5 ? 5 : (color > 12 ? 12 : color);
                        texels[at >> 1] = at & 1 ? (texels[at >> 1] & 0xF0) | color : (texels[at >> 1] & 0x0F) | color << 4;
                    }
                }
            }
        }
    }
    for (x = 0; x < LEAVES_SIZE * LEAVES_SIZE / 2; x++) {
        ((u8*)sWallLeaves)[x] = wall[texels[x] >> 4] << 4 | wall[texels[x] & 15];
    }
}

static Gfx sLeavesOn[] = {
    gsDPSetTile(G_IM_FMT_CI, G_IM_SIZ_8b, LEAVES_SIZE / 16, 0, G_TX_LOADTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPLoadSync(),
    gsDPLoadTile(G_TX_LOADTILE, 0, 0, (LEAVES_SIZE / 2 - 1) << 2, (LEAVES_SIZE - 1) << 2),
    gsDPPipeSync(),
    gsDPSetTile(G_IM_FMT_CI, G_IM_SIZ_4b, LEAVES_SIZE / 16, 0, G_TX_RENDERTILE, 0, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOLOD),
    gsDPSetTileSize(G_TX_RENDERTILE, 0, 0, (LEAVES_SIZE - 1) << 2, (LEAVES_SIZE - 1) << 2),
    gsSPEndDisplayList(),
};

#define CLUMP_REACH 1.2f // square of the distance from the middle of a clump to its last leaves, in sizes

// How far from the trunk the point of a clump is that is across and down from its middle.
static float clump_radius(const TreeClump* clump, float across, float down) {
    return clump->radius + down * clump->lean + across * clump->turn;
}

static float angle_between(const TreeClump* a, const TreeClump* b) {
    float angle = a->angle - b->angle;
    return angle > M_PI ? angle - 2.0f * M_PI : (angle < -M_PI ? angle + 2.0f * M_PI : angle);
}

// Moves a clump out until it lies on the body and on all the clumps before it, so none of them cut each other. Returns how far
// its upper end is from what is under it then.
static float rest_clump(TreeClump* clump) {
    float gap = 0.25f + clump->size * clump->size / (8.0f * (clump->radius < 3.5f ? 3.5f : clump->radius)); // its three columns aren't quite round
    const TreeClump* near[TREE_CLUMPS];
    float push = -99.0f, end = -99.0f;
    s32 count = 0, i, x, y;
    for (i = 0; i < sBuild.clumpCount; i++) {
        const TreeClump* under = &sBuild.clumps[i];
        if (ABS(clump->row - under->row) < (clump->size + under->size) * 1.1f &&
            ABS(angle_between(clump, under)) < clump->size * 1.1f / clump->radius + under->size * 1.1f / under->radius) {
            near[count++] = under;
        }
    }
    for (y = -4; y <= 4; y++) {
        for (x = -4; x <= 4; x++) {
            float across = (float)x * 0.27f, down = (float)y * 0.27f, row, radius;
            if (across * across + down * down > CLUMP_REACH) {
                continue;
            }
            across *= clump->size;
            down *= clump->size;
            row = clump->row + down * clump->drop;
            radius = body_radius(row);
            for (i = 0; i < count; i++) {
                const TreeClump* under = near[i];
                float a = (angle_between(clump, under) + across / clump->radius) * under->radius, d = (row - under->row) / under->drop;
                if (a * a + d * d < CLUMP_REACH * under->size * under->size && clump_radius(under, a, d) > radius) {
                    radius = clump_radius(under, a, d);
                }
            }
            radius += gap - clump_radius(clump, across, down);
            push = radius > push ? radius : push;
            if (y < -2) {
                end = radius > end ? radius : end;
            }
        }
    }
    clump->radius += push;
    return push - end;
}

// Finds a place for a clump where its upper end isn't in the air: its lower end stands out more, or it goes up a bit.
static bool lay_clump(TreeClump* clump) {
    TreeClump best;
    float least = 99.0f;
    s32 tries;
    for (tries = 0; tries < 6 && least > 0.2f; tries++) {
        TreeClump moved = *clump;
        float air;
        moved.lean += 0.07f * (float)tries;
        moved.lean = moved.lean > 0.92f ? 0.92f : moved.lean;
        moved.drop = __builtin_sqrtf(1.0f - moved.lean * moved.lean);
        moved.row -= 0.25f * (float)tries;
        air = rest_clump(&moved);
        if (air < least) {
            least = air;
            best = moved;
        }
    }
    *clump = best;
    return least < 0.7f;
}

#define CLUMP_DEPTH 1.8f // texels

// s and t are in halves of the picture of the leaves.
static void add_clump_vertex(const TreeClump* clump, float x, float y, float depth, s32 leaves, float s, float t, float light) {
    float across = x * clump->rollC - y * clump->rollS, down = x * clump->rollS + y * clump->rollC;
    Vtx* v = sBuild.vertex;
    add_vertex(clump->row + down * clump->drop, clump->angle + across / clump->radius, clump_radius(clump, across, down) - depth, 0.0f, 0.0f, light);
    v->v.tc[0] = (s16)(((float)((leaves & 1) * 2) + s) * (CLUMP_SIZE * TREE_TEXEL / 2));
    v->v.tc[1] = (s16)(((float)(leaves & 2) + t) * (CLUMP_SIZE * TREE_TEXEL / 2));
}

// Adds a clump, with a picture of the leaves.
static void add_clump(TreeClump* clump, s32 leaves, bool mirrored, float light) {
    s32 i;
    sBuild.clumps[sBuild.clumpCount++] = *clump;
    for (i = 0; i < 6; i++) {
        s32 column = i % 3, line = i / 3;
        add_clump_vertex(clump, (float)(column - 1) * clump->size, (float)(line * 2 - 1) * clump->size, 0.0f, leaves,
                         mirrored ? 2 - column : column, line * 2, light);
    }
    // From the side there would be a gap between the leaves and what they lie on, so more leaves stand behind the middle.
    for (i = 0; i < sBuild.clumpVertices - 6; i++) {
        add_clump_vertex(clump, 0.0f, (i & 2 ? 0.4f : -0.8f) * clump->size, i & 1 ? CLUMP_DEPTH : 0.0f, leaves, i & 1 ? 1.4f : 0.7f, i & 2 ? 1.4f : 0.5f, light);
    }
}

static void flush_leaves(s32 count) {
    s32 i;
    gSPVertex(sBuild.leaves++, sBuild.vertex - count * sBuild.clumpVertices, count * sBuild.clumpVertices, 0);
    for (i = 0; i < count * sBuild.clumpVertices; i += sBuild.clumpVertices) {
        gSP2Triangles(sBuild.leaves++, i, i + 1, i + 3, 0, i + 1, i + 4, i + 3, 0);
        gSP2Triangles(sBuild.leaves++, i + 1, i + 2, i + 4, 0, i + 2, i + 5, i + 4, 0);
        if (sBuild.clumpVertices == CLUMP_VERTICES) {
            gSP2Triangles(sBuild.leaves++, i + 6, i + 7, i + 8, 0, i + 7, i + 9, i + 8, 0);
        }
    }
}

typedef struct {
    float at; // rows from the top of the layer (or from its end, below 0)
    float out; // from the outline of the picture, in texels
    float lean;
    s32 leaves;
} TreeLeavesRow;

static void add_leaves_row(const TreeLayer* layer, const TreeLeavesRow* leaves, float size, float spacing, float light) {
    float row = leaves->at < 0.0f ? layer->to + leaves->at : (leaves->at > 0.0f ? layer->from + leaves->at : (layer->from + layer->to) * 0.5f);
    float radius = leaf_radius(layer, row) + leaves->out - (size > TREE_LEAVES ? 0.6f * (size - TREE_LEAVES) : 0.0f); // the same outline
    s32 count = (s32)(M_PI * radius / (size * spacing) + 1.0f) * 2;
    s32 i;
    for (i = 0; i < count && sBuild.clumpCount < TREE_CLUMPS; i++) {
        u32 seed = sBuild.seed + 1024 + (s32)(row * 4.0f) * 256 + i * 8;
        s32 place = i * 2 - (i * 2 >= count ? count - 1 : 0); // every other one first, then the rest on them
        float roll = 0.45f * tree_noise(seed + 6);
        TreeClump clump;
        if (sBuild.picture >= WALL_PICTURE && sinf(((float)place + 0.5f) * 2.0f * M_PI / (float)count) > 0.4f) {
            continue; // behind the wall
        }
        clump.row = row + 1.1f * tree_noise(seed + 3);
        clump.angle = ((float)place + 0.35f * tree_noise(seed)) * 2.0f * M_PI / (float)count;
        clump.radius = radius;
        clump.size = size * (1.0f + 0.18f * tree_noise(seed + 1));
        clump.lean = leaves->lean + 0.08f * tree_noise(seed + 5);
        clump.drop = __builtin_sqrtf(1.0f - clump.lean * clump.lean);
        clump.turn = 0.12f * tree_noise(seed + 7);
        clump.rollC = cosf(roll);
        clump.rollS = sinf(roll);
        if (!lay_clump(&clump)) {
            continue;
        }
        add_clump(&clump, leaves->leaves + (tree_noise(seed + 2) > 0.7f), seed >> 3 & 1, light);
        if (sBuild.clumpCount % sBuild.clumpsPerLoad == 0) {
            flush_leaves(sBuild.clumpsPerLoad);
        }
    }
}

// Covers a layer with leaves, from the lowest ones to the ones that lie on them.
static void add_leaves(s32 index, float size) {
    static const TreeLeavesRow rows[3] = {
        { -2.4f, -0.8f, 0.36f, 2 },
        { 0.0f, -0.8f, 0.34f, 1 }, // halfway
        { 2.6f, -1.0f, 0.36f, 0 },
    };
    static const TreeLeavesRow top[3] = {
        { -1.4f, -1.0f, 0.40f, 2 },
        { 0.0f, -1.2f, 0.50f, 1 },
        { 2.0f, -1.6f, 0.68f, 0 },
    };
    s32 i;
    const TreeLayer* layer = &sLayers[sBuild.picture][index];
    for (i = 0; i < 3; i++) {
        if (index == 0) { // it is small, and smaller at its tip
            size = i == 2 ? 2.8f : 1.0f + 0.2f * (layer->to - layer->from);
        }
        // Closer together at the end of the last layer, where the trunk would show between them.
        add_leaves_row(layer, index == 0 ? &top[i] : &rows[i], size, index == TREE_LAYERS - 1 && i == 0 ? 0.9f : 1.25f, 1.05f - 0.02f * (float)index);
    }
}

// The trunk of the picture: straight, with branches that open under the leaves and roots at the ground. It has four faces
// that show the whole picture each, and the corners are where the crossed pictures had their sides.
typedef struct {
    float row; // the ones of the first three rings are from the end of the leaves
    float corner, groove, face; // radii: at the corners, in the middle of the faces and between them
    float side; // texel shown at the corners
    float shown, light;
} TreeTrunkRing;

static const TreeTrunkRing sTrunk[TREE_TRUNK_RINGS] = {
    { -0.8f, 7.4f, 4.2f, 5.0f, 4.4f, 5.0f, 0.78f },
    { 2.4f, 5.4f, 3.6f, 4.3f, 3.8f, 5.6f, 0.78f },
    { 5.4f, 4.5f, 3.4f, 3.9f, 3.6f, 6.8f, 0.96f },
    { TREE_ROWS - 3.0f, 4.3f, 3.4f, 3.9f, 3.6f, TREE_ROWS - 3.0f, 1.08f },
    { TREE_ROWS - 1.4f, 5.3f, 3.7f, 4.4f, 3.9f, TREE_ROWS - 1.4f, 1.08f },
    { TREE_ROWS + 0.4f, 7.6f, 4.2f, 5.6f, 4.6f, TREE_ROWS + 0.2f, 1.00f },
};

static float trunk_radius(const TreeTrunkRing* ring, s32 side) {
    s32 step = side * (TREE_SIDES / sBuild.sides) & 3;
    float size = 1.0f + 0.12f * tree_noise(sBuild.seed + 3072 + side / (sBuild.sides / 4)); // no two roots are the same
    return step == 0 ? ring->corner * size : (step == 2 ? ring->face : ring->groove);
}

static void add_trunk(float top) {
    s32 ring, i;
    for (ring = 0; ring < TREE_TRUNK_RINGS; ring++) {
        const TreeTrunkRing* r = &sTrunk[ring];
        float start = ring < 3 ? top : 0.0f;
        for (i = 0; i < sBuild.sides; i++) {
            s32 step = i * (TREE_SIDES / sBuild.sides) & 3;
            add_vertex(start + r->row, side_angle(i), trunk_radius(r, i), step == 0 ? r->side : (step == 2 ? 0.0f : 0.5f * r->side), start + r->shown,
                       r->light * (step & 1 ? 0.90f : 1.0f));
        }
        if (ring > 0) {
            join_rings(1);
        }
    }
}

static void build_tree(TreeModel* model, s32 picture, s32 side, s32 high, s32 kind) {
    const TreeLayer* layers = sLayers[picture];
    const TreeLayer* last = &layers[TREE_LAYERS - 1];
    s32 i;
    sBuild.vertex = model->vertices;
    sBuild.lists[0] = model->lists[0];
    sBuild.lists[1] = model->lists[1];
    sBuild.picture = picture;
    sBuild.center = sPictures[picture].center * (TREE_TEXEL / 2);
    sBuild.sign = side ? 1 : -1;
    sBuild.split = high ? TREE_SPLIT_HIGH : TREE_SPLIT;
    sBuild.seed = kind % TREE_SHAPES * 4096;
    sBuild.sides = kind < TREE_SHAPES ? TREE_SIDES : TREE_SIDES_FAR;
    sBuild.clumpVertices = kind < TREE_SHAPES ? CLUMP_VERTICES : CLUMP_VERTICES_FAR;
    sBuild.clumpsPerLoad = kind < TREE_SHAPES ? CLUMPS_PER_LOAD : CLUMPS_PER_LOAD_FAR;
    sBuild.leaves = model->leaves;
    sBuild.clumpCount = 0;
    sBuild.bodyRings = 0;
    add_ring(layers[0].from - 1.5f, 0.0f, layers[0].from + 1.0f, 1.0f); // its tip comes out of the leaves
    for (i = 0; i < TREE_LAYERS; i++) {
        const TreeLayer* layer = &layers[i];
        bool cut = layer->from + 2.0f < sBuild.split && sBuild.split < layer->to - 1.5f;
        float middle = cut ? sBuild.split : layer->middle;
        float under = i == 0 ? 1.4f : 2.2f; // the leaves
        add_ring(layer->shoulder, layer->shoulderRadius - under, layer->shoulder, 1.0f);
        add_ring(middle, leaf_radius(layer, middle) - under, middle, 1.0f);
        add_ring(layer->to - (i == TREE_LAYERS - 1 ? 1.5f : 0.0f), layer->edgeRadius - under - 0.2f, layer->to - 0.5f, 0.95f);
    }
    for (i = 0; i < sBuild.sides; i++) { // to the branches of the trunk
        add_vertex(last->to + sTrunk[0].row, side_angle(i), trunk_radius(&sTrunk[0], i), 9.0f, last->to - 4.0f, 0.75f);
    }
    join_rings(1);
    for (i = TREE_LAYERS - 1; i >= 0; i--) {
        add_leaves(i, kind < TREE_SHAPES ? TREE_LEAVES : TREE_LEAVES_FAR);
    }
    if (sBuild.clumpCount % sBuild.clumpsPerLoad != 0) {
        flush_leaves(sBuild.clumpCount % sBuild.clumpsPerLoad);
    }
    gSPEndDisplayList(sBuild.leaves++);
    add_trunk(last->to);
    gSPEndDisplayList(sBuild.lists[0]++);
    gSPEndDisplayList(sBuild.lists[1]++);
    if (gTreesLog) {
        recomp_printf("[tree] model %d%d%d%d: %d vertices, %d + %d commands, %d clumps\n", picture, side, high, kind, sBuild.vertex - model->vertices,
                      sBuild.lists[0] - model->lists[0], sBuild.lists[1] - model->lists[1], sBuild.clumpCount);
    }
}

static TreeModel* tree_model(s32 picture, s32 side, s32 high, s32 kind) {
    static bool sPainted = FALSE;
    TreeModel* model = &sModels[picture + TREE_PICTURES * (side + 2 * (high + 2 * kind))];
    if (!sPainted) {
        paint_leaves();
        sPainted = TRUE;
    }
    if (!model->built && sFrameBuilt == GAME_FRAMES) { // building many at once would stop the game for a moment: another shape stands in
        s32 i;
        for (i = 0; i < TREE_KINDS; i++) {
            TreeModel* other = &sModels[picture + TREE_PICTURES * (side + 2 * (high + 2 * ((kind + i) % TREE_KINDS)))];
            if (other->built) {
                return other;
            }
        }
    }
    if (!model->built) {
        build_tree(model, picture, side, high, kind);
        model->built = TRUE;
        sFrameBuilt = GAME_FRAMES;
    }
    return model;
}

// Which tree a loaded piece of the page belongs to, or -1. Sets the half of the picture (0 = upper).
static s32 tree_picture(const Gfx* window, s32* half) {
    u32 start = window[TREE_WINDOW_COMMANDS - 1].words.w0, end = window[TREE_WINDOW_COMMANDS - 1].words.w1;
    s32 left = ((start >> 14) & 0x3FF) * sPageScale, top = ((start >> 2) & 0x3FF) * sPageScale;
    s32 right = ((end >> 14) & 0x3FF) * sPageScale, bottom = ((end >> 2) & 0x3FF) * sPageScale;
    s32 i;
    if (gTreesLog) {
        recomp_printf("[tree] window %d-%d x %d-%d\n", left, right, top, bottom);
    }
    for (i = 0; i < TREE_PICTURES; i++) {
        s32 row = top - sPictures[i].top; // some pieces start above the tree
        if (left >= sPictures[i].left - 4 && right <= sPictures[i].right + 1 && right - left >= 20 && row >= -9 && row < TREE_ROWS) {
            *half = row >= TREE_SPLIT_HIGH - 2;
            return i;
        }
    }
    return -1;
}

// Adds a tree to a part, or half of the picture to one that it has.
static void note_tree(TreePart* part, Tree* tree, s32 picture, s32 half, Gfx* window) {
    s32 i;
    for (i = 0; i < part->count; i++) {
        Tree* other = &part->trees[i];
        if (other->picture == picture && ABS(other->x - tree->x) < 32 && ABS(other->z - tree->z) < 32) {
            break;
        }
    }
    if (i == TREES_PER_PART) {
        return;
    }
    if (i == part->count) {
        part->count++;
        tree->picture = picture;
        part->trees[i] = *tree;
    }
    if (!(part->trees[i].halves & (1 << half))) {
        u32 start = window[TREE_WINDOW_COMMANDS - 1].words.w0, end = window[TREE_WINDOW_COMMANDS - 1].words.w1;
        part->trees[i].halves |= 1 << half;
        part->trees[i].window[half] = window;
        // Any piece that reaches the right side of the picture has its right half.
        part->trees[i].side[half] = (s32)((end >> 14) & 0x3FF) * sPageScale >= sPictures[picture].right - 3;
        part->trees[i].high = (s32)(((half ? start : end) >> 2) & 0x3FF) * sPageScale < sPictures[picture].top + (TREE_SPLIT + TREE_SPLIT_HIGH) / 2;
    }
}

static void add_tree(TreePart* part, Vtx** corners, s32 picture, s32 half, Gfx* window) {
    s32 a, b, i;
    s32 center = sPictures[picture].center * (TREE_TEXEL / 2);
    Tree tree;
    bool level = FALSE, upright = FALSE;
    bzero(&tree, sizeof(tree)); // = { 0 } would call memset, which the game doesn't have
    for (i = 0; i < 3; i++) {
        s32 ds, dt;
        a = i;
        b = (i + 1) % 3;
        ds = (corners[b]->v.tc[0] - corners[a]->v.tc[0]) * sPageScale;
        dt = (corners[b]->v.tc[1] - corners[a]->v.tc[1]) * sPageScale;
        if (ABS(dt) < 2 * TREE_TEXEL && ABS(ds) > 16 * TREE_TEXEL) { // the level side tells where the trunk is
            float t = (float)(center - corners[a]->v.tc[0] * sPageScale) / (float)ds;
            float dx = corners[b]->v.ob[0] - corners[a]->v.ob[0], dz = corners[b]->v.ob[2] - corners[a]->v.ob[2];
            tree.x = (s16)(corners[a]->v.ob[0] + t * dx);
            tree.z = (s16)(corners[a]->v.ob[2] + t * dz);
            tree.width = (s16)(256.0f * TREE_TEXEL * __builtin_sqrtf(dx * dx + dz * dz) / (float)ABS(ds));
            level = TRUE;
        } else if (ABS(ds) < 2 * TREE_TEXEL && ABS(dt) > 16 * TREE_TEXEL) { // and the upright one where the ground is
            float perRow = (float)TREE_TEXEL * (float)(corners[b]->v.ob[1] - corners[a]->v.ob[1]) / (float)dt;
            tree.y = (s16)(corners[a]->v.ob[1] + perRow * ((float)(sPictures[picture].top + TREE_ROWS) - (float)(corners[a]->v.tc[1] * sPageScale) / TREE_TEXEL));
            tree.height = (s16)(256.0f * perRow);
            upright = TRUE;
        }
    }
    if (level && upright) {
        tree.depth = tree.width;
        tree.alongX = 4096;
        note_tree(part, &tree, picture, half, window);
    }
}

// The tree in a piece of a forest wall, which can have any direction and follow a slope.
static void add_wall_tree(TreePart* part, Vtx** corners, s32 picture, s32 half, Gfx* window) {
    float s[3], t[3], across[3], down[3], foot[3], area, length, toS, toT;
    Tree tree;
    s32 i;
    for (i = 0; i < 3; i++) {
        s[i] = (float)(corners[i]->v.tc[0] * sPageScale) / TREE_TEXEL;
        t[i] = (float)(corners[i]->v.tc[1] * sPageScale) / TREE_TEXEL;
    }
    toS = (float)sPictures[picture].center * 0.5f;
    toT = (float)(sPictures[picture].top + TREE_ROWS);
    area = (s[1] - s[0]) * (t[2] - t[0]) - (s[2] - s[0]) * (t[1] - t[0]);
    if (ABS(area) < 16.0f || (s[0] < toS && s[1] < toS && s[2] < toS) || (s[0] > toS && s[1] > toS && s[2] > toS)) {
        return;
    }
    for (i = 0; i < 3; i++) { // of a texel
        float a = corners[1]->v.ob[i] - corners[0]->v.ob[i], b = corners[2]->v.ob[i] - corners[0]->v.ob[i];
        across[i] = (a * (t[2] - t[0]) - b * (t[1] - t[0])) / area;
        down[i] = (b * (s[1] - s[0]) - a * (s[2] - s[0])) / area;
        foot[i] = corners[0]->v.ob[i] + across[i] * (toS - s[0]) + down[i] * (toT - t[0]);
    }
    length = __builtin_sqrtf(across[0] * across[0] + across[2] * across[2]);
    if (length < 1.0f || down[1] < 1.0f) {
        return;
    }
    bzero(&tree, sizeof(tree));
    tree.x = (s16)foot[0];
    tree.y = (s16)foot[1];
    tree.z = (s16)foot[2];
    tree.width = (s16)(256.0f * length);
    tree.height = (s16)(256.0f * down[1]);
    tree.depth = tree.width < WALL_DEPTH ? tree.width : WALL_DEPTH;
    tree.alongX = (s16)(4096.0f * across[0] / length);
    tree.alongZ = (s16)(4096.0f * across[2] / length);
    note_tree(part, &tree, picture, half, window);
}

static Gfx* begin_wall(Gfx* out) {
    gEXPushCombineMode(out++);
    gDPSetCombineLERP(out++, TEXEL0, 0, ENVIRONMENT, 0, 0, 0, 0, TEXEL0, COMBINED, 0, SHADE, 0, 0, 0, 0, COMBINED);
    return out;
}

static Gfx* end_wall(Gfx* out) {
    gEXPopCombineMode(out++);
    return out;
}

// Copies the display list without the trees, and with the walls darker, and notes where the trees are.
static void read_part(TreePart* part, u8* vertices) {
    Vtx* loaded[32];
    Gfx* g = part->list;
    Gfx* out = &sListPool[sListPoolUsed];
    s32 picture = -1, half = 0, i;
    Gfx* window = NULL;
    bool wall = FALSE;
    part->count = 0;
    part->rest = NULL;
    for (; g->words.w0 >> 24 != G_ENDDL; g++) {
        u32 op = g->words.w0 >> 24;
        if (sListPoolUsed + (out - &sListPool[sListPoolUsed]) + TREE_WINDOW_COMMANDS + 8 >= TREE_LIST_POOL) {
            return;
        }
        if (op == G_SETTILE) {
            window = g;
            picture = tree_picture(g, &half);
            if (wall != (picture >= WALL_PICTURE)) {
                wall = !wall;
                out = wall ? begin_wall(out) : end_wall(out);
            }
            for (i = 0; (picture < 0 || wall) && i < TREE_WINDOW_COMMANDS; i++) {
                *out++ = g[i];
            }
            g += TREE_WINDOW_COMMANDS - 1;
        } else if (picture >= 0 && (op == G_TRI1 || op == G_TRI2)) {
            Vtx* corners[3];
            for (i = 0; i < 3; i++) {
                corners[i] = loaded[((g->words.w0 >> (16 - 8 * i)) & 0xFF) >> 1 & 31];
            }
            (wall ? add_wall_tree : add_tree)(part, corners, picture, half, window);
            for (i = 0; op == G_TRI2 && i < 3; i++) {
                corners[i] = loaded[((g->words.w1 >> (16 - 8 * i)) & 0xFF) >> 1 & 31];
            }
            if (op == G_TRI2) {
                (wall ? add_wall_tree : add_tree)(part, corners, picture, half, window);
            }
            if (wall) {
                *out++ = *g;
            }
        } else {
            if (op == G_VTX) {
                s32 count = (g->words.w0 >> 12) & 0xFF, first = ((g->words.w0 & 0xFF) >> 1) - count;
                for (i = 0; i < count; i++) {
                    loaded[(first + i) & 31] = (Vtx*)(vertices + (g->words.w1 & 0xFFFFFF)) + i;
                }
            }
            *out++ = *g;
        }
    }
    if (wall) {
        out = end_wall(out);
    }
    *out++ = *g;
    if (part->count > 0) {
        part->rest = &sListPool[sListPoolUsed];
        sListPoolUsed = out - sListPool;
    }
    for (i = 0; gTreesLog && i < part->count; i++) {
        Tree* t = &part->trees[i];
        recomp_printf("[tree] list %08X tree %d picture %d at %d %d %d size %d %d halves %d side %d %d high %d\n", (u32)part->list, i, t->picture,
                      t->x, t->y, t->z, t->width, t->height, t->halves, t->side[0], t->side[1], t->high);
    }
}

// The display list to draw instead of one of the lists of a part (0 or 1, one for each side of the pictures).
static Gfx* list_without_trees(u8* vertices, Gfx* list, s32 index) {
    u32 sum = 0, slot;
    Gfx* g;
    TreePart* cached;
    for (g = list; g->words.w0 >> 24 != G_ENDDL; g++) {
        sum = (sum << 5 | sum >> 27) ^ g->words.w0 ^ (g->words.w1 * 31);
        if (g->words.w0 >> 24 == G_VTX) {
            sum += *(u32*)(vertices + (g->words.w1 & 0xFFFFFF));
        }
    }
    sum ^= (u32)TREE_PAGE;
    slot = tree_random((u32)list) % TREE_PARTS;
    while (sParts[slot].list != NULL && (sParts[slot].list != list || sParts[slot].sum != sum)) {
        slot = (slot + 1) % TREE_PARTS;
    }
    cached = &sParts[slot];
    if (cached->list == NULL) {
        cached->list = list;
        cached->sum = sum;
        sPartCount++;
        read_part(cached, vertices);
    }
    if (cached->rest == NULL) {
        return list;
    }
    sDrawnParts[index] = cached;
    return cached->rest;
}

static float tile_matrix(s32 row, s32 column) {
    const u16* m = &TREE_TILE_MATRIX[row * 4 + column];
    return (float)(s32)((u32)m[0] << 16 | m[16]) / 65536.0f;
}

// Adds the pieces of a tree that are in the second list to the ones of the first.
static s32 merge_trees(Tree* trees) {
    s32 count = 0;
    s32 list, i, j, half;
    for (list = 0; list < 2; list++) {
        for (i = 0; sDrawnParts[list] != NULL && i < sDrawnParts[list]->count; i++) {
            const Tree* tree = &sDrawnParts[list]->trees[i];
            for (j = 0; j < count; j++) {
                if (trees[j].picture == tree->picture && ABS(trees[j].x - tree->x) < 32 && ABS(trees[j].z - tree->z) < 32) {
                    break;
                }
            }
            if (j == count) {
                trees[count++] = *tree;
                continue;
            }
            for (half = 0; half < 2; half++) {
                if ((tree->halves & ~trees[j].halves) & (1 << half)) {
                    trees[j].halves |= 1 << half;
                    trees[j].side[half] = tree->side[half];
                    trees[j].window[half] = tree->window[half];
                }
            }
        }
    }
    return count;
}

// Before each task of the game's drawing: the tag of the terrain model, if it is one.
void terrain_trees_task(u32 tag) {
    sTileTag = tag;
    sTileTrees = 0;
    sTileShadow = FALSE;
}

static float sCamera[3]; // in the space of the terrain model being drawn

static float camera_distance(const Tree* tree) {
    float x = sCamera[0] - tree->x, z = sCamera[2] - tree->z;
    return __builtin_sqrtf(x * x + z * z);
}

// How far the camera is in front of the wall of a tree, below 0 = behind.
static float wall_front(const Tree* tree) {
    return ((sCamera[0] - tree->x) * tree->alongZ - (sCamera[2] - tree->z) * tree->alongX) / 4096.0f;
}

// A wall that is seen from its side is only a line, and its trees would stick out of it, cut by the wall next to it. So they
// flatten as the view gets there: how much of their depth is left, in steps.
static s32 wall_depth(const Tree* tree, float distance) {
    s32 step = (s32)(wall_front(tree) / distance * 2.5f * WALL_DEPTH_STEPS) + 1;
    return step < 1 ? 1 : (step > WALL_DEPTH_STEPS ? WALL_DEPTH_STEPS : step);
}

static bool in_view(float x, float y, float z) {
    float across = x * tile_matrix(0, 0) + y * tile_matrix(1, 0) + z * tile_matrix(2, 0) + tile_matrix(3, 0);
    float deep = x * tile_matrix(0, 2) + y * tile_matrix(1, 2) + z * tile_matrix(2, 2) + tile_matrix(3, 2);
    return ABS(across) <= deep * TREE_VIEW + TREE_VIEW_ROOM;
}

// Whether a tree or its shadow can be on the screen. The walls have one side, so from behind there is nothing.
static bool tree_seen(const Tree* tree) {
    float height = recomp_get_shadows() ? tree->height * TREE_ROWS / 256.0f : 0.0f;
    if (tree->picture >= WALL_PICTURE && wall_front(tree) <= 0.0f) {
        return FALSE;
    }
    return in_view(tree->x, tree->y, tree->z) || in_view(tree->x - height * TREE_SHADOW_X, tree->y, tree->z - height * TREE_SHADOW_Z);
}

static float nearest_tree(void) {
    float nearest = 1.0e9f;
    s32 i;
    for (i = 0; i < sTreeCount; i++) {
        float distance = camera_distance(&sTrees[i]);
        nearest = distance < nearest ? distance : nearest;
    }
    return nearest;
}

// The camera got into the leaves of one of the trees.
static bool camera_in_tree(void) {
    s32 i, j;
    for (i = 0; i < sTreeCount; i++) {
        const Tree* tree = &sTrees[i];
        float row = TREE_ROWS + (sCamera[1] - tree->y) * 256.0f / tree->height;
        float x = (sCamera[0] - tree->x) / 4096.0f, z = (sCamera[2] - tree->z) / 4096.0f;
        float across = x * tree->alongX + z * tree->alongZ, deep = (z * tree->alongX - x * tree->alongZ) * tree->width / tree->depth;
        float distance = __builtin_sqrtf(across * across + deep * deep); // in a tree as deep as it is wide
        if (gTreesLog) {
            recomp_printf("[tree] camera at row %d, %d from the trunk\n", (s32)row, (s32)distance);
        }
        for (j = 0; j < TREE_LAYERS; j++) {
            const TreeLayer* layer = &sLayers[tree->picture][j];
            if (row > layer->from - 3.0f && row < layer->to + 5.0f &&
                distance < (layer->middleRadius + 2.0f) * tree->width / 256.0f + TREE_CAMERA_ROOM) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

// Plain grass in the open: the four pictures of the flat terrain around it.
#define GRASS_CORNER(x, z, s, t) {{{ x, 0, z }, 0, { (s) * TREE_TEXEL - 32, (t) * TREE_TEXEL - 32 }, { 192, 192, 192, 128 }}}
#define GRASS_PICTURE(x, z) GRASS_CORNER(x, z + 256, 0, 0), GRASS_CORNER(x + 256, z + 256, 16, 0), GRASS_CORNER(x, z, 0, 16), GRASS_CORNER(x + 256, z, 16, 16)

static Vtx sGrass[] = { GRASS_PICTURE(-256, 0), GRASS_PICTURE(0, 0), GRASS_PICTURE(-256, -256), GRASS_PICTURE(0, -256) };

static void draw_grass(void) {
    s32 i;
    gSPVertex(D_801A90F0_1844F0++, sGrass, 16, 0);
    for (i = 0; i < 4; i++) {
        s32 picture = (i & 1) + (i & 2) * 4;
        u8* texels = FLAT_PICTURES + *(u32*)(FLAT_PICTURES + 0x24 + picture * 0x10);
        gDPLoadTextureBlock_4b(D_801A90F0_1844F0++, texels, G_IM_FMT_CI, 16, 16, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        gSP2Triangles(D_801A90F0_1844F0++, i * 4, i * 4 + 3, i * 4 + 1, 0, i * 4, i * 4 + 2, i * 4 + 3, 0);
        gDPPipeSync(D_801A90F0_1844F0++);
    }
    gDPSetTextureImage(D_801A90F0_1844F0++, G_IM_FMT_CI, G_IM_SIZ_8b, 64, TREE_PAGE); // as the game left it
}

// The ground under a lone tree has a round shadow painted on it, which would show inside the one that the model casts. Returns
// the display list to draw instead of its own.
static Gfx* plain_ground(u32 part, Gfx* list) {
    u32 window = list[7].words.w0; // SetTileSize, after the vertices and the LoadTile
    Gfx* jump = D_801A90F0_1844F0;
    Gfx* plain = jump + 1;
    s32 i;
    if (list[GROUND_COMMANDS - 1].words.w0 >> 24 != G_ENDDL) {
        return list;
    }
    if (part == GROUND_OPEN ? window != 0xF2080080 : (window & 0xFFF) >= 96 << 2) { // it is plain already
        return list;
    }
    D_801A90F0_1844F0++;
    if (part == GROUND_OPEN) {
        draw_grass();
        gSPEndDisplayList(D_801A90F0_1844F0++);
    } else { // there is plain grass right below in the page
        for (i = 0; i < GROUND_COMMANDS; i++) {
            *D_801A90F0_1844F0++ = list[i];
        }
        gDPLoadTile(&plain[4], G_TX_LOADTILE, 32 << 2, 96 << 2, 47 << 2, 126 << 2);
        if (((list[7].words.w1 - window) & 0xFFF) == 32 << 2) { // it starts a texel early
            window += 1 << 14 | 1 << 2;
        }
        plain[7].words.w0 = window;
        plain[7].words.w1 = (window & 0xFFFFFF) + (30 << 14 | 30 << 2);
    }
    gSPBranchList(jump, D_801A90F0_1844F0);
    return plain;
}

void terrain_trees_begin(u32* part, u8* vertices, u8* lists, Gfx** drawn) {
// Hook in us.rev1.toml, before func_8007E8D4 draws one part of a terrain model. part = flags, then the offsets of its display
// lists in lists. Leaves in drawn the ones it must draw, the first with one sided pieces and the second with cut out ones.
    s32 i;
    sDrawn = FALSE;
    if (!(gTrees < 0 ? recomp_get_solid_trees() : gTrees) || terrain_palm_begin(part, vertices, lists, drawn)) {
        return;
    }
    if (sTileShadow && (part[0] == GROUND_WOODS || part[0] == GROUND_OPEN) && part[2] != 0) {
        drawn[1] = plain_ground(part[0], (Gfx*)(lists + part[2]));
        return;
    }
    sPageScale = part[0] & TREE_LARGE_PAGE ? 1 : 2;
    if ((part[0] & TREE_NO_LISTS) || !(sPageScale == 1 ? TREE_PAGE_HAS_TREES : TREE_SMALL_PAGE_HAS_TREES)) {
        return;
    }
    if (sListPoolUsed > TREE_LIST_POOL * 3 / 4 || sPartCount > TREE_PARTS * 3 / 4 || sMatrixCount > TREE_MATRICES * 3 / 4) {
        // Other areas filled them; what this one uses is read again.
        sListPool = sListPools[sListPool == sListPools[0]];
        sMatrices = sMatrixPools[sMatrices == sMatrixPools[0]];
        bzero(sParts, sizeof(sParts));
        bzero(sPlaces, sizeof(sPlaces));
        sListPoolUsed = sPartCount = sMatrixCount = 0;
    }
    for (i = 0; i < 2; i++) {
        sDrawnParts[i] = NULL;
        if (part[1 + i] != 0) {
            drawn[i] = list_without_trees(vertices, (Gfx*)(lists + part[1 + i]), i);
            sDrawn |= sDrawnParts[i] != NULL;
        }
    }
    sTreeCount = merge_trees(sTrees);
    sTileTrees += sTreeCount;
    for (i = 0; i < 3; i++) {
        sCamera[i] = -(tile_matrix(i, 0) * tile_matrix(3, 0) + tile_matrix(i, 1) * tile_matrix(3, 1) + tile_matrix(i, 2) * tile_matrix(3, 2));
    }
    // From the inside a model is only the back of its leaves, so the pictures come back while the camera is in one.
    if (sDrawn && (nearest_tree() > gTreeFlat || camera_in_tree())) {
        sDrawn = FALSE;
        for (i = 0; i < 2; i++) {
            drawn[i] = (Gfx*)(lists + part[1 + i]);
        }
    }
    if (sDrawn) {
        s32 shade = WALL_SHADE + (s32)((255 - WALL_SHADE) * (nearest_tree() - WALL_FADE) / (gTreeFlat - WALL_FADE));
        shade = shade < WALL_SHADE ? WALL_SHADE : shade;
        gEXPushEnvColor(D_801A90F0_1844F0++);
        gDPSetEnvColor(D_801A90F0_1844F0++, shade, shade, shade, 255);
        sTileShadow = recomp_get_shadows() && nearest_tree() < TREE_SHADOW_REACH;
    }
}

// The place and the size of a tree never change, so its matrix is made once and stays in memory while it is drawn.
static Mtx* tree_matrix(const Tree* tree, s32 size) {
    u32 slot = tree_random((u32)tree->x << 20 ^ (u32)tree->z << 8 ^ (u32)tree->y ^ (u32)tree->width << 4 ^ (u32)tree->depth << 14 ^ (u32)size << 28) % TREE_MATRICES;
    s32 tries;
    for (tries = 0; tries < TREE_MATRICES; tries++, slot = (slot + 1) % TREE_MATRICES) {
        Tree* place = &sPlaces[slot];
        if (place->width == 0) {
            float width = (float)tree->width / 256.0f / TREE_UNIT * (float)size / 100.0f;
            float height = (float)tree->height / 256.0f / TREE_UNIT * (float)size / 100.0f;
            float depth = (float)tree->depth / 256.0f / TREE_UNIT * (float)size / 100.0f;
            float m[4][4];
            bzero(m, sizeof(m));
            m[0][0] = width * (float)tree->alongX / 4096.0f;
            m[0][2] = width * (float)tree->alongZ / 4096.0f;
            m[2][0] = -depth * (float)tree->alongZ / 4096.0f;
            m[2][2] = depth * (float)tree->alongX / 4096.0f;
            m[1][1] = height;
            m[3][3] = 1.0f;
            m[3][0] = tree->x;
            m[3][1] = tree->y;
            m[3][2] = tree->z;
            guMtxF2L(m, &sMatrices[slot]);
            *place = *tree;
            sSizes[slot] = size;
            sMatrixCount++;
            return &sMatrices[slot];
        }
        if (place->x == tree->x && place->y == tree->y && place->z == tree->z && place->width == tree->width &&
            place->height == tree->height && place->depth == tree->depth && place->alongX == tree->alongX && place->alongZ == tree->alongZ && sSizes[slot] == size) {
            return &sMatrices[slot];
        }
    }
    return NULL;
}

// Hook in us.rev1.toml, after the part was drawn: the models in the place of the pictures that were left out.
void terrain_trees_end(void) {
    s32 i, half, command;
    terrain_palm_end(TAG_TREE(sTileTag, sTileTrees));
    if (!sDrawn) {
        return;
    }
    sDrawn = FALSE;
    gEXPopEnvColor(D_801A90F0_1844F0++);
    gSPDisplayList(D_801A90F0_1844F0++, TREE_CUTOUT_ON);
    for (i = 0; i < sTreeCount; i++) {
        Tree* tree = &sTrees[i];
        u32 seed = tree_random(tree_random(sTileTag) ^ (u32)tree->x << 16 ^ (u16)tree->z);
        float distance = camera_distance(tree);
        s32 kind = seed % TREE_SHAPES + (distance > gTreeFar ? TREE_SHAPES : 0);
        TreeModel* model = NULL;
        Mtx* matrix;
        if (tree->picture >= WALL_PICTURE) {
            tree->depth = tree->depth * wall_depth(tree, distance) / WALL_DEPTH_STEPS;
        }
        matrix = tree_seen(tree) ? tree_matrix(tree, 98 + (seed >> 8) % 4 * 2) : NULL;
        if (matrix == NULL) {
            continue;
        }
        recomp_interp(TAG_TREE(sTileTag, sTileTrees - sTreeCount + i));
        gSPMatrix(D_801A90F0_1844F0++, matrix, G_MTX_MODELVIEW | G_MTX_MUL | G_MTX_PUSH);
        for (half = 0; half < 2; half++) {
            model = tree_model(tree->picture, tree->side[half], tree->high, kind);
            if (tree->halves & (1 << half)) {
                for (command = 0; command < TREE_WINDOW_COMMANDS; command++) {
                    *D_801A90F0_1844F0++ = tree->window[half][command];
                }
                if (sPageScale == 2) { // the model has the coordinates of the large page
                    D_801A90F0_1844F0[4 - TREE_WINDOW_COMMANDS].words.w1 |= TREE_TILE_HALF;
                }
                gSPDisplayList(D_801A90F0_1844F0++, model->lists[half]);
            }
        }
        gDPPipeSync(D_801A90F0_1844F0++);
        gDPSetTextureImage(D_801A90F0_1844F0++, G_IM_FMT_CI, G_IM_SIZ_8b, LEAVES_SIZE / 2, tree->picture < WALL_PICTURE ? sLeaves : sWallLeaves);
        gSPDisplayList(D_801A90F0_1844F0++, sLeavesOn);
        gSPDisplayList(D_801A90F0_1844F0++, model->leaves);
        gDPPipeSync(D_801A90F0_1844F0++);
        gDPSetTextureImage(D_801A90F0_1844F0++, G_IM_FMT_CI, G_IM_SIZ_8b, 128 / sPageScale, TREE_PAGE); // as the game left it
        gSPPopMatrix(D_801A90F0_1844F0++, G_MTX_MODELVIEW);
        gEXPopMatrixGroup(D_801A90F0_1844F0++, G_MTX_MODELVIEW);
    }
    gSPDisplayList(D_801A90F0_1844F0++, TREE_CUTOUT_OFF);
}
