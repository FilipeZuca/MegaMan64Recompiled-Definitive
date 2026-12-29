#include "patches.h"
#include "mouse_camera.h"

// Terrain seams: every terrain tile is placed by its own PSX style matrix (4.12 rotation, integer translation), so
// the edges of neighboring tiles land up to a unit apart. That's invisible at 320x240 but shows up as thin lines
// between tiles at higher resolutions. The terrain draw marks its tiles so they get scaled up very slightly, making
// each tile overlap its neighbors enough to cover the gap.

typedef struct {
    s16 m[3][3];
    s16 pad;
    s32 t[3];
} TerrainMatrix; // size = 0x20

void func_80031E10_D210(TerrainMatrix* in, TerrainMatrix* out); // TransposeMatrix
void func_8002C420_7820(TerrainMatrix* in, Mtx* out); // PSX matrix to Mtx

// Extra size given to terrain tiles, in 1/4096ths (~3%), only along the tile's own x and z (not its height) and only
// far from the camera: growing near tiles moved doors and walls off the actors (a gap showed beside the S door).
#define TERRAIN_TILE_OVERLAP 0 // Small on purpose: geometry stays glued to the actors; thin tile limits may show on the ground. Distant tiles would need ~100.
#define TERRAIN_OVERLAP_NEAR 0 // Near tiles only need a little; growing them moves doors and walls off the actors.
#define TERRAIN_OVERLAP_NEAR_DIST 1200
#define TERRAIN_OVERLAP_FAR_DIST 3500
extern s32 func_80032424_D824(s32 value); // Integer square root.

extern TerrainMatrix D_801D4760_1AFB60; // Current view matrix.
extern s32 gDbgNoOverlap;
s32 gDbgOverlap = TERRAIN_TILE_OVERLAP; // live switch (tools/re/poke.py), 1/4096ths
s32 gSeamLog = 0, gSeamOk = 0, gSeamSkip = 0; // live: counters, and gSeamLog = 1 prints skipped tiles
s32 gSeamFallback = 24; // live: growth (1/4096) for tiles the exact placement skips, x/z only
s32 gSeamExact = 1; // live: 1 = rebuild tile translations exactly (see below)
s32 gOvNoY = 1; // live: 1 = grow only along the tile's x and z (keeps heights, doors and walls in place)
static bool sTerrainTile = FALSE;

// Exact tile translation, straight from the game's own math. func_8003912C computes each tile's view-space translation
// as (R * world) >> 12 + view.t and stores the integer; the floor is what puts neighbours up to a unit apart. Hooks
// before each "sra 12" (us.rev1.toml) hand the full 4.12 sums here, and the conversion below keeps their fraction.
s32 gSeamSums = 1; // live switch (tools/re/poke.py)
static s32 sTileSum[3];
static s32 sTileSumMask = 0;
void terrain_tile_sum(s32 axis, s32 sum) {
    sTileSum[axis] = sum;
    sTileSumMask |= 1 << axis;
}

// Called by the us.rev1.toml hooks around the terrain draw's matrix conversions.
void terrain_tile_matrix_begin(void) {
    sTerrainTile = TRUE;
}

void terrain_tile_matrix_end(void) {
    sTerrainTile = FALSE;
}

// psx_matrix_to_mtx
RECOMP_PATCH Mtx* func_8002C5A4_79A4(TerrainMatrix* in, Mtx* out) {
    TerrainMatrix tmp;
    s32 fallbackGrow = 0; // set when the exact placement gives up on this tile

    memcpy(&tmp, in, sizeof(TerrainMatrix));
    func_80031E10_D210(in, &tmp);
    tmp.t[0] <<= 16;
    tmp.t[1] <<= 16;
    tmp.t[2] <<= 16;

    //@recomp Exact tile placement. The game rounds every tile's translation to an integer after concatenating it with
    // the view matrix, so neighbors end up up to two units apart (the thin lines on the ground). Tiles sit on a 256 grid
    // in the world (flat ones on a 128 grid in height, the only kind that gets here without its sums), so the position is
    // recovered, snapped to the grid, and the translation is rebuilt with the fraction kept.
    if (sTerrainTile && gSeamSums && sTileSumMask == 7) {
        s32 i, ok = 1, n[3];
        for (i = 0; i < 3; i++) {
            n[i] = (s32)(((s64)sTileSum[i] << 4) + ((s64)D_801D4760_1AFB60.t[i] << 16)); // 4.12 sum -> 16.16, plus the view offset
            if (n[i] - tmp.t[i] >= 0x10000 || tmp.t[i] - n[i] > 0x10000) {
                ok = 0; // not the tile these sums belong to: keep the game's value
            }
        }
        if (ok) {
            tmp.t[0] = n[0];
            tmp.t[1] = n[1];
            tmp.t[2] = n[2];
            gSeamOk++;
            sTileSumMask = 0;
            goto placed;
        }
    }
    sTileSumMask = 0;
    if (sTerrainTile && gSeamExact) {
        s16* v = &D_801D4760_1AFB60.m[0][0];
        s32* vt = D_801D4760_1AFB60.t;
        s32 dx = in->t[0] - vt[0], dy = in->t[1] - vt[1], dz = in->t[2] - vt[2];
        s32 px = (v[0] * dx + v[3] * dy + v[6] * dz) >> 12;
        s32 py = (v[1] * dx + v[4] * dy + v[7] * dz) >> 12;
        s32 pz = (v[2] * dx + v[5] * dy + v[8] * dz) >> 12;
        s32 sx = ((px + 128) >> 8) << 8, sz = ((pz + 128) >> 8) << 8;
        s32 sy = ((py + 64) >> 7) << 7; // flat tiles: height = 128 * (map entry bits 8-12)
        s32 ex = px - sx, ez = pz - sz;
        if (ex >= -60 && ex <= 60 && ez >= -60 && ez <= 60 && py - sy >= -60 && py - sy <= 60) { // far tiles: the estimate drifts with distance
            s64 e0 = ((s64)v[0] * sx + (s64)v[1] * sy + (s64)v[2] * sz) << 4;
            s64 e1 = ((s64)v[3] * sx + (s64)v[4] * sy + (s64)v[5] * sz) << 4;
            s64 e2 = ((s64)v[6] * sx + (s64)v[7] * sy + (s64)v[8] * sz) << 4;
            s32 n0 = (s32)(e0 + ((s64)vt[0] << 16)), n1 = (s32)(e1 + ((s64)vt[1] << 16)), n2 = (s32)(e2 + ((s64)vt[2] << 16));
            // Only trust it when it lands within two units of what the game computed (it floors x/z and y apart).
            if (n0 - tmp.t[0] < 0x20000 && tmp.t[0] - n0 < 0x20000 && n1 - tmp.t[1] < 0x20000 && tmp.t[1] - n1 < 0x20000 &&
                n2 - tmp.t[2] < 0x20000 && tmp.t[2] - n2 < 0x20000) {
                tmp.t[0] = n0;
                tmp.t[1] = n1;
                tmp.t[2] = n2;
                gSeamOk++;
            } else {
                gSeamSkip++;
            fallbackGrow = gSeamFallback;
                fallbackGrow = gSeamFallback;
            }
        } else {
            gSeamSkip++;
            if (gSeamLog) {
                recomp_printf("seam skip pos=%d,%d,%d err=%d,%d\n", px, py, pz, ex, ez);
            }
        }
    }
placed:
    //@recomp The view's translation has whole units, which made everything tremble while the camera moved.
    {
        s32* fraction = view_fraction();
        if (fraction != NULL) {
            tmp.t[0] += fraction[0];
            tmp.t[1] += fraction[1];
            tmp.t[2] += fraction[2];
        }
    }
    //@recomp Grow terrain tiles slightly so they overlap and hide the seams between them.
    if (sTerrainTile && !gDbgNoOverlap) {
        // The matrix is in view space, so the translation is the tile's offset from the camera.
        s32 dx = in->t[0], dz = in->t[2];
        s32 dist = func_80032424_D824(dx * dx + dz * dz);
        s32 overlap = gDbgOverlap;
        if (overlap == TERRAIN_TILE_OVERLAP && fallbackGrow > 0) {
            overlap = fallbackGrow; // only tiles the exact placement skipped (far ones): a tiny x/z growth hides their seam
        } else if (overlap == TERRAIN_TILE_OVERLAP) {
            s32 k = dist < TERRAIN_OVERLAP_NEAR_DIST ? 0 : (dist > TERRAIN_OVERLAP_FAR_DIST ? 1000 : (dist - TERRAIN_OVERLAP_NEAR_DIST) * 1000 / (TERRAIN_OVERLAP_FAR_DIST - TERRAIN_OVERLAP_NEAR_DIST));
            overlap = TERRAIN_OVERLAP_NEAR + (TERRAIN_TILE_OVERLAP - TERRAIN_OVERLAP_NEAR) * k / 1000;
        }
        s32 scale = 4096 + overlap;
        s32 r, c;
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 3; c++) {
                if (c == 1 && gOvNoY) {
                    continue;
                }
                tmp.m[r][c] = (tmp.m[r][c] * scale) >> 12;
            }
        }
    }

    func_8002C420_7820(&tmp, out);
    return out;
}

// Terrain LOD: the game gives tiles past a distance threshold level 1 (tile flags bits 12-14). The upstream project
// forces level 0 (us.rev1.toml "Disable texture LOD"); this lets the game's own level come back live to compare.
s32 gLodRestore = 0; // live switch (tools/re/poke.py)
s32 terrain_lod_pick(s32 dist, s32 threshold, s32 lod) {
    return (gLodRestore && lod == 0 && dist >= threshold) ? 1 : lod;
}

// "Sharp Ground" texture filter (Graphics menu): the ground and walls draw point sampled. Each piece is a small clamped
// window of a bigger texture, and filtering smears every window's border into a visible line.
#define TEXTURE_FILTER_NEAREST_TERRAIN 2 // zelda64::TextureFilterMode::NearestTerrain
extern Gfx* D_801A90F0_1844F0; // Display list head.
static s32 sTerrainPoint = FALSE; // set for the duration of one terrain draw (func_8007F27C)

// Hooks in us.rev1.toml: before and after the terrain draw, and after each window's SetTileSize in func_8007CC94.
void terrain_filter_begin(void) {
    sTerrainPoint = recomp_get_texture_filter() == TEXTURE_FILTER_NEAREST_TERRAIN;
}

void terrain_filter_window(void) {
    if (sTerrainPoint) {
        gDPSetTextureFilter(D_801A90F0_1844F0++, G_TF_POINT);
    }
}

void terrain_filter_end(void) {
    if (sTerrainPoint) {
        gDPSetTextureFilter(D_801A90F0_1844F0++, G_TF_BILERP);
        sTerrainPoint = FALSE;
    }
}

// Tree wall holes: the forest wall (field and ship landing cutscene) is one flat strip of cut out trees with nothing
// behind it, so the gaps between its canopies show the sky in patches. The canopy pieces are drawn again right after
// their model with the transparent texels in a dark leaf green. The silhouette is not affected (the pieces above are
// solid), and the gaps between the trunks stay open (they show the grass behind).
#define TERRAIN_TEXTURE_PAGE (*(u8**)0x8017BB14) // page of the terrain model being drawn (4 bit, 64 bytes per row)
#define TREE_WALL_ROW 12 // texel row used to recognize the forest page (several areas load the same page)
#define TREE_WALL_ROW_START 0x989AAC00
#define TREE_WALL_WIDTH 64 // the wall is at texels 0-63 x 0-47 of its page; the canopies end at 28
#define TREE_WALL_CANOPY_END 28
#define TERRAIN_WINDOW_COMMANDS 6 // each piece starts with SetTile, sync, LoadTile, sync, SetTile, SetTileSize
s32 gTreeFill = 1; // live switch (tools/re/poke.py)

// Hook in us.rev1.toml, after func_8007E8D4 draws one part of a terrain model. part = flags, then the offsets of its
// display lists in lists; their vertex addresses are offsets from vertices (the game's own walkers read them this way).
void terrain_tree_fill(u32* part, u8* vertices, u8* lists) {
    bool filling = FALSE;
    s32 list, i;
    if (!gTreeFill || (part[0] & 0x8000) || *(u32*)(TERRAIN_TEXTURE_PAGE + TREE_WALL_ROW * 64) != TREE_WALL_ROW_START) {
        return; // 0x8000 = the part has no display lists
    }
    for (list = 1; list <= 2; list++) {
        Gfx* g = (Gfx*)(lists + part[list]);
        bool canopy = FALSE;
        for (; part[list] != 0 && g->words.w0 >> 24 != G_ENDDL; g++) {
            u32 op = g->words.w0 >> 24;
            if (op == G_SETTILE) {
                u32 size = g[TERRAIN_WINDOW_COMMANDS - 1].words.w1; // right and bottom, 10.2 fixed
                canopy = ((size >> 12) & 0xFFF) <= TREE_WALL_WIDTH * 4 && (size & 0xFFF) <= TREE_WALL_CANOPY_END * 4;
                if (canopy && !filling) {
                    filling = TRUE;
                    gEXPushCombineMode(D_801A90F0_1844F0++);
                    gEXPushEnvColor(D_801A90F0_1844F0++);
                    gDPSetEnvColor(D_801A90F0_1844F0++, 24, 58, 38, 255);
                    gDPSetCombineLERP(D_801A90F0_1844F0++, TEXEL0, ENVIRONMENT, TEXEL0_ALPHA, ENVIRONMENT, 0, 0, 0, 1,
                        COMBINED, 0, SHADE, 0, 0, 0, 0, COMBINED);
                }
                for (i = 0; canopy && i < TERRAIN_WINDOW_COMMANDS; i++) {
                    *D_801A90F0_1844F0++ = g[i];
                }
                g += TERRAIN_WINDOW_COMMANDS - 1;
            } else if (op == G_VTX) { // always: pieces also use vertices loaded by the ones before them
                *D_801A90F0_1844F0 = *g;
                D_801A90F0_1844F0->words.w1 = (u32)vertices + (g->words.w1 & 0xFFFFFF);
                D_801A90F0_1844F0++;
            } else if (canopy && (op == G_TRI1 || op == G_TRI2)) {
                *D_801A90F0_1844F0++ = *g;
            }
        }
    }
    if (filling) {
        gEXPopEnvColor(D_801A90F0_1844F0++);
        gEXPopCombineMode(D_801A90F0_1844F0++);
    }
}

// A few sidewalks have a piece of floor, such as a curb, at the same height as a larger one that is drawn over it, without the
// decal mode the other pieces like it use. The two fight for each pixel and flicker. The small one goes one unit above.
#define FLOOR_TRIANGLES 128
#define FLOOR_MODELS 256
#define FLOOR_DECALS 0x03000000 // the game's display list before the pieces painted on others
typedef struct {
    Vtx* v[3];
    s32 y;
    s32 up; // 1 = a floor, -1 = a ceiling
    bool covered;
} FloorTriangle;
typedef struct {
    u32* parts;
    u32 sum;
    Vtx* moved; // one of the vertices, to notice that the area was loaded again
    s32 y;
} FloorModel;
static FloorTriangle sFloors[FLOOR_TRIANGLES];
static FloorModel sFloorModels[FLOOR_MODELS];
s32 gHiddenFloors = 1; // live: 0 leaves them alone

static float floor_side(const Vtx* a, const Vtx* b, float x, float z) {
    return (b->v.ob[0] - a->v.ob[0]) * (z - a->v.ob[2]) - (b->v.ob[2] - a->v.ob[2]) * (x - a->v.ob[0]);
}

static bool floor_covers(const FloorTriangle* t, float x, float z) {
    float a = floor_side(t->v[0], t->v[1], x, z), b = floor_side(t->v[1], t->v[2], x, z), c = floor_side(t->v[2], t->v[0], x, z);
    return (a >= -1.0f && b >= -1.0f && c >= -1.0f) || (a <= 1.0f && b <= 1.0f && c <= 1.0f);
}

// Whether the floors that are drawn after one cover all of it: its corners, the middle of its sides and its middle.
static bool floor_covered(s32 index, s32 count) {
    static const float points[7][3] = { { 0.96f, 0.02f, 0.02f }, { 0.02f, 0.96f, 0.02f }, { 0.02f, 0.02f, 0.96f }, { 0.49f, 0.49f, 0.02f },
        { 0.49f, 0.02f, 0.49f }, { 0.02f, 0.49f, 0.49f }, { 0.34f, 0.33f, 0.33f } };
    const FloorTriangle* t = &sFloors[index];
    s32 i, j;
    for (i = 0; i < 7; i++) {
        float x = 0.0f, z = 0.0f;
        for (j = 0; j < 3; j++) {
            x += points[i][j] * t->v[j]->v.ob[0];
            z += points[i][j] * t->v[j]->v.ob[2];
        }
        for (j = index + 1; j < count; j++) {
            if (sFloors[j].up == t->up && sFloors[j].y == t->y && floor_covers(&sFloors[j], x, z)) {
                break;
            }
        }
        if (j == count) {
            return FALSE;
        }
    }
    return TRUE;
}

// Reads the triangles of a model. The first time keeps its floors and returns how many there are; the second one keeps the
// covered floors where they are if something else uses their vertices.
static s32 read_floors(u32* parts, s32 partCount, u8* vertices, u8* lists, bool check) {
    static const u8 order[3] = { 1, 2, 4 };
    Vtx* loaded[64];
    s32 part, i, j, k, floors = 0, count = 0;
    for (i = 0; i < 64; i++) {
        loaded[i] = (Vtx*)vertices;
    }
    for (part = 0; part < partCount; part++, parts += 5) {
        for (i = 0; i < 3; i++) {
            bool decals = FALSE;
            Gfx* g = parts[order[i]] != 0 ? (Gfx*)(lists + parts[order[i]]) : NULL;
            for (; g != NULL && g->words.w0 >> 24 != G_ENDDL; g++) {
                u32 command = g->words.w0 >> 24;
                if (command == G_DL) {
                    decals = g->words.w1 == FLOOR_DECALS;
                } else if (command == G_SETOTHERMODE_L) {
                    decals = (g->words.w1 & ZMODE_DEC) == ZMODE_DEC;
                } else if (command == G_VTX) {
                    s32 vertexCount = (g->words.w0 >> 12) & 0xFF, first = ((g->words.w0 & 0xFF) >> 1) - vertexCount;
                    for (j = 0; j < vertexCount && first >= 0 && first + j < 64; j++) {
                        loaded[first + j] = (Vtx*)(vertices + (g->words.w1 & 0xFFFFFF)) + j;
                    }
                } else if (command == G_TRI1 || command == G_TRI2) {
                    for (k = 0; k < (command == G_TRI2 ? 2 : 1); k++) {
                        u32 word = k == 0 ? g->words.w0 : g->words.w1;
                        Vtx* v[3];
                        float side;
                        for (j = 0; j < 3; j++) {
                            v[j] = loaded[((word >> (16 - 8 * j)) & 0xFF) >> 1 & 63];
                        }
                        side = floor_side(v[0], v[1], v[2]->v.ob[0], v[2]->v.ob[2]);
                        if (!decals && v[0]->v.ob[1] == v[1]->v.ob[1] && v[0]->v.ob[1] == v[2]->v.ob[1] && side != 0.0f && floors < FLOOR_TRIANGLES) {
                            if (!check) {
                                for (j = 0; j < 3; j++) {
                                    sFloors[floors].v[j] = v[j];
                                }
                                sFloors[floors].y = v[0]->v.ob[1];
                                sFloors[floors].up = side > 0.0f ? 1 : -1;
                            }
                            if (sFloors[floors++].covered && check) {
                                continue;
                            }
                        }
                        for (count = 0; check && count < FLOOR_TRIANGLES && sFloors[count].v[0] != NULL; count++) {
                            for (j = 0; j < 9; j++) {
                                if (sFloors[count].v[j / 3] == v[j % 3]) {
                                    sFloors[count].covered = FALSE;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return floors;
}

// Hook in us.rev1.toml, before func_8007E8D4 draws a terrain model. Each part = flags, then the offsets of its display lists.
void terrain_hidden_floors(u32* parts, s32 partCount, u8* vertices, u8* lists) {
    FloorModel* model;
    u32 sum = partCount, slot = ((u32)parts >> 2) % FLOOR_MODELS;
    s32 i, j, count;
    if (!gHiddenFloors) {
        return;
    }
    for (i = 0; i < partCount * 5; i++) {
        sum = (sum << 5 | sum >> 27) ^ parts[i];
    }
    for (i = 0; i < 8 && sFloorModels[slot].parts != NULL && sFloorModels[slot].parts != parts; i++) {
        slot = (slot + 1) % FLOOR_MODELS;
    }
    model = &sFloorModels[slot];
    if (model->parts == parts && model->sum == sum && (model->moved == NULL || model->moved->v.ob[1] == model->y)) {
        return;
    }
    model->parts = parts;
    model->sum = sum;
    model->moved = NULL;
    bzero(sFloors, sizeof(sFloors));
    count = read_floors(parts, partCount, vertices, lists, FALSE);
    for (i = 0; i < count; i++) {
        sFloors[i].covered = floor_covered(i, count);
    }
    for (i = 0; i < 3; i++) { // one that stays can make others stay
        read_floors(parts, partCount, vertices, lists, TRUE);
    }
    for (i = 0; i < count; i++) {
        for (j = 0; sFloors[i].covered && j < 3; j++) {
            model->moved = sFloors[i].v[j];
            model->y = model->moved->v.ob[1] = sFloors[i].y - sFloors[i].up;
        }
    }
}

// The game moves conveyor belts and the like by copying a picture over itself one row further each time. That way it never matches
// its HD version, and the row that the pieces leave out travels through it, so its lines blink at the seams. While the terrain
// draws one, the picture stays still in memory and the pieces show it from another row, all of it, going around.
#define AREA (*(u16*)0x801BC438) // scene and area
#define ROLL_FRAMES (*(u32*)0x8016281C)
#define ROLL_COUNT 8
typedef struct {
    s16 x, y, width, rows; // in the texture memory of the PlayStation, as the game counts them: 4 texels by unit of x
    s16 offset;            // the row that must be on top
    s16 copied;            // the one that is on top in memory
    u16 area;
    u32 drawn; // the last frame that the terrain used it
} TextureRoll;
static TextureRoll sRolls[ROLL_COUNT];
s32 gTextureRolls = 1; // live: 0 leaves them to the game

void func_8002FDF4_B1F4(s16* block, s32 x, s32 y); // Copies a block (x, y, width, height) of the texture memory.

static TextureRoll* find_roll(s32 x, s32 y) {
    TextureRoll* spare = sRolls;
    s32 i;
    for (i = 0; i < ROLL_COUNT; i++) {
        TextureRoll* roll = &sRolls[i];
        if (roll->rows == 0 || roll->area != AREA) {
            spare = roll;
        } else if (roll->x == x && roll->y == y) {
            return roll;
        }
    }
    bzero(spare, sizeof(*spare));
    return spare;
}

// Hook in us.rev1.toml, at the start of func_8002FDF4. A turn of a picture is two copies: from the row on top to the end, and then
// from the start to that row. Returns whether there is nothing to copy.
bool texture_roll(s16* block, s32 x, s32 y) {
    static bool still = FALSE;
    s32 rows = block[2] * 4, offset;
    TextureRoll* roll;
    x = (s16)x;
    y = (s16)y;
    if (!gTextureRolls || (rows != 32 && rows != 64) || block[3] <= 0) {
        return FALSE;
    }
    offset = block[1] & (rows - 1);
    if (offset == 0 && (y & (rows - 1)) + block[3] == rows && block[3] < rows) {
        return still; // the second one
    }
    still = FALSE;
    if (offset + block[3] != rows || (y & (rows - 1)) != 0) {
        return FALSE;
    }
    roll = find_roll(x, y);
    roll->x = x;
    roll->y = y;
    roll->width = block[2];
    roll->rows = rows;
    roll->area = AREA;
    roll->offset = offset;
    if (roll->drawn + 2 < ROLL_FRAMES || roll->drawn > ROLL_FRAMES) {
        roll->copied = offset;
    } else if (roll->copied != 0 && offset != 0) {
        s16 whole[4] = { x, block[1] - offset, block[2], rows };
        roll->copied = 0;
        func_8002FDF4_B1F4(whole, x, y);
        still = TRUE;
    } else {
        roll->copied = 0;
        still = offset != 0;
    }
    return still;
}

// The display list to draw instead of one of a terrain part.
static Gfx* rolled_list(u32 part, Gfx* list, TextureRoll* roll) {
    s32 scale = part & 0x80000000 ? 1 : 2; // a small page has everything at half the size
    s32 left = (roll->x & 0x3F) * 4 / scale, right = left + roll->width * 4 / scale;
    s32 top = (roll->y & 0xFF) / scale, rows = roll->rows / scale;
    s32 row = (rows * 4 - (roll->offset - roll->copied) * 4 / scale) & (rows * 4 - 1);
    Gfx* jump = D_801A90F0_1844F0;
    Gfx* copy = jump + 1;
    Gfx* load = NULL;
    Gfx* g;
    s32 count, turned = 0;
    for (count = 0; list[count].words.w0 >> 24 != G_ENDDL; count++) {
        if (list[count].words.w0 >> 24 == G_BRANCH_Z) {
            return list;
        }
    }
    for (g = copy; g <= copy + count; g++) {
        *g = list[g - copy];
        if (g->words.w0 >> 24 == G_LOADTILE) {
            load = g;
        } else if (g->words.w0 >> 24 == G_SETTILESIZE && load != NULL && g[-1].words.w0 >> 24 == G_SETTILE) {
            s32 s = (g->words.w0 >> 14) & 0x3FF, t = (g->words.w0 >> 2) & 0x3FF;
            if (s >= left && s < right && t >= top && t < top + rows) {
                load->words.w0 = (load->words.w0 & ~0xFFF) | top << 2;
                load->words.w1 = (load->words.w1 & ~0xFFF) | (top + rows - 1) << 2;
                g[-1].words.w1 = (g[-1].words.w1 & ~0xFC000) | (rows == 64 ? 6 : rows == 32 ? 5 : 4) << 14;
                g->words.w0 = (g->words.w0 & ~0xFFF) | (top * 4 + row);
                g->words.w1 = (g->words.w1 & ~0xFFF) | (top * 4 + row + (rows - 1) * 4);
                turned++;
            }
        }
    }
    if (turned == 0) {
        return list;
    }
    D_801A90F0_1844F0 = copy + count + 1;
    gSPBranchList(jump, D_801A90F0_1844F0);
    roll->drawn = ROLL_FRAMES;
    return copy;
}

// Hook in us.rev1.toml, before func_8007E8D4 draws one part of a terrain model with the lists in drawn.
void terrain_rolls(const u32* part, Gfx** drawn) {
    s32 x = (part[0] & 0xF) << 6, y = (part[0] & 0x10) << 4 | (part[0] & 0x800) >> 2;
    s32 i;
    for (i = 0; i < ROLL_COUNT; i++) {
        TextureRoll* roll = &sRolls[i];
        if (roll->rows != 0 && roll->area == AREA && (roll->x & ~0x3F) == x && (roll->y & ~0xFF) == y) {
            if (part[1] != 0) {
                drawn[0] = rolled_list(part[0], drawn[0], roll);
            }
            if (part[2] != 0) {
                drawn[1] = rolled_list(part[0], drawn[1], roll);
            }
        }
    }
}
