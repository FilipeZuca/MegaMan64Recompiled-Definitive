#include "patches.h"
#include "misc_funcs.h"
#include "common_structs.h"
#include "tag_helper.h"
#include "gfx_patches.h"
#include "mouse_camera.h"
#include "graphics.h"

bool skip_all_interpolation = FALSE;
bool skip_terrain_interpolation = FALSE;
static bool sTerrainWrapFrame = FALSE; // Mode 3: only the terrain skips interpolation, on the frame of the loop.
static bool sWrapFrame = FALSE; // Mega Man just crossed a world loop, see recomp_check_camera_jump.
// Debug switches (poke.py): find what causes a one frame texture glitch.
s32 gDbgNoInterp = 0;
s32 gDbgNoOverlap = 0;
s32 gDbgDrawScale = 3;
s32 gDbgSkipMask = 0; // Bit n: never interpolate matrices tagged with id n (terrain is 10, xlu terrain 11, actors 1..7).
s32 gDbgWrapMode = 3; // How the world loop is handled: 0 tag offset (+ actors skipped), 1 skip everything, 2 nothing.

// Called by the us.rev1.toml draw distance hook: scales each area's far plane.
void debug_log_draw_distance(s32 far, s32 scale);
void debug_log_frame(bool wrapFrame);
void terrain_trees_task(u32 tag);
s32 draw_distance_scale(s32 far) {
    debug_log_draw_distance(far, gDbgDrawScale);
    return far * gDbgDrawScale;
}

void recomp_check_camera_jump();

void yield_self_1ms(void);
extern volatile u32 D_801FFBB0_1DAFB0;

//nuGfxTaskAllEndWait
RECOMP_PATCH void func_80092EB0_6E2B0() {
    while (D_801FFBB0_1DAFB0) {
        yield_self_1ms();
    }
}

extern s32 D_800A6CA8_820A8;
extern GfxTaskNode *D_800D6FAC_B23AC;
extern GfxTaskNode *D_800D6FA8_B23A8; //gTaskPoolHead
extern GfxContext D_802047F0_1DFBF0;
//gfx_add_render_task
RECOMP_PATCH void func_800283A8_37A8(s8 bufferIndex, s8 poolIndex, void *func, void *funcData) {
    GfxTaskNode *taskNode;
    GfxTaskNode *headNode;
    GfxContext *gfxContext;
    GfxContext *gfxContext2;

    gfxContext = &D_802047F0_1DFBF0;

    if (gfxContext->bufferEnabled != 0) {
        taskNode = NULL;

        if (D_800A6CA8_820A8 < 2) {
            headNode = D_800D6FA8_B23A8;
            taskNode = (GfxTaskNode *) ((char *) headNode + 0x18);

            if ((u32) D_800D6FAC_B23AC < (u32) taskNode) {
                taskNode = NULL;
            } else {
                D_800D6FA8_B23A8 = taskNode;
                taskNode = headNode;
            }
        }

        if (taskNode != NULL) {
            gfxContext2 = (GfxContext *) ((char *) gfxContext + (poolIndex << 2));

            taskNode->next = NULL;
            taskNode->prev = NULL;
            taskNode->func = func;
            taskNode->poolIndex = poolIndex;
            taskNode->arg = funcData;
            taskNode->unk12 = 0;

            //@recomp read and embed transform id into padding
            if (funcData != 0) {
                taskNode->unk14 = gCurrGfxTag;
                gCurrGfxTag = 0;
            }

            if (gfxContext2->taskPoolEnd[0] != NULL) {
                taskNode->prev = gfxContext2->taskPoolEnd[0];
                gfxContext2->taskPoolEnd[0]->next = taskNode;
            } else {
                gfxContext2->taskPoolStart[0] = taskNode;
            }
            gfxContext2->taskPoolEnd[0] = taskNode;
        }
    }
}

void func_80025D14_1114(); /* extern */
void func_80092E10_6E210(void *); /* extern */
void func_80093090_6E490(); /* extern */
void func_8009CC40_78040(void *); /* extern */
extern s16 D_800A6C9A_8209A;
extern s16 D_800A6C9C_8209C;
extern s32 D_800A6CA0_820A0;
extern s32 D_800A6CA4_820A4;
extern s32 D_800A6CA8_820A8;
extern GfxTaskNode *D_800D6FA0_B23A0;
extern GfxTaskNode *D_800D6FA4_B23A4;
extern GfxTaskNode *D_800D6FA8_B23A8;
extern GfxBuffers D_800D6FB0_B23B0;
extern Gfx *D_800D6FB4_B23B4;
extern void *D_800D6FB8_B23B8;
extern Gfx D_800D6FC0_B23C0[15360];
extern Gfx D_800F4FC0_D03C0[15360];
extern TaskNode D_80112FC0_EE3C0[2901];
extern TaskNode D_80123FC0_FF3C0[2901];
extern void *D_80134FC0_1103C0;
extern GfxContext *D_8019A6A4_175AA4;
extern Gfx *D_801A90F0_1844F0;

// Menu screens (title, Load Data) keep their 2D background at 4:3, but their 3D characters are drawn across the whole
// widescreen frame. gMenuScissor 2 fills the sides: the background quads stretch to the window (menu_fill_*), 1 covers
// the sides with black bars drawn last, 0 leaves them as the game draws them.
s32 gMenuScissor = 2; // live switch (tools/re/poke.py)
// The support car sets the menu callbacks too, but its weapon screen's frame touches the 4:3 edge without being a background.
static bool pause_menu_open(void) {
    return *(volatile u32*)0x801D90C0 != 0 && !SUPPORT_CAR_OPEN;
}
static bool menu_scene(void) {
    // 0x801BBAF0 = function the game's main task runs (set by func_800292E8): 0x8005D240 is the title / Load Data loop,
    // also after a soft reset. The title substate (0x801A5448) can't tell: NEW GAME leaves it at 4 while playing.
    return gMenuScissor && *(volatile u32*)0x801BBAF0 == 0x8005D240;
}

// UI quads (copy of the element: vertex i has its x, y at +8 + 8i) of the title background: 0x2C textured quads
// (func_8002D370, hooked in us.rev1.toml) and 0x38 shaded bands (func_8002ED90, a RECOMP_PATCH in ui_patches.c). Only quads touching the 4:3 left or right edge are the
// background; the logo and the menu text never do.
static s32 sMenuFill = 0;
// The title background was stretched this frame / last frame. Cutscenes can pass menu_scene() (title substate left
// non-zero) and draw full screen fades as bands; only the title's bands get side strips.
static s32 sMenuBgSeen = 0, sMenuBgLast = 0;
static bool menu_fill_edge_quad(u8* elem) {
    s32 i;
    // Pause menu too: its tiled background passed menu_scene() only in some frames and flickered.
    if (gMenuScissor != 2 || !(menu_scene() || pause_menu_open())) {
        return FALSE;
    }
    for (i = 0; i < 4; i++) {
        s16 x = *(s16*)(elem + 8 + 8 * i);
        if (x == 0 || x == SCREEN_WIDTH) {
            return TRUE;
        }
    }
    return FALSE;
}

// Textured background, stretched to the window width. The title picture (two strip columns: x 0..160 and 128..320)
// only in width: the HD pack holds a 16:9 picture squeezed into the 4:3 strips. Scrolling tile backgrounds (pause,
// Load Data) also grow taller by the same factor from the top, so the pattern keeps its proportions (the bottom goes
// off screen). Every tile is scaled, not only the ones on the edge: tiles are matched by the texture of the edge
// ones (PSX style CLUT at +0xE and tpage at +0x16) and their height, as the pause menu's list arrow shares the texture
// and has to stay on its box. Vertices: 0 (x0,y0), 1 (x1,y0), 2 (x0,y1), 3 (x1,y1).
// Tiles taller than one TMEM load are drawn in chunks placed by texture rows, ignoring the quad's height, so tiles
// are not scaled here: menu_fill_end scales the texture rectangles func_8002D370 emitted (from sTileDl on).
static u32 sTileBgTex = 0;
static s32 sTileBgRows;
static Gfx* sTileDl;
static f32 sTileK;
void menu_fill_quad(u8* elem) {
    f32 k = recomp_get_target_aspect_ratio(4.0f / 3.0f) / (4.0f / 3.0f);
    s16 x0 = *(s16*)(elem + 8), x1 = *(s16*)(elem + 0x10);
    u32 tex = ((u32)*(u16*)(elem + 0xE) << 16) | *(u16*)(elem + 0x16);
    s32 rows = *(s16*)(elem + 0x1A) - *(s16*)(elem + 10);
    bool title = (x0 == 0 && x1 == 160) || (x0 == 128 && x1 == SCREEN_WIDTH);
    bool edge = x0 <= 0 || x1 >= SCREEN_WIDTH;
    sMenuFill = 0;
    // sTileBgTex is kept between menu openings: otherwise the first frames scale only the edge tiles.
    if (gMenuScissor != 2 || k <= 1.0f || !(menu_scene() || pause_menu_open())) {
        return;
    }
    if (title) {
        sMenuFill = 1;
        sMenuBgSeen = 1;
        gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_STRETCH);
        return;
    }
    if (edge) {
        sTileBgTex = tex;
        sTileBgRows = rows;
    }
    if (sTileBgTex == 0 || tex != sTileBgTex || rows != sTileBgRows) {
        return;
    }
    sMenuFill = 3;
    sMenuBgSeen = 1;
    gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_STRETCH);
    sTileDl = D_801A90F0_1844F0;
    sTileK = k;
}

// Texture rectangles of a tile (E4 lrx/lry, ul in word 1, 10.2 fixed; F1 word 1 = dsdx << 16 | dtdy): y and the
// rows step scaled together, so the texture keeps its proportions from the top of the screen. y stays on whole rows:
// RT64 shifts t when uly has a fraction (vFractionOffset), which left a cut at every tile join.
static void menu_fill_tile_rects(void) {
    Gfx* g;
    for (g = sTileDl; g < D_801A90F0_1844F0; g++) {
        u32 op = g->words.w0 >> 24;
        if (op == 0xE4) {
            u32 lry = g->words.w0 & 0xFFF, uly = g->words.w1 & 0xFFF;
            lry = (u32)(lry * sTileK + 0.5f) & ~3u;
            uly = (u32)(uly * sTileK + 0.5f) & ~3u;
            g->words.w0 = (g->words.w0 & ~0xFFFu) | (lry > 0xFFF ? 0xFFF : lry);
            g->words.w1 = (g->words.w1 & ~0xFFFu) | (uly > 0xFFF ? 0xFFF : uly);
        } else if (op == 0xF1) {
            u32 dtdy = (u32)((g->words.w1 & 0xFFFF) / sTileK + 0.5f);
            g->words.w1 = (g->words.w1 & 0xFFFF0000u) | dtdy;
        }
    }
}

// The see-through palette entries of the game's 2D textures hold leftover colours. Drawn 1:1 they never show; scaled up,
// the texture filter mixes them into the edges (red dots on the title, pink outlines on the opening's clouds). Returns
// a copy with those entries recoloured: black on the title and its menus, whose background fades into black, otherwise
// the average of the visible ones. The HD pack finds its pictures by the original palettes, so not while it is on; the
// button icon packs do the same with the text font, so its palettes are always left alone.
#define FONT_PALETTES 0x800B4910u // 16 palettes of 16 colours
s32 gHdTextures = 0;
s32 gCleanClut = 1; // live switch (poke.py)
void* func_800281C8_35C8(s32 size); // Per-frame graphics allocation.
u16* clean_clut(u16* clut, s32 count) {
    u32 r = 0, g = 0, b = 0, seen = 0;
    u16 fill = 0;
    u16* copy;
    s32 i;
    if (!gCleanClut || gHdTextures || clut == NULL || (u32)clut - FONT_PALETTES < 0x200) {
        return clut;
    }
    for (i = 0; i < count; i++) {
        if (clut[i] & 1) {
            r += clut[i] >> 11;
            g += (clut[i] >> 6) & 31;
            b += (clut[i] >> 1) & 31;
            seen++;
        }
    }
    if (seen == 0 || seen == (u32)count || (copy = func_800281C8_35C8(count * 2)) == NULL) {
        return clut;
    }
    if (!menu_scene()) {
        fill = ((r / seen) << 11) | ((g / seen) << 6) | ((b / seen) << 1);
    }
    for (i = 0; i < count; i++) {
        copy[i] = (clut[i] & 1) ? clut[i] : fill;
    }
    return copy;
}

// Full width shaded bands (fade to black, green floor): triangles outside the 4:3 viewport are clipped, so after the
// band its two side strips are drawn as one pixel tall rectangles with the band's colour at that height
// (vertex i colour at +4 + 8i: 0/1 top, 2/3 bottom).
static s16 sBandTop, sBandBottom;
static u8 sBandColor[2][3];
// The dungeon map screen's background: two opaque full width bands that go from blue to black. Told by their looks, as
// no flag marks that screen while it draws. Full screen fades and flashes (one colour, see-through) never match.
static bool dungeon_map_band(u8* elem) {
    return gMenuScissor == 2 && *(s16*)(elem + 8) == 0 && *(s16*)(elem + 0x10) == SCREEN_WIDTH && !(elem[7] & 2) &&
           elem[4] == 0 && elem[5] == 0 && elem[0x14] == 0 && elem[0x15] == 0 && elem[6] != elem[0x16];
}

void menu_fill_band(u8* elem) {
    s32 c;
    sMenuFill = 0;
    if (!dungeon_map_band(elem) && (!(sMenuBgSeen || sMenuBgLast) || !menu_fill_edge_quad(elem))) {
        return;
    }
    sBandTop = *(s16*)(elem + 10);
    sBandBottom = *(s16*)(elem + 0x1A);
    for (c = 0; c < 3; c++) {
        sBandColor[0][c] = elem[4 + c];
        sBandColor[1][c] = elem[0x14 + c];
    }
    sMenuFill = sBandBottom > sBandTop ? 2 : 0;
}

// The side rectangles overlap the band by one pixel: the band's own right edge left a dark one pixel seam.
static void menu_fill_band_sides(void) {
    s32 rows = sBandBottom - sBandTop;
    s32 i, c;
    gEXPushScissor(D_801A90F0_1844F0++);
    gEXPushOtherMode(D_801A90F0_1844F0++);
    gEXPushCombineMode(D_801A90F0_1844F0++);
    gEXPushPrimColor(D_801A90F0_1844F0++);
    gEXSetScissor(D_801A90F0_1844F0++, G_SC_NON_INTERLACE, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, 0, SCREEN_HEIGHT);
    gDPPipeSync(D_801A90F0_1844F0++);
    gDPSetCycleType(D_801A90F0_1844F0++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_801A90F0_1844F0++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineMode(D_801A90F0_1844F0++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    for (i = 0; i < rows; i++) {
        u8 rgb[3];
        s32 y = (sBandTop + i) * 4;
        for (c = 0; c < 3; c++) {
            rgb[c] = (u8)(sBandColor[0][c] + (sBandColor[1][c] - sBandColor[0][c]) * (2 * i + 1) / (2 * rows));
        }
        gDPPipeSync(D_801A90F0_1844F0++);
        gDPSetPrimColor(D_801A90F0_1844F0++, 0, 0, rgb[0], rgb[1], rgb[2], 255);
        gEXTextureRectangle(D_801A90F0_1844F0++, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_NONE, -16 * 4, y, 1 * 4, y + 4, 0, 0, 0,
                            1 << 10, 1 << 10);
        gEXTextureRectangle(D_801A90F0_1844F0++, G_EX_ORIGIN_NONE, G_EX_ORIGIN_RIGHT, (SCREEN_WIDTH - 1) * 4, y, 16 * 4, y + 4,
                            0, 0, 0, 1 << 10, 1 << 10);
    }
    gDPPipeSync(D_801A90F0_1844F0++);
    gEXPopPrimColor(D_801A90F0_1844F0++);
    gEXPopCombineMode(D_801A90F0_1844F0++);
    gEXPopOtherMode(D_801A90F0_1844F0++);
    gEXPopScissor(D_801A90F0_1844F0++);
}

void menu_fill_end(void) {
    if (sMenuFill == 3) {
        menu_fill_tile_rects();
        gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_AUTO);
    } else if (sMenuFill == 1) {
        gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_AUTO);
    } else if (sMenuFill == 2) {
        menu_fill_band_sides();
    }
    sMenuFill = 0;
}

// Model fixes (pieces found with RT64's draw call inspector): models that leave a crack at high resolution, fixed by
// moving vertices in RAM. Models are loaded per area, so every half second look for each entry's vertices (a run of
// consecutive Vtx matching `match`) and write `fixed` over them; a fixed model no longer matches. Add a row per bug.
typedef struct {
    s16 count;          // consecutive vertices to match (<= 4)
    s16 match[4][3];    // their x, y, z as the game loads them
    s16 fixed[4][3];    // the new x, y, z
} ModelFix;

static const ModelFix sModelFixes[] = {
    // Tent door leaf (actor, trapezoid at z -400): bottom edge sat above the ground and inside the jambs, a strip of
    // sky showed under it. Push the bottom below the ground (y 24) and behind the jambs (x +-120).
    { 4, { { -64, -256, -400 }, { 64, -256, -400 }, { -96, 0, -400 }, { 96, 0, -400 } },
         { { -64, -256, -400 }, { 64, -256, -400 }, { -120, 24, -400 }, { 120, 24, -400 } } },
};

s32 gModelFix = 1; // live switch (tools/re/poke.py)
s32 gModelFixScans = 0, gModelFixed = 0; // live counters
static s32 sModelFixFrame = 0;
static void model_fixes_update(void) {
    if (!gModelFix || (sModelFixFrame++ % 30) != 0) {
        return;
    }
    gModelFixScans++;
    // shortcut: scans the area/actor heap range where the models were found (0x802FAE78); widen if one is missed.
    // Vertex arrays are only 8 byte aligned: step by 8.
    for (u8 *p = (u8 *)0x80200000; p < (u8 *)0x80400000 - 4 * sizeof(Vtx); p += 8) {
        Vtx *v = (Vtx *)p;
        for (u32 f = 0; f < sizeof(sModelFixes) / sizeof(sModelFixes[0]); f++) {
            const ModelFix *fix = &sModelFixes[f];
            s32 i;
            for (i = 0; i < fix->count; i++) {
                if (v[i].v.ob[0] != fix->match[i][0] || v[i].v.ob[1] != fix->match[i][1] || v[i].v.ob[2] != fix->match[i][2]) {
                    break;
                }
            }
            if (i == fix->count) {
                for (i = 0; i < fix->count; i++) {
                    v[i].v.ob[0] = fix->fixed[i][0];
                    v[i].v.ob[1] = fix->fixed[i][1];
                    v[i].v.ob[2] = fix->fixed[i][2];
                }
                gModelFixed++;
            }
        }
    }
}

extern void *D_801D8828_1B3C28; //unk
extern GfxContext D_802047F0_1DFBF0;
extern s8 D_8020489B_1DFC9B;
extern s8 D_8020559C_1E099C;


GfxTaskNode extendedArena1[2901 * 16];
GfxTaskNode extendedArena2[2901 * 16];
Gfx extendedDisplayList1[15360 * 16];
Gfx extendedDisplayList2[15360 * 16];

//init_display_lists
RECOMP_PATCH void func_80027550_2950(void *arg0) {
    GfxContext *gfxContext2;
    GfxContext *gfxContext;
    GfxContext *var_v1;
    s32 poolIndex;
    s32 index2;
    s32 var_s1;
    s32 index;
    s32 poolSize;
    s32 displayListSize;

    poolSize = 0x11000 * 16;
    displayListSize = 0x1E000 * 16;

    D_800A6C9A_8209A = 0x140; //Scissor X
    D_800A6C9C_8209C = 0xF0; //Scissor Y
    D_800A6CA4_820A4 = -1;

    D_800D6FA0_B23A0 = extendedArena1; //Assign Arena 1 Ptr [2900]
    D_800D6FAC_B23AC = extendedArena2 + poolSize; //Assign Arena 1 Tail
    D_800D6FA8_B23A8 = extendedArena1; //Assign Arena 1 Head


    D_800D6FA4_B23A4 = extendedArena2; //Assign Arena 2 Ptr [2900]
    D_800D6FB0_B23B0.dls[0] = extendedDisplayList1; //gDisplayList1 Ptr

    D_8019A6A4_175AA4 = 0;
    D_8020559C_1E099C = 0;
    D_800A6CA0_820A0 = 0;

    D_800D6FB0_B23B0.dls[1] = extendedDisplayList2; //gDisplayList2 Ptr
    D_801A90F0_1844F0 = extendedDisplayList1 + displayListSize; //Gfx head
    D_800D6FB8_B23B8 = extendedDisplayList1; //Display List End
    D_80134FC0_1103C0 = arg0; //Gfx Thread Func (func_80026A30)

    D_800A6CA8_820A8 = 0; //Additional Scanlines

    func_8009CC40_78040(&D_801D8828_1B3C28);

    var_s1 = 0;
    gfxContext = &D_802047F0_1DFBF0;
    index = 0;
    do {
        bzero(gfxContext, sizeof(GfxContext));
        (&D_8020489B_1DFC9B)[var_s1] = index;
        gfxContext++;
        index += 1;
        var_s1 += sizeof(GfxContext);
    } while (index <= 0);
    bzero((void *) 0x803B5000, 0x4B000);
    func_80025D14_1114();
    func_80092E10_6E210(D_80134FC0_1103C0);
    func_80093090_6E490();
    index2 = 0;
    gfxContext2 = &D_802047F0_1DFBF0;
    do {
        poolIndex = 0;
        var_v1 = gfxContext2;
        do {
            var_v1->taskPoolStart[poolIndex] = 0;
            var_v1->taskPoolEnd[poolIndex] = 0;
            poolIndex += 1;
        } while (poolIndex < 16);
        index2 += 1;
        gfxContext2++;
    } while (index2 <= 0);
}

static void cover_sides(u8 r, u8 g, u8 b) {
    // The game's scissor is the 4:3 area, which would clip bars drawn outside it: open it to the whole screen.
    gEXPushScissor(D_801A90F0_1844F0++);
    gEXSetScissor(D_801A90F0_1844F0++, G_SC_NON_INTERLACE, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_RIGHT, 0, 0, 0, SCREEN_HEIGHT);
    gDPPipeSync(D_801A90F0_1844F0++);
    gDPSetCycleType(D_801A90F0_1844F0++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_801A90F0_1844F0++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetCombineMode(D_801A90F0_1844F0++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(D_801A90F0_1844F0++, 0, 0, r, g, b, 255);
    gEXTextureRectangle(D_801A90F0_1844F0++, G_EX_ORIGIN_LEFT, G_EX_ORIGIN_NONE, -16 * 4, 0, 0, SCREEN_HEIGHT * 4, 0, 0, 0,
                        1 << 10, 1 << 10);
    gEXTextureRectangle(D_801A90F0_1844F0++, G_EX_ORIGIN_NONE, G_EX_ORIGIN_RIGHT, SCREEN_WIDTH * 4, 0, 16 * 4,
                        SCREEN_HEIGHT * 4, 0, 0, 0, 1 << 10, 1 << 10);
    gDPPipeSync(D_801A90F0_1844F0++);
    gEXPopScissor(D_801A90F0_1844F0++);
}

// The close-up of the door mechanism in the tower cutscenes (event 0x18 in the forest, 0x27 at the lake) looks at a flat
// plate only as wide as a 4:3 screen, with the sky beyond it. The plate is one colour at its edges, so its sides
// continue in that colour. Told by the view of that shot: looking straight ahead (rotation 1:1) from a fixed place.
static bool door_plate_shot(void) {
    s32* view = (s32*)0x801D4760;
    return *(volatile u8*)0x801BC5B0 == 1 && view[0] == 0x10000000 && view[1] == 0 && view[2] == 0x10000000 &&
           view[5] == 0 && view[6] == 0x1BE && view[7] == 0x2E2;
}

// The mayor's thanks (event 0x1A) opens from further back than his office floor goes, which left the last rows of the
// screen black until the camera moves in. They're painted in the carpet's colour (lighter in the ruined office, area 4)
// before the scene, so only what the floor doesn't reach shows it.
static void paint_floor_end(void) {
    s32* view = (s32*)0x801D4760;
    if (*(volatile u16*)0x801BC5B0 != 0x011A || *(volatile u8*)0x801BC438 != 6 || view[0] != 0x10000000 ||
        view[2] != 0x10000000 || view[6] != 0x70 || view[7] < 0x320) {
        return;
    }
    gDPSetFillColor(D_801A90F0_1844F0++, *(volatile u8*)0x801BC439 == 4 ? FILL_COLOR(162, 45, 36) : FILL_COLOR(138, 37, 28));
    gDPFillRectangle(D_801A90F0_1844F0++, 0, D_800A6C9C_8209C - 12, D_800A6C9A_8209A - 1, D_800A6C9C_8209C - 1);
    gDPPipeSync(D_801A90F0_1844F0++);
}

//Main Draw
RECOMP_PATCH void func_800276EC_2AEC(s32 arg0) {
    s32 sp14;
    s32 uly;
    s32 ulx;
    s32 lrx;
    s32 lry;
    GfxTaskNode *temp_v0_5;
    Gfx *gfx;
    GfxContext *gfxContext;
    GfxContext *gfxContext2;
    Vp *viewport;
    Mtx *identMtx;
    Mtx *mtxprojectionMtx;
    u16 perspNorm;
    s32 width;
    u32 zbuffer;
    s32 unkMtx;
    s32 var_a0;
    s32 var_a2;
    s32 var_a3;
    s32 poolNum;
    s32 gfxContextIndex;
    u32 var_a2_2;
    u8 temp_a0_2;
    u8 temp_a0_3;
    u8 temp_v0;
    s32 colorDither;
    GfxTaskNode *gfxTaskNode;


    sp14 = -1;
    D_801A53D8_1807D8 = 0;
    var_a2 = 0;
    if (arg0 < 2) {
        D_801BC17C_19757C += 1;
        gfxContextIndex = 0;
        func_8002CAD0_7ED0();
        gfxContext = &D_802047F0_1DFBF0;
        gfx = D_800D6FB0_B23B0.dls[D_8020559C_1E099C];
        D_800D6FB8_B23B8 = gfx + 15360 * 10;
        D_801A90F0_1844F0 = gfx;
        D_80193C30_16F030 = -1;
        D_801A90F0_1844F0 = gfx;
        D_801A90F0_1844F0 = gfx + 1;
        gSPDisplayList(gfx++, &D_80224E80);

        //@recomp Enable RT64 enhancements
        gEXEnable(D_801A90F0_1844F0++);
        gEXSetRDRAMExtended(D_801A90F0_1844F0++, TRUE);
        gEXSetRefreshRate(D_801A90F0_1844F0++, 30);
        gEXForceTrueBilerp(D_801A90F0_1844F0++, G_EX_BILERP_ONLY);
        // recomp_printf("-----Begin Frame----- \n");
        //@recomp check if the camera has jumped this frame
        recomp_check_camera_jump();
        debug_log_frame(sWrapFrame || sTerrainWrapFrame);
        do {
            temp_v0 = gfxContext->fadeoutTimer;
            if (temp_v0 != 0) {
                temp_a0_2 = gfxContext->rgba.c.a;
                temp_a0_3 = temp_a0_2 + (((u8) gfxContext->primAlpha2 - temp_a0_2) / temp_v0);
                gfxContext->rgba.c.a = temp_a0_3;
                gfxContext->fadeoutTimer--;
                if (!(gfxContext->fadeoutTimer & 0xFF) && (gfxContext->rgba.c.a >= 0xF1) && !(
                        gfxContext->rgba.rgba32 & ~0xFF)) {
                    func_80089EA0_652A0();
                }
            }
            gfxContext++;
            gfxContextIndex++;
        } while (gfxContextIndex <= 0);
        gfxContextIndex = 0;
        do {
            gfxContext = &D_802047F0_1DFBF0;
            D_8019A6A4_175AA4 = gfxContext;
            if (gfxContext->bufferEnabled != 0) {
                uly = gfxContext->uly;
                ulx = gfxContext->ulx;
                lrx = gfxContext->lrx + 1;
                lry = gfxContext->lry + 1;
                if (gfxContextIndex == 0) {
                    uly = 0;
                    ulx = 0;
                    lrx = D_800A6C9A_8209A;
                    lry = D_800A6C9C_8209C;
                }
                gDPSetScissor(D_801A90F0_1844F0++, G_SC_NON_INTERLACE, ulx, uly, lrx, lry);
                if ((gfxContext->hiResEnabled != 0) && (D_800A6CA0_820A0 == 0)) {
                    zbuffer = D_801ADC84_189084;
                    width = D_800A6C9A_8209A - 1;

                    gDPSetDepthImage(D_801A90F0_1844F0++, OS_K0_TO_PHYSICAL(zbuffer));
                    gDPSetCycleType(D_801A90F0_1844F0++, G_CYC_FILL);
                    gDPSetColorImage(D_801A90F0_1844F0++, G_IM_FMT_RGBA, G_IM_SIZ_16b, width + 1,
                                     OS_K0_TO_PHYSICAL(zbuffer));
                    gDPSetFillColor(D_801A90F0_1844F0++, 0xFFFCFFFC);
                    gDPFillRectangle(D_801A90F0_1844F0++, 0, 0, width, D_800A6C9C_8209C - 1);
                    gDPPipeSync(D_801A90F0_1844F0++);
                }
                if (gfxContext->unk_A8 != 0) {
                    gDPSetColorImage(D_801A90F0_1844F0++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_800A6C9A_8209A,
                                     osVirtualToPhysical(D_80210980_1EBD80));
                    gDPSetFillColor(D_801A90F0_1844F0++,
                                    FILL_COLOR(gfxContext->bgPrimRed, gfxContext->bgPrimGreen, gfxContext->bgPrimBlue));
                    gDPFillRectangle(D_801A90F0_1844F0++, 0, 0, D_800A6C9A_8209A - 1, D_800A6C9C_8209C - 1);
                    gDPPipeSync(D_801A90F0_1844F0++);
                    paint_floor_end();
                }
                viewport = func_800281C8_35C8(0x10);
                mtxprojectionMtx = func_800281C8_35C8(0x40);
                identMtx = func_800281C8_35C8(0x40);
                if (((viewport != NULL) & (mtxprojectionMtx != NULL)) && (identMtx != NULL)) {
                    memcpy(viewport, &gfxContext->viewport, 0x10);
                    memcpy(mtxprojectionMtx, &gfxContext->projectionMtx, 0x40);
                    memcpy(identMtx, &gfxContext->identMtx, 0x40);
                    //@recomp Apply the mouse camera's field of view and near plane.
                    perspNorm = gfxContext->perspNorm;
                    mouse_camera_adjust_projection(mtxprojectionMtx, &perspNorm);
                    memcpy(&D_801AF370_18A770, mtxprojectionMtx, 0x40);

                    gSPViewport(D_801A90F0_1844F0++, viewport);
                    gSPPerspNormalize(D_801A90F0_1844F0++, perspNorm);
                    gSPMatrix(D_801A90F0_1844F0++, mtxprojectionMtx, G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
                    gSPMatrix(D_801A90F0_1844F0++, identMtx, G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);

                    // Original fog range: thinning it let the background show past the end of the loaded terrain.
                    // The mouse camera's closer near plane changes how depth maps to fog, so it's remapped to keep the
                    // fog at the same distances as the game's own camera.
                    {
                        s32 fogMul, fogOff;
                        if (mouse_camera_fog_factor(gfxContext->fogStart, gfxContext->fogEnd, &fogMul, &fogOff)) {
                            gEXSetFogFactor(D_801A90F0_1844F0, fogMul, fogOff);
                            D_801A90F0_1844F0 += 2;
                        } else {
                            gSPFogPosition(D_801A90F0_1844F0++, gfxContext->fogStart, gfxContext->fogEnd);
                        }
                    }
                    gDPSetFogColor(D_801A90F0_1844F0++, gfxContext->fogRed, gfxContext->fogGreen, gfxContext->fogBlue,
                                   gfxContext->fogAlpha);

                    poolNum = 0;
                    var_a3 = 4;
                    var_a2_2 = 0x1D800 * 16; //@recomp check using increased DL size
                    do {
                        gfxTaskNode = gfxContext->taskPoolStart[poolNum];
                        unkMtx = *(s32 *) ((u8 *) &gfxContext->taskPoolStart[poolNum] + 0x144);
                        if (unkMtx != D_801A53D8_1807D8) {
                            if (gfxTaskNode != NULL) {
                                D_801A53D8_1807D8 = unkMtx;
                                switch (unkMtx) {
                                    case 0:
                                        gSPLoadUcode(D_801A90F0_1844F0++, 0xA4770, 0xD1450);
                                        break;
                                    case 1:
                                        gSPLoadUcode(D_801A90F0_1844F0++, 0xA5B00, 0xD1870);
                                        break;
                                }
                                gSPMatrix(D_801A90F0_1844F0++, mtxprojectionMtx,
                                          G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
                                gSPMatrix(D_801A90F0_1844F0++, identMtx, G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
                            }
                        }

                        if (gfxTaskNode != NULL) {
                            do {
                                colorDither = G_CD_BAYER;
                                D_800D6FBC_B23BC =
                                        (u32) D_801A90F0_1844F0 - (u32) D_800D6FB0_B23B0.dls[D_8020559C_1E099C];
                                if (var_a2_2 >= D_800D6FBC_B23BC) {
                                    if ((sp14 == var_a3) && (D_80193C30_16F030 != sp14)) {
                                        gDPSetColorDither(D_801A90F0_1844F0++, colorDither);
                                    }
                                    sp14 = D_80193C30_16F030;
                                    //@recomp Basic Tagging, read ID from the padding
                                    recomp_interp(gfxTaskNode->unk14);
                                    terrain_trees_task(gfxTaskNode->unk14);
                                    gfxTaskNode->func(gfxTaskNode->arg);
                                    gEXPopMatrixGroup(D_801A90F0_1844F0++, G_MTX_MODELVIEW);
                                    gfxTaskNode = gfxTaskNode->next;
                                }
                            } while (gfxTaskNode != NULL);
                        }

                        poolNum += 1;
                    } while (poolNum < 16);
                    //@recomp Crosshair for the first person mouse camera, on top of the world and HUD.
                    mouse_camera_draw_crosshair();
                    if (gfxContext->rgba.c.a != 0) {
                        gSPDisplayList(D_801A90F0_1844F0++, &D_80224F68);
                        gDPSetPrimColor(D_801A90F0_1844F0++, 0, 0, gfxContext->rgba.c.r, gfxContext->rgba.c.g,
                                        gfxContext->rgba.c.b, gfxContext->rgba.c.a);
                        gSPTextureRectangle(D_801A90F0_1844F0++, ulx * 4, uly * 4, lrx * 4, lry * 4, 0, 0, 0, 1 << 10,
                                            1 << 10);
                        gDPPipeSync(D_801A90F0_1844F0++);
                        gDPSetAlphaDither(D_801A90F0_1844F0++, G_CD_BAYER);
                    }
                }
            }

            gfxContextIndex += 1;
        } while (gfxContextIndex <= 0);
        model_fixes_update();
        sMenuBgLast = sMenuBgSeen;
        sMenuBgSeen = 0;
        if (menu_scene() && gMenuScissor == 1) {
            cover_sides(0, 0, 0); //@recomp Cover the widescreen side bars of the 4:3 menus with flat black.
        } else if (door_plate_shot()) {
            cover_sides(73, 36, 49);
        }
        D_8019A6A4_175AA4 = 0;
        gDPFullSync(D_801A90F0_1844F0++);
        gSPEndDisplayList(D_801A90F0_1844F0++);
        D_800D6FBC_B23BC = (u32) D_801A90F0_1844F0 - (u32) D_800D6FB0_B23B0.dls[(u8) D_8020559C_1E099C];
        recomp_capture_scene(D_800D6FB0_B23B0.dls[(u8) D_8020559C_1E099C], !skip_all_interpolation && !sTerrainWrapFrame && !skip_terrain_interpolation, view_fraction());
        func_80092C6C_6E06C(D_800D6FB0_B23B0.dls[(u8) D_8020559C_1E099C], D_800D6FBC_B23BC, 0, 0x40001U);
        D_8020559C_1E099C = 1 - (u8) D_8020559C_1E099C;
    }

    //Reset Arena Pointers
    var_a2 = 0;
    gfxContext2 = &D_802047F0_1DFBF0;
    do {
        var_a0 = 0;
        do {
            gfxContext2->taskPoolStart[var_a0] = NULL;
            gfxContext2->taskPoolEnd[var_a0] = NULL;
            var_a0++;
        } while (var_a0 < 16);
        gfxContext2++;
        var_a2++;
    } while (var_a2 <= 0);

    temp_v0_5 = (&D_800D6FA0_B23A0)[D_8020559C_1E099C];
    D_800D6FA8_B23A8 = temp_v0_5;
    D_800D6FAC_B23AC = (void *) temp_v0_5 + 0x11000 * 16;

    //@recomp reset the interpolation flag after rendering frame
    set_all_interpolation_skipped(FALSE);
    sWrapFrame = FALSE;
    sTerrainWrapFrame = FALSE;
    skip_terrain_interpolation = FALSE;
}

void recomp_interp(u32 id) {
    if (all_interpolation_skipped() || gDbgNoInterp) {
        gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
        return;
    }

    if (sTerrainWrapFrame && (GET_TAG_ID(id) == TERRAIN_TAG_ID || GET_TAG_ID(id) == TERRAIN_XLU_TAG_ID || GET_TAG_ID(id) == TREE_TAG_ID)) {
        gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
        return;
    }

    if (gDbgSkipMask & (1 << GET_TAG_ID(id))) {
        gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
        return;
    }

    if (sWrapFrame && GET_TAG_ID(id) != TERRAIN_TAG_ID && GET_TAG_ID(id) != TREE_TAG_ID && GET_TAG_ID(id) != MEGAMAN_TAG_ID) {
        gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
        return;
    }

    switch (GET_TAG_ID(id)) {
        case TERRAIN_TAG_ID:
        case TREE_TAG_ID:
            if (skip_terrain_interpolation) {
                gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
            } else {
                gEXMatrixGroupDecomposedNormal(D_801A90F0_1844F0++, id, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
            }
            break;
        case SPRITE_TAG_ID:
        case 0:
            gEXMatrixGroupSkipAll(D_801A90F0_1844F0++, G_EX_ID_IGNORE, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
            break;
        default:
            gEXMatrixGroupDecomposedNormal(D_801A90F0_1844F0++, id, G_EX_PUSH, G_MTX_MODELVIEW, G_EX_EDIT_NONE);
    }
}

extern s32 D_801BC654_197A54; //Current Cutscene Pointer
s32 sPreviousCutscene = NULL;
// Some areas loop: when Mega Man crosses the edge he is moved by a whole chunk (7168 units in z in town) between two
// identical copies of the scenery. Terrain tiles are tagged by their map index, so the tiles seen on both sides
// (far ones, with the longer draw distance) would be interpolated across the jump. Instead the jump is added to the
// tag, so the same piece of scenery keeps its tag, and only actors, which stay where they are, skip interpolation.
extern u8 D_802049B0_1DFDB0[]; // Mega Man, position s16 x, y, z at +0x14.
#define WORLD_JUMP_MIN 3000
#define WORLD_CHUNK 7168
#define TERRAIN_TILE_SIZE 512
s32 gTerrainTagOffsetX = 0, gTerrainTagOffsetZ = 0;
static s16 sPreviousPlayerPos[3];

void recomp_check_camera_jump() {
    s32 i;
    if (D_801BC654_197A54 != sPreviousCutscene) {
        set_all_interpolation_skipped(TRUE);
    }
    sPreviousCutscene = D_801BC654_197A54;
    for (i = 0; i < 3; i++) {
        s32 pos = ((s16*)(D_802049B0_1DFDB0 + 0x14))[i];
        s32 delta = pos - sPreviousPlayerPos[i];
        s32 size = delta < 0 ? -delta : delta;
        sPreviousPlayerPos[i] = pos;
        if (size > WORLD_JUMP_MIN) {
            if (gDbgWrapMode == 2) {
                continue;
            }
            if (gDbgWrapMode == 3) {
                sTerrainWrapFrame = TRUE;
                continue;
            }
            if (gDbgWrapMode == 0 && i != 1 && size >= WORLD_CHUNK - 16 && size <= WORLD_CHUNK + 16) {
                if (i == 0) {
                    gTerrainTagOffsetX -= delta / TERRAIN_TILE_SIZE;
                } else {
                    gTerrainTagOffsetZ -= delta / TERRAIN_TILE_SIZE;
                }
                sWrapFrame = TRUE;
            } else {
                set_all_interpolation_skipped(TRUE);
            }
        }
    }
}

void set_all_interpolation_skipped(bool skipped) {
    skip_all_interpolation = skipped;
}

bool all_interpolation_skipped() {
    return skip_all_interpolation;
}

void rect_aspect_stretch() {
    gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_STRETCH);
}

void rect_aspect_auto() {
    gEXSetRectAspect(D_801A90F0_1844F0++, G_EX_ASPECT_AUTO);
}
