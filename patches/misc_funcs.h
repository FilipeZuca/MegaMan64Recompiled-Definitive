#ifndef __RECOMP_FUNCS_H__
#define __RECOMP_FUNCS_H__

#include "patch_helpers.h"

DECLARE_FUNC(void, recomp_load_overlays, u32 rom, void* ram, u32 size);
DECLARE_FUNC(void, recomp_puts, const char* data, u32 size);
// 1 while the characters cast real shadows (Graphics menu).
DECLARE_FUNC(s32, recomp_get_shadows);
DECLARE_FUNC(s32, recomp_get_solid_trees);
DECLARE_FUNC(void, recomp_set_player_shadow, s32 percent);
DECLARE_FUNC(void, recomp_capture_scene, void* displayList, s32 interpolated, s32* viewFraction);
DECLARE_FUNC(void, recomp_exit);

#endif
