#ifndef MOUSE_CAMERA_H
#define MOUSE_CAMERA_H

#include "patch_helpers.h"

typedef enum {
    MOUSE_CAMERA_OFF = 0,
    MOUSE_CAMERA_THIRD_PERSON = 1,
    MOUSE_CAMERA_FIRST_PERSON = 2,
} MouseCameraMode;

DECLARE_FUNC(s32, recomp_get_mouse_camera_mode);
// Mouse movement since the previous call, scaled by the mouse sensitivity.
DECLARE_FUNC(void, recomp_get_mouse_camera_deltas, float* x, float* y);
// Horizontal field of view in degrees at 4:3.
DECLARE_FUNC(s32, recomp_get_mouse_camera_fov);
// Whether over the shoulder aiming (right mouse button in third person) is held.
DECLARE_FUNC(s32, recomp_get_mouse_camera_aim);
// Mouse wheel notches scrolled since the previous call, positive when scrolling up.
DECLARE_FUNC(s32, recomp_get_mouse_camera_wheel);
// Presses of the Camera Distance input (Create by default) since the previous call.
DECLARE_FUNC(s32, recomp_get_camera_distance_presses);
// R3 presses since the previous call (target focus).
DECLARE_FUNC(s32, recomp_get_focus_presses);
DECLARE_FUNC(s32, recomp_get_prompt_style);
// What is bound to one of the game's buttons (N64 bit) on the device in use: the glyph of draw_pad_glyph, or on the
// keyboard the key's name in label (PROMPT_LABEL_SIZE characters). -1 = nothing.
#define PROMPT_LABEL_SIZE 8
#define PROMPT_LOCK_ON 0x10000 // instead of a button of the game
#define PROMPT_MOUSE_FIRST 0x20000 // a mouse button before a key
DECLARE_FUNC(s32, recomp_get_prompt_binding, u32 button, char* label);
DECLARE_FUNC(s32, recomp_get_first_person_fog);
// Texture filter from the Graphics menu: 0 three-point, 1 bilinear, 2 bilinear with point sampled terrain.
DECLARE_FUNC(s32, recomp_get_texture_filter);
// Non-zero while a menu or dialogue reads the pad: the first person stick strafe (controls.cpp) is skipped.
DECLARE_FUNC(void, recomp_set_pad_menu, s32 menu);
// Distance from the camera to what Mega Man aims at, 0 when he doesn't aim. For the depth of field (Graphics menu).
DECLARE_FUNC(void, recomp_set_aim_distance, s32 distance);
// The gameplay switches and the button layout (General menu), read into gGameplay once per frame. Same values as
// zelda64::GameplayFeature.
#define GAMEPLAY_SPRINT (1 << 0)
#define GAMEPLAY_DODGE (1 << 1)
#define GAMEPLAY_AIM (1 << 2)
#define GAMEPLAY_ITEM_MAGNET (1 << 3)
#define GAMEPLAY_SMOOTH_MOVEMENT (1 << 4)
#define GAMEPLAY_MODERN_LAYOUT (1 << 5)
DECLARE_FUNC(s32, recomp_get_gameplay);
extern s32 gGameplay;
// 1 while the HD texture pack is on; read into gHdTextures once per frame.
DECLARE_FUNC(s32, recomp_get_hd_textures);
extern s32 gHdTextures;

// Inside Roll's support car (game state 5): text boxes and a room of its own, drawn with the menu callbacks (0x801D90C0) set.
#define SUPPORT_CAR_OPEN (*(volatile u8*)0x801BC3E8 == 5)

#ifdef MIPS
bool mouse_camera_adjust_projection(Mtx* projection, u16* perspNorm);
bool mouse_camera_fog_factor(s32 start, s32 end, s32* mul, s32* off);
void mouse_camera_draw_crosshair(void);
s32* view_fraction(void);
#endif

#endif //MOUSE_CAMERA_H
