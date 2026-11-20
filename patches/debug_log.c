#include "patches.h"
#include "mouse_camera.h"

// Game log in Portuguese (stdout.log, shown live by re/logwatch.ps1): one line only when a value changes, never per frame.

extern u8 D_802049B0_1DFDB0[]; // Mega Man.

extern s32 gDbgNoInterp, gDbgNoOverlap, gDbgDrawScale, gDbgSkipMask, gDbgWrapMode, gMenuScissor, gModelFix;
extern s32 gDbgForceAim, gAimDistance, gDbgForceMode, gFocusRange, gFocusAdjust;
extern s32 gDbgSkipPrompt, gDbgSkipSprint, gDbgSkipInput, gModernPad, gMapStickInvert, gDodgeCarry;
extern s32 gAimPoseFrame, gAimPose, gDbgBackSteer, gAimWalkSteer, gDbgFpStandPose, gAimLegs, gAimLegsSign;
extern s32 gFpArmHold, gFpBusterDown, gFpBusterAhead, gFpOtherDown, gFpOtherAhead, gFpKick;
extern s32 gSkyAspectFix, gSkyZoomRects, gSkyZoomPad, gFillTileHack;
extern s32 gDbgOverlap, gSeamLog, gSeamFallback, gSeamExact, gOvNoY, gSeamSums, gLodRestore;
extern float gFreeAimRaise, gAimFriction, gAimPull, gFocusAdjustSens;
extern float gSkyCalibrationH, gSkyCalibrationV, gSkyZoomDamp, gSkyLead, gSkyZoomForce;

// Keys poke.py changes by hand. Left out: values the code itself rewrites (pad drive, warp, steering, counters).
#define KEY(v) { #v, &v, 0 }
#define KEYF(v) { #v, &v, 1 }
static const struct { const char* name; void* addr; s32 isFloat; } sKeys[] = {
    KEY(gDbgNoInterp), KEY(gDbgNoOverlap), KEY(gDbgDrawScale), KEY(gDbgSkipMask), KEY(gDbgWrapMode), KEY(gMenuScissor),
    KEY(gModelFix), KEY(gDbgForceAim), KEY(gAimDistance), KEY(gDbgForceMode), KEY(gFocusRange), KEY(gFocusAdjust),
    KEY(gDbgSkipPrompt), KEY(gDbgSkipSprint), KEY(gDbgSkipInput), KEY(gModernPad), KEY(gMapStickInvert), KEY(gDodgeCarry),
    KEY(gAimPoseFrame), KEY(gAimPose), KEY(gDbgBackSteer), KEY(gAimWalkSteer), KEY(gDbgFpStandPose), KEY(gAimLegs),
    KEY(gAimLegsSign), KEY(gFpArmHold), KEY(gFpBusterDown), KEY(gFpBusterAhead), KEY(gFpOtherDown), KEY(gFpOtherAhead),
    KEY(gFpKick), KEY(gSkyAspectFix), KEY(gSkyZoomRects), KEY(gSkyZoomPad), KEY(gFillTileHack), KEY(gDbgOverlap),
    KEY(gSeamLog), KEY(gSeamFallback), KEY(gSeamExact), KEY(gOvNoY), KEY(gSeamSums), KEY(gLodRestore),
    KEYF(gFreeAimRaise), KEYF(gAimFriction), KEYF(gAimPull), KEYF(gFocusAdjustSens), KEYF(gSkyCalibrationH),
    KEYF(gSkyCalibrationV), KEYF(gSkyZoomDamp), KEYF(gSkyLead), KEYF(gSkyZoomForce),
};
#define KEY_COUNT (sizeof(sKeys) / sizeof(sKeys[0]))
static u32 sKeyBits[KEY_COUNT];
static bool sStarted = FALSE;

static s32 sScene = -1, sEntrance = -1, sCamMode = -1, sPlayerState = -1, sPause = -1, sDungeonMap = -1;
static u32 sMsgBits[4];

static const char* cam_mode_name(s32 mode) {
    return mode == MOUSE_CAMERA_FIRST_PERSON ? "1ª pessoa" : mode == MOUSE_CAMERA_THIRD_PERSON ? "3ª pessoa" : "original";
}

static void print_key(s32 i, u32 oldBits) {
    if (sKeys[i].isFloat) {
        f32 before = *(f32*)&oldBits;
        recomp_printf("[chave] %s: %.4f -> %.4f\n", sKeys[i].name, before, *(f32*)sKeys[i].addr);
    } else {
        recomp_printf("[chave] %s: %d -> %d\n", sKeys[i].name, (s32)oldBits, *(s32*)sKeys[i].addr);
    }
}

// Called by draw_distance_scale (gfx_patches.c), which only runs when an area loads.
void debug_log_draw_distance(s32 far, s32 scale) {
    static s32 sFar = -1, sScale = -1;
    s32 scaled = far * scale;
    if (far == sFar && scale == sScale) {
        return;
    }
    sFar = far;
    sScale = scale;
    // 0x7000 = far plane cap raised by us.rev1.toml.
    recomp_printf("[draw distance] área carregada: far original %d x%d = %d (teto 28672, aplicado %d)\n", far, scale,
                  scaled, scaled > 0x7000 ? 0x7000 : scaled);
}

// Once per rendered frame (gfx_patches.c). wrapFrame: the world loop happened this frame.
void debug_log_frame(bool wrapFrame) {
    u8* player = D_802049B0_1DFDB0;
    s32 scene = *(volatile u8*)0x801BC438;
    s32 entrance = *(volatile u8*)0x801BC439;
    s32 camMode = gDbgForceMode >= 0 ? gDbgForceMode : recomp_get_mouse_camera_mode();
    s32 state = player[0x8];
    s32 pause = *(volatile u32*)0x801D90C0 != 0;
    s32 dungeonMap = state != 0 && *(volatile u32*)0x8016271C == 2; // same test as DUNGEON_MAP_OPEN (mouse_camera.c)
    s32 i;

    if (scene != sScene || entrance != sEntrance) {
        if (sScene < 0) {
            recomp_printf("[cena] cena 0x%02X entrada %d\n", scene, entrance);
        } else {
            recomp_printf("[cena] cena 0x%02X entrada %d (antes 0x%02X / %d)\n", scene, entrance, sScene, sEntrance);
        }
        sScene = scene;
        sEntrance = entrance;
    }
    if (camMode != sCamMode) {
        if (sCamMode < 0) {
            recomp_printf("[câmera] %s%s\n", cam_mode_name(camMode), gDbgForceMode >= 0 ? " (gDbgForceMode)" : "");
        } else {
            recomp_printf("[câmera] %s -> %s%s\n", cam_mode_name(sCamMode), cam_mode_name(camMode),
                          gDbgForceMode >= 0 ? " (gDbgForceMode)" : "");
        }
        sCamMode = camMode;
    }
    if (state != sPlayerState) {
        if (sPlayerState < 0) {
            recomp_printf("[jogador] estado %d\n", state);
        } else {
            recomp_printf("[jogador] estado %d -> %d\n", sPlayerState, state);
        }
        sPlayerState = state;
    }
    if (pause != sPause) {
        if (sPause >= 0 || pause) {
            recomp_printf("[menu] pausa %s\n", pause ? "aberta" : "fechada");
        }
        sPause = pause;
    }
    if (dungeonMap != sDungeonMap) {
        if (sDungeonMap >= 0 || dungeonMap) {
            recomp_printf("[menu] mapa da dungeon %s\n", dungeonMap ? "aberto" : "fechado");
        }
        sDungeonMap = dungeonMap;
    }
    // Message windows: 0x801D8870, stride 0xC4; 0x80000000 = on screen, 0x2000 = Yes/No choice.
    for (i = 0; i < 4; i++) {
        u32 flags = *(volatile u32*)(0x801D8870 + i * 0xC4) & 0x80002000;
        if (flags != sMsgBits[i]) {
            if (flags & 0x80000000) {
                recomp_printf("[fala] janela %d aberta%s\n", i, (flags & 0x2000) ? " (Sim/Não)" : "");
            } else if (sMsgBits[i] & 0x80000000) {
                recomp_printf("[fala] janela %d fechada\n", i);
            }
            sMsgBits[i] = flags;
        }
    }
    if (wrapFrame) {
        recomp_printf("[volta do mundo] terreno pulou a interpolação neste frame\n");
    }
    for (i = 0; i < (s32)KEY_COUNT; i++) {
        u32 bits = *(u32*)sKeys[i].addr;
        if (sStarted && bits != sKeyBits[i]) {
            print_key(i, sKeyBits[i]);
        }
        sKeyBits[i] = bits;
    }
    sStarted = TRUE;
}
