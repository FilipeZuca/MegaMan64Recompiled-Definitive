#include "patches.h"
#include "mouse_camera.h"

extern u8 D_802049B0_1DFDB0[];      // Mega Man.
extern u16 D_800BD18C_9858C[];      // Pickup reach per drop kind (+3) and size (+0xA): 9, 12, 18, 24.
extern u16 D_800BD1CC_985CC[];      // Zenny per size, rows of 8 by difficulty; energy rows start 4 entries later.
extern s8 D_801BC443_197843;        // Difficulty (row of the amount tables).
extern void func_80070E98_4C298(s32 amount, s32 arg1, s32 arg2); // Adds zenny.
extern void func_80070F38_4C338(s32 amount, s32 arg1);           // Restores energy.

// Extra reach for zenny and energy drops, on every axis (live, poke.py). The game's own pickup box is reach + 50 each
// way (+100 upward): 59-74 units, so Mega Man had to walk right over the drops. Inside the extra reach the drop is
// pulled toward Mega Man and picked up once it reaches the game's box, so the pickup animation (it pops up from where
// it is) plays on him instead of far away.
s32 gDropPickupExtra = 150;
s32 gDropPullPercent = 30; // share of the gap the drop closes per frame (live)
#define DROP_PULL_HEIGHT 60 // pulled toward his chest, not his feet (+Y is down)

// Step toward a gap: gDropPullPercent of it, at least 8 units so the last stretch doesn't crawl.
static s32 drop_pull_step(s32 gap) {
    s32 step = gap * gDropPullPercent / 100;
    if (step < 8 && step > -8) {
        step = gap > 8 ? 8 : (gap < -8 ? -8 : gap);
    }
    return step;
}

static bool drop_in_box(s32 dx, s32 dy, s32 dz, s32 reach) {
    // Same bounds as the game: +Y is down, so it reaches 50 further above Mega Man's feet than below.
    return dx >= -reach && dx <= reach && dz >= -reach && dz <= reach && dy >= -reach && dy <= reach + 50;
}

// Drop pickup (fx list 0x801ADD70, kind 0x87): the game's box test against Mega Man's position, plus the pull.
RECOMP_PATCH void func_80079AC8_54EC8(u8* drop) {
    s32 size = drop[0xA];
    s32 reach = D_800BD18C_9858C[drop[3] * 4 + size] + 50;
    s16* pos = (s16*)(drop + 0x38);
    s32 dx = *(s16*)(D_802049B0_1DFDB0 + 0x14) - pos[0];
    s32 dy = *(s16*)(D_802049B0_1DFDB0 + 0x16) - pos[1];
    s32 dz = *(s16*)(D_802049B0_1DFDB0 + 0x18) - pos[2];

    if (!drop_in_box(dx, dy, dz, reach)) {
        if ((gGameplay & GAMEPLAY_ITEM_MAGNET) && drop_in_box(dx, dy, dz, reach + gDropPickupExtra)) {
            pos[0] += drop_pull_step(dx);
            pos[1] += drop_pull_step(dy - DROP_PULL_HEIGHT);
            pos[2] += drop_pull_step(dz);
        }
        return;
    }
    // The pickup animation rises from here: start it on Mega Man, not at the edge of the box (see the rise below).
    pos[0] = *(s16*)(D_802049B0_1DFDB0 + 0x14);
    pos[2] = *(s16*)(D_802049B0_1DFDB0 + 0x18);
    drop[8] = 5;
    if (drop[3] == 0) {
        func_80070E98_4C298(D_800BD1CC_985CC[D_801BC443_197843 * 8 + size], 0, 0);
    } else {
        func_80070F38_4C338(D_800BD1CC_985CC[D_801BC443_197843 * 8 + 4 + size], 0);
    }
}

extern void func_800319B4_CDB4(s32 arg0, void* arg1);
extern u16 D_800BD124_98524[]; // Shrink per frame (<< 3) of a picked up drop, by size.

// Picked up drop rising and shrinking (state 6), same as the game, but it keeps over Mega Man while he walks on
// instead of staying where it was picked up (which looked like it was thrown away).
RECOMP_PATCH void func_800798B8_54CB8(u8* drop) {
    s16 size = *(s16*)(drop + 0x3E);
    *(s16*)(drop + 0x26) = 0;
    *(s16*)(drop + 0x24) = 0;
    *(s16*)(drop + 0x22) = 0;
    *(s16*)(drop + 0x1E) = 0;
    *(s16*)(drop + 0x1C) = 0;
    *(s16*)(drop + 0x1A) = 0;
    *(s16*)(drop + 0x28) = size >> 1;
    *(s16*)(drop + 0x18) = size >> 1;
    *(s16*)(drop + 0x20) = size;
    func_800319B4_CDB4(0x180, drop + 0x18);
    *(s16*)(drop + 0x2E) += *(s16*)(drop + 0x34);
    *(s16*)(drop + 0x3A) += *(s16*)(drop + 0x2E);
    *(s16*)(drop + 0x3E) -= D_800BD124_98524[drop[0xA]] >> 3;
    //@recomp follow Mega Man.
    *(s16*)(drop + 0x38) = *(s16*)(D_802049B0_1DFDB0 + 0x14);
    *(s16*)(drop + 0x3C) = *(s16*)(D_802049B0_1DFDB0 + 0x18);
    if (*(s16*)(drop + 0x2E) >= 0) {
        drop[8]++;
    }
}
