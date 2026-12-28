#include "patches.h"
#include "common_structs.h"
#include "tag_terrain.h"
#include "tag_helper.h"

// extern u32 gCurrGfxTag;
extern bool skip_terrain_interpolation;

extern s32 gTerrainTagOffsetX, gTerrainTagOffsetZ;
extern Gfx* D_801A90F0_1844F0;
extern Gfx D_800CE9A0_A9DA0[]; // Material of the sea.
void func_8002C5A4_79A4(void*, Mtx*); // PSX style matrix to Mtx

void recomp_tag_terrain(u16 x, u16 z) {
    gCurrGfxTag = TAG_TERRAIN(x + gTerrainTagOffsetX, z + gTerrainTagOffsetZ);
}

void recomp_tag_terrain_transparent(u32 id) {
    gCurrGfxTag = TAG_TERRAIN_XLU(id);
}

extern s32 D_800CEA24_A9E24;
extern void* func_800869D0_61DD0;
extern void* func_800281C8_35C8(s32);
extern void func_800283A8_37A8(s8, s8, void*, void*);
typedef struct {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
} UnkStructTile;


s32 gFillTileHack = 1; // live switch (tools/re/poke.py)

// Tutorial sea (ovl2 func_8023BFF0, us.rev1.toml "Tutorial sea"): a 16x16 grid of 4096-unit quads fixed around the
// world origin, so far cameras saw it end. Moves the grid, in whole quads, to the camera: adds R * offset to each quad's
// view-space position (s32, so it isn't limited by the s16 positions the game feeds in). out = sp + 0x2C.
void sea_follow_camera(s32* out) {
    volatile s16* r = (volatile s16*)0x801D4760; // view rotation, Q12, rows at [0..2] [3..5] [6..8]
    volatile s32* t = (volatile s32*)0x801D4774; // view translation
    s32 camX = -((r[0] * t[0] + r[3] * t[1] + r[6] * t[2]) >> 12); // camera = -R^T * t
    s32 camZ = -((r[2] * t[0] + r[5] * t[1] + r[8] * t[2]) >> 12);
    s32 ox = (camX + 0x800) & ~0xFFF;
    s32 oz = (camZ + 0x800) & ~0xFFF;
    out[0] += (r[0] * ox + r[2] * oz) >> 12;
    out[1] += (r[3] * ox + r[5] * oz) >> 12;
    out[2] += (r[6] * ox + r[8] * oz) >> 12;
}

// Haze where that sea ends: its far edge is steps of quads, below the real horizon, and the clouds of the sky picture show
// through the water. A ring around the camera, solid at the edge and fading out over the sky and towards the near water, is
// drawn before the water (hides the clouds) and after it (hides the edge). It leaves no depth, so what is nearer covers it.
#define HAZE_SIDES 16
#define HAZE_RADIUS 27000
void sea_haze(void) {
    static const s16 sSin[HAZE_SIDES + 5] = { 0, 10332, 19092, 24945, 27000, 24945, 19092, 10332, 0, -10332, -19092, -24945, -27000,
        -24945, -19092, -10332, 0, 10332, 19092, 24945, 27000 }; // HAZE_RADIUS * sin(22.5 degrees * i)
    // Height under the camera, in 1/16 of the height of the camera over the sea, and opacity.
    static const s8 sRow[5] = { 34, 17, 11, 4, -4 };
    static const u8 sAlpha[5] = { 0, 255, 240, 80, 0 };
    volatile s16* r = (volatile s16*)0x801D4760; // the view, as above
    volatile s32* t = (volatile s32*)0x801D4774;
    s32 height = -0xA00 + ((r[1] * t[0] + r[4] * t[1] + r[7] * t[2]) >> 12);
    s32 view[8]; // same layout as the game's: s16 rotation[9], s32 position[3]
    Mtx* mtx;
    Vtx* vtx;
    s32 i, j;

    if (height <= 0) {
        return;
    }
    mtx = func_800281C8_35C8(sizeof(Mtx));
    vtx = func_800281C8_35C8(sizeof(Vtx) * 5 * (HAZE_SIDES + 1));
    if (mtx == NULL || vtx == NULL) {
        return;
    }
    memcpy(view, (void*)0x801D4760, sizeof(view));
    view[5] = view[6] = view[7] = 0;
    func_8002C5A4_79A4(view, mtx);

    gDPPipeSync(D_801A90F0_1844F0++);
    gDPSetCycleType(D_801A90F0_1844F0++, G_CYC_1CYCLE);
    gDPSetRenderMode(D_801A90F0_1844F0++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
    gDPSetCombineMode(D_801A90F0_1844F0++, G_CC_SHADE, G_CC_SHADE);
    gSPTexture(D_801A90F0_1844F0++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gSPClearGeometryMode(D_801A90F0_1844F0++, G_LIGHTING | G_CULL_BOTH | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(D_801A90F0_1844F0++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gSPMatrix(D_801A90F0_1844F0++, mtx, G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    for (i = 0; i <= HAZE_SIDES; i++) {
        for (j = 0; j < 5; j++) {
            Vtx_t* v = &vtx[i * 5 + j].v;
            v->ob[0] = sSin[i];
            v->ob[1] = height * sRow[j] / 16;
            v->ob[2] = sSin[i + 4];
            v->flag = 0;
            v->tc[0] = v->tc[1] = 0;
            v->cn[0] = 200;
            v->cn[1] = 226;
            v->cn[2] = 250;
            v->cn[3] = sAlpha[j];
        }
    }
    for (i = 0; i < HAZE_SIDES; i++) {
        gSPVertex(D_801A90F0_1844F0++, &vtx[i * 5], 10, 0);
        for (j = 0; j < 4; j++) {
            gSP2Triangles(D_801A90F0_1844F0++, j, j + 1, j + 5, 0, j + 1, j + 6, j + 5, 0);
        }
    }

    // Leaves the modes as the sea does.
    gDPPipeSync(D_801A90F0_1844F0++);
    gSPDisplayList(D_801A90F0_1844F0++, D_800CE9A0_A9DA0);
    gDPSetRenderMode(D_801A90F0_1844F0++, G_RM_FOG_SHADE_A, G_RM_AA_ZB_XLU_SURF2);
    D_801A90F0_1844F0->words.w0 = 0xFC4097FF; // its combiner
    D_801A90F0_1844F0->words.w1 = 0xFFFFFE38;
    D_801A90F0_1844F0++;
}

//render_fill_tile
RECOMP_PATCH void func_800868C0_61CC0(s16 arg0, s16 arg1, s16 arg2, s16 arg3) {
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    UnkStructTile* temp_v0;

    //TODO Remove when implementing draw distance patches, as it will be redundant
    //@recomp hardcode the tile dimensions to prevent graphical issues (gFillTileHack = 0 keeps the game's own, to compare)
    if (gFillTileHack) {
        arg0 = 0;
        arg2 = 0;
        arg1 = 0x7F;
        arg3 = 0x7F;
        if (D_800CEA24_A9E24 != 0) {
            *(volatile s32*)0x8017B220 = 0;
            *(volatile s32*)0x8017B224 = 0;
            *(volatile s32*)0x8017B228 = *(volatile u16*)0x802049AE;
            *(volatile s32*)0x8017B22C = *(volatile u16*)0x801D8C7A;
        }
    }

    if (D_800CEA24_A9E24 != 0) {
        temp_v0 = func_800281C8_35C8(8);
        if (temp_v0 != NULL) {
            var_v0 = arg0;
            if (var_v0 < 0) {
                var_v0 += 3;
            }
            temp_v0->unk0 = (s16) (var_v0 >> 2);

            var_v0_2 = arg2;
            if (var_v0_2 < 0) {
                var_v0_2 += 3;
            }
            temp_v0->unk4 = (s16) (var_v0_2 >> 2);

            var_v0_3 = arg1 + 4;
            if (var_v0_3 < 0) {
                var_v0_3 = arg1 + 7;
            }
            temp_v0->unk2 = (s16) (var_v0_3 >> 2);

            var_v0_4 = arg3 + 4;
            if (var_v0_4 < 0) {
                var_v0_4 = arg3 + 7;
            }
            temp_v0->unk6 = (s16) (var_v0_4 >> 2);

            //@recomp set map tile tag
            gCurrGfxTag = TAG_TERRAIN(0xFFFF, 0xFFFF);

            func_800283A8_37A8(0, 4, &func_800869D0_61DD0, temp_v0);
        }
    }
}

extern Tile D_801B5088_190488[1710];
extern Unk_801BC55C D_801BC55C_19795C;
//gesellshaft_clouds_loop
RECOMP_PATCH void func_80239A20_ovl25(Arg_80239A20_ovl25* arg0) {
    u16 var_v0;
    s32 iter;
    s16* zOffset;
    s16* unk2Ptr;
    s32 unkConst = 0x200;


    if (arg0->unk8 == 0) {
        if (D_801BC55C_19795C.unk2 == 0) {
            D_801BC55C_19795C.unk2 = -unkConst;

            zOffset = &D_801B5088_190488->v.z;
            iter = 0xC;

            loop_1:
            if (*(void**)((char*)D_801B5088_190488 + iter) != NULL) {
                *zOffset -= 0x200;
                zOffset += 0x6;
                iter += 0xC;
                goto loop_1;
            }

        }
        arg0->unk8 = (u8) (arg0->unk8 + 1);
        return;
    }


    zOffset = &D_801B5088_190488->v.z;
    iter = 0xC;
    unk2Ptr = &D_801BC55C_19795C.unk2;
    *unk2Ptr = *unk2Ptr + 0x40;

    loop_7:
        if (*(void**)((char*)D_801B5088_190488 + iter) != NULL) {
            if (*unk2Ptr == unkConst) {
                var_v0 = *zOffset - 0x3C0;
            } else {
                var_v0 = *zOffset + 0x40;
            }

            *zOffset = var_v0;
            zOffset += 0x6;
            iter += 0xC;
            goto loop_7;
        }

    if (D_801BC55C_19795C.unk2 == 0x200) {
        D_801BC55C_19795C.unk2 = -0x200;

        //@recomp skip interpolation when resetting the position of the cloud terrain
        skip_terrain_interpolation = TRUE;
    }
}
