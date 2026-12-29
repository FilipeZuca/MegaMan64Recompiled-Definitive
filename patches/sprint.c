#include "patches.h"
#include "input.h"
#include "mouse_camera.h"

// Moves an actor by a velocity in its own frame (forward, vertical, side), with collision.
extern void func_8004DA90_28E90(u8* actor, s32 forward, s32 vertical, s32 side);
extern u8 D_802049B0_1DFDB0[]; // Mega Man.

// Diagonal movement while aiming or focused: the game stops Mega Man when forward/back and a side step are held
// together, so the camera patch leaves only the side step to the game and sets this to +1 (forward) or -1 (back);
// the forward/back part is then added to the side step's movement here.
s32 gAimDiagonal = 0;
s32 gAimSteer = 0, gAimSteerYaw = 0; // set by mouse_camera_player_input: strafe along this yaw instead
s32 gDodgeSteerYaw = -1; // set by dodge_steer (mouse_camera.c): the hop moves along this yaw (-1 = no dodge)
float gAimDiagLateral = 0.7071f, gAimDiagForward = 0.7071f; // The side step and forward/back share of the stick (unit vector).

// How strongly the sprint effects (camera pull back, wider FOV, vignette) apply, 0..1, eased each frame.
float gSprintAmount = 0.0f;
static s32 sNotWalkingFrames = 0;
// Movement feel: the sprint speed builds up and drops off gradually, walking starts with a short ramp, and when Mega
// Man stops he glides a few frames instead of halting dead.
static float sSprintSpeed = 0.0f;   // 0..1 share of the extra sprint speed, eased.
static float sWalkRamp = 1.0f;      // Walk speed multiplier while starting to walk.
static s32 sGlideForward = 0;       // Last forward/side velocity applied, carried on after stopping.
static s32 sGlideSide = 0;
static u16 sGlideYaw = 0;           // Heading of that velocity: a side step does not go where he faces.
static bool sMovedThisFrame = FALSE;
#define WALK_RAMP_START 0.45f
#define WALK_RAMP_RATE 0.18f
#define SPRINT_SPEED_IN 0.06f
#define SPRINT_SPEED_OUT 0.12f
#define GLIDE_DECAY 0.6f
extern void func_8006FC34_4B034(u8* actor, s16 forward, s16 vertical, s16 side);
// Mega Man must be walking (state 1, substate 2) to keep sprinting; brief interruptions are tolerated.
#define SPRINT_STOP_FRAMES 12
s32 gLandFlow = 1; // live (poke.py): 0 = the sprint ends in the air and every landing stops Mega Man, like the original
s32 gDbgSprint = 0; // debug (land.py): acts as if the sprint button had been clicked
// Falling (substate 7) or jumping (substate 8, landing included).
#define PLAYER_AIRBORNE(p) (gLandFlow && (gGameplay & GAMEPLAY_SMOOTH_MOVEMENT) && (p)[0x8] == 1 && ((p)[0x9] == 7 || (p)[0x9] == 8))

// Called once per game frame from the player input hook.
void sprint_frame_update(void) {
    u8* player = D_802049B0_1DFDB0;
    bool walking = player[0x8] == 1 && player[0x9] == 2;
    bool airborne = PLAYER_AIRBORNE(player);
    bool sprinting = recomp_get_sprint_held() != 0 || gDbgSprint;

    if (sprinting && !walking && !airborne) {
        if (++sNotWalkingFrames > SPRINT_STOP_FRAMES) {
            recomp_stop_sprint();
            gDbgSprint = 0;
            sprinting = FALSE;
        }
    } else {
        sNotWalkingFrames = 0;
    }
    // Ease in over ~10 frames and out a bit faster. A jump keeps what the run had built up.
    if (sprinting && airborne) {
    } else if (sprinting && walking) {
        gSprintAmount += (1.0f - gSprintAmount) * 0.12f;
    } else {
        gSprintAmount -= gSprintAmount * 0.18f;
    }
    if (gSprintAmount < 0.001f) {
        gSprintAmount = 0.0f;
    }
    if (sprinting && airborne) {
    } else if (sprinting && walking) {
        sSprintSpeed += (1.0f - sSprintSpeed) * SPRINT_SPEED_IN;
    } else {
        sSprintSpeed -= sSprintSpeed * SPRINT_SPEED_OUT;
    }

    if (!(gGameplay & GAMEPLAY_SMOOTH_MOVEMENT)) {
        sWalkRamp = 1.0f;
        sGlideForward = sGlideSide = 0;
    } else if (walking) {
        sWalkRamp += (1.0f - sWalkRamp) * WALK_RAMP_RATE;
    } else if (airborne && *(s16*)(player + 0x44) != 0) {
        sWalkRamp = 1.0f; // already moving when he lands
        sGlideForward = sGlideSide = 0;
    } else {
        sWalkRamp = WALK_RAMP_START;
        // Just stopped on the ground (standing, state 1 substate 0 or 1): glide off the last velocity.
        if (!sMovedThisFrame && player[0x8] == 1 && player[0x9] <= 1 && (sGlideForward != 0 || sGlideSide != 0)) {
            sGlideForward = (s32)(sGlideForward * GLIDE_DECAY);
            sGlideSide = (s32)(sGlideSide * GLIDE_DECAY);
            if (sGlideForward * sGlideForward + sGlideSide * sGlideSide > 24 * 24) {
                u16 facing = *(u16*)(player + 0x56);
                *(u16*)(player + 0x56) = sGlideYaw;
                func_8004DA90_28E90(player, sGlideForward, 0, sGlideSide);
                *(u16*)(player + 0x56) = facing;
            } else {
                sGlideForward = sGlideSide = 0;
            }
        } else if (player[0x8] != 1) {
            sGlideForward = sGlideSide = 0;
        }
    }
    sMovedThisFrame = FALSE;
}

// Sprint speed as a ratio of the walk speed.
#define SPRINT_NUM 3
#define SPRINT_DEN 2
#define WALK_SPEED 0x200

// Dodge (mouse_camera.c dodge_steer): moves Mega Man along a yaw, with collision, while the game holds him still
// before the hop; the walking glide is dropped so it does not push the old way.
void dodge_carry(s32 yaw, s32 speed) {
    u8* player = D_802049B0_1DFDB0;
    u16 facing = *(u16*)(player + 0x56);
    *(u16*)(player + 0x56) = (u16)yaw;
    func_8004DA90_28E90(player, speed, 0, 0);
    *(u16*)(player + 0x56) = facing;
    sGlideForward = sGlideSide = 0;
}

// Called by the landing (func_8006AF8C phase 6, hook in us.rev1.toml), which holds Mega Man still until its animation
// ends (+0xA7 = -1). With the direction of the jump still held the game's own next step is to walk that way, so the
// animation is marked as finished; this frame's move is made here, the walk only starts moving on the next one.
void land_flow(u8* player) {
    static const u8 directions[4] = { 0x24, 0x2C, 0x26, 0x2E }; // +0x100: forward, strafe left, back, strafe right
    u16 held = *(u16*)(player + 0x11C);
    u8 mode = player[0x112];

    if (!gLandFlow || !(gGameplay & GAMEPLAY_SMOOTH_MOVEMENT) || player != D_802049B0_1DFDB0 || mode > 3 || player[0x9] != 8 ||
        (held & *(u16*)(player + 0x134)) || !(held & *(u16*)(player + 0x100 + directions[mode]))) {
        return;
    }
    player[0xA7] = 0xFF;
    func_8006FC34_4B034(player, *(s16*)(player + 0x44), 0, *(s16*)(player + 0x48));
}

// move_actor_local
RECOMP_PATCH void func_8006FC34_4B034(u8* actor, s16 forward, s16 vertical, s16 side) {
    s32 diagonalForward = 0;
    // @recomp L3 sprint: Mega Man on the ground (state 1) and walking (substate 2) moves faster. Movement still goes
    // through the game's collision below, so walls and ledges behave as usual.
    if (actor == D_802049B0_1DFDB0 && actor[0x8] == 1 && actor[0x9] == 2) {
        // Walking: ramp in after starting, and blend toward the sprint speed as it builds up.
        float scale = sWalkRamp * (1.0f + (float)(SPRINT_NUM - SPRINT_DEN) / SPRINT_DEN * sSprintSpeed);
        forward = (s16)(forward * scale);
        side = (s16)(side * scale);
        sGlideForward = forward;
        sGlideSide = side;
        sGlideYaw = gAimSteer != 0 ? (u16)gAimSteerYaw : (u16)(*(u16*)(actor + 0x56) - *(u16*)(actor + 0x116));
        sMovedThisFrame = TRUE;
    }

    // In the air the game already goes faster than the walk (0x280), but slower than the sprint: keep the sprint's speed.
    if (actor == D_802049B0_1DFDB0 && PLAYER_AIRBORNE(actor) && sSprintSpeed > 0.0f) {
        s32 limit = WALK_SPEED * SPRINT_NUM / SPRINT_DEN;
        s32 speed = forward < 0 ? -forward : forward;
        s32 fast = (s32)(speed * (1.0f + (float)(SPRINT_NUM - SPRINT_DEN) / SPRINT_DEN * sSprintSpeed));
        if (fast > limit) {
            fast = speed > limit ? speed : limit;
        }
        forward = (s16)(forward < 0 ? -fast : fast);
    }

    // Dodge hop (substate 9): the game's first moving frames go to the natural side before it applies the strafe offset
    // (dodgeframes.py), so every hop move goes straight along the wanted heading at the game's speed.
    if (actor == D_802049B0_1DFDB0 && gDodgeSteerYaw >= 0 && actor[0x8] == 1 && actor[0x9] == 9) {
        u16 yaw = *(u16*)(actor + 0x56);
        s32 speed = (s32)__builtin_sqrtf((float)forward * forward + (float)side * side);
        *(u16*)(actor + 0x56) = (u16)gDodgeSteerYaw;
        func_8004DA90_28E90(actor, speed, vertical, 0);
        *(u16*)(actor + 0x56) = yaw;
        // The game rewrites the strafe offset to a quarter turn on the 3rd moving frame; keep the steered one so the
        // model is not drawn turned for that frame (dodge_steer only fixes it on the next frame).
        *(s16*)(actor + 0x116) = (s16)((((s32)yaw - gDodgeSteerYaw + 0x800) & 0xFFF) - 0x800);
        return;
    }

    if (actor == D_802049B0_1DFDB0 && gAimSteer != 0) {
        u16 yaw = *(u16*)(actor + 0x56);
        *(u16*)(actor + 0x56) = (u16)gAimSteerYaw;
        func_8004DA90_28E90(actor, forward, vertical, side);
        *(u16*)(actor + 0x56) = yaw;
        return;
    }

    // Aiming or focused with a diagonal held: the game strafes by moving "forward" along a heading turned a quarter of a
    // turn (+0x116), so that move is the side step and the forward/back part has to be a second move along Mega Man's
    // own facing, split by the stick's angle (unit vector) so the speed is the same in every direction.
    if (actor == D_802049B0_1DFDB0 && gAimDiagonal != 0 && forward != 0) {
        diagonalForward = (s32)(forward * gAimDiagForward);
        forward = (s32)(forward * gAimDiagLateral);
    }

    *(u16*)(actor + 0x56) -= *(u16*)(actor + 0x116);
    func_8004DA90_28E90(actor, forward, vertical, side);
    *(u16*)(actor + 0x56) += *(u16*)(actor + 0x116);
    if (diagonalForward != 0) {
        func_8004DA90_28E90(actor, diagonalForward, 0, 0);
    }
}
