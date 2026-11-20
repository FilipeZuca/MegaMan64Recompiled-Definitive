#include "patches.h"
#include "common_structs.h"
#include "tag_terrain.h"
#include "tag_helper.h"

// extern u32 gCurrGfxTag;
extern bool skip_terrain_interpolation;

extern s32 gTerrainTagOffsetX, gTerrainTagOffsetZ;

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
