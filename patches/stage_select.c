#include "patches.h"
#include "stage_select.h"

// Stage select (Debug tab, --stage; list in assets/stages.json, host side in src/game/debug.cpp).
// One path for every jump: from the game, the game's own Reset (func_8003DEBC) brings the title up, and the title starts
// the scene the way Load Data does. Both hooks (us.rev1.toml) run on the main task, in the logic phase of its loop.

void func_8003DEBC_192BC(void);           // Reset: cleans up and goes to the title
void func_8003E1B8_195B8(void);           // the game's main loop
void func_800292E8_46E8(void* mainLoop);  // restarts the main task with another loop; doesn't return
void func_80061724_3CB24(void);           // stops the music
void func_800601D0_3B5D0(s32 fromSave);   // story flags: 0 clears them
void func_80060690_3BA90(s32 event);      // starts an event (cutscene)
s32 func_80074DEC_501EC(void);            // 0 = the save buffer is valid

#define FLAG_BYTES 0x100
#define SAVE_BUFFER ((u8*)0x80193C70)
#define STORY_FLAGS ((u8*)0x802055A8)
#define GAME_STATE (((volatile s8*)0x801BC3E8)[0]) // 0 init, 1-2 loading, 3 playing, 4 pause, 6 save menu, 9 Game Over
#define GAME_SUBSTATE (((volatile s8*)0x801BC3E8)[1])
#define SCENE ((volatile u8*)0x801BC438) // scene, area, chapter, chapter after the next door
#define ENTRY_MODE (*(volatile u8*)0x801BC46A)
#define ARRIVAL ((volatile u8*)0x802047B8) // filled by doors: position, angle, scene, area, fade
#define ARRIVAL_POS ((volatile s16*)0x802047C0)
#define SUPPORT_CAR (*(volatile u8*)0x801BC460) // 1 = Roll drives it around; its scene and area come next
#define SAVE_MENU (*(volatile u16*)0x801FFBC0)
#define SAVE_SLOT (*(volatile u8*)0x801A9061)
#define TITLE_STATE (*(volatile s8*)0x801A5448) // 0 attract, 1 loading, 2 logo, 4 menu, 5 Load Data
#define FADE (*(volatile s16*)0x801FF39A)
#define PLAYER_ACTIVE (*(volatile u8*)0x802049B0)
#define PLAYER_LIFE (*(volatile s16*)0x80204A1E)
#define PLAYER_LIFE_MAX (*(volatile s16*)0x80204A60)

#define NO_EVENT 0xFF
#define LATE_FRAMES 36 // 1.2 s: missions with steps only see a flag that turns on after they are running

// Filled by recomp_stage_start.
static struct {
    u8 scene, area, chapter, event;
    u8 noPos, pad;
    s16 pos[4]; // x, y, z, angle
    u8 set[FLAG_BYTES];
    u8 late[FLAG_BYTES];
} sStage;
static bool sArriving = FALSE;
static s32 sLateFrames = 0;

static void add_flags(const u8* flags) {
    s32 i;
    for (i = 0; i < FLAG_BYTES; i++) {
        STORY_FLAGS[i] |= flags[i];
    }
}

static void set_flag(s32 n) {
    STORY_FLAGS[n >> 3] |= 0x80 >> (n & 7);
}

// Runs between the game's init, which has just restored Mega Man from the save, and the loading of the scene.
static void arrive(void) {
    s32 i;

    SCENE[0] = sStage.scene;
    SCENE[1] = sStage.area;
    SCENE[2] = SCENE[3] = sStage.chapter;
    ENTRY_MODE = 0; // as through a door: the missions run
    for (i = 0; i < 3; i++) {
        ARRIVAL_POS[i] = sStage.pos[i];
    }
    ARRIVAL_POS[5] = sStage.pos[3];
    ARRIVAL[0x15] = sStage.noPos; // 1 = the scene's own starting point
    ARRIVAL[0x16] = sStage.scene;
    ARRIVAL[0x17] = sStage.area;
    ARRIVAL[0x18] = 2; // fade in
    SUPPORT_CAR = 0; // where the save left it parked: some chapters don't load its model, and the game crashes placing it
    func_800601D0_3B5D0(0);
    set_flag(0x1FE); // these three are set by the init
    set_flag(0x38A);
    set_flag(0x3C7);
    set_flag(0x1FF); // missions on
    add_flags(sStage.set);
}

void stage_select_game(void) {
    s32 state = GAME_STATE;

    if (state == 1 && GAME_SUBSTATE == 0) {
        if (sArriving) {
            sArriving = FALSE;
            sLateFrames = LATE_FRAMES;
            arrive();
        } else if (ENTRY_MODE & 1) {
            recomp_stage_note_slot(SAVE_SLOT);
        }
    }
    if (sLateFrames == LATE_FRAMES) {
        add_flags(sStage.set); // again: the loading clears the ones from 0x600 on, then chooses files by them
    }
    if (state == 3) {
        if (sLateFrames == LATE_FRAMES && (sStage.scene == 1 || sStage.scene == 2)) {
            PLAYER_ACTIVE &= ~3; // the opening has no ground, and its first event waits for Mega Man to stand on it
        }
        if (sLateFrames > 0 && --sLateFrames == 0) {
            add_flags(sStage.late);
            if (sStage.event != NO_EVENT) {
                func_80060690_3BA90(sStage.event);
                sStage.event = NO_EVENT;
            }
        }
        if (PLAYER_LIFE >= 0 && recomp_stage_invincible()) {
            PLAYER_LIFE = PLAYER_LIFE_MAX;
        }
    }
    // Same conditions as the Reset the game does on its own (0x8003E248).
    if (state >= 3 && state != 6 && SAVE_MENU == 0 && recomp_stage_pending()) {
        func_8003DEBC_192BC();
    }
}

// Start of func_80060690: the stage's event takes the place of the one the scene's mission opens with, so that a cutscene
// from the middle of the mission still gets what the mission prepares.
s32 stage_select_event(s32 event) {
    if (sLateFrames > 0 && sStage.event != NO_EVENT) {
        event = sStage.event;
        sStage.event = NO_EVENT;
    }
    return event;
}

void stage_select_title(void) {
    if (!recomp_stage_pending()) {
        recomp_stage_end();
        return;
    }
    if (TITLE_STATE < 2 || FADE != 0) {
        return; // still loading what the HUD, the sky and the texts need
    }
    recomp_stage_start((u8*)&sStage, SAVE_BUFFER);
    ENTRY_MODE = func_80074DEC_501EC() == 0 ? 1 : 0; // no save: Mega Man starts as in a new game
    sArriving = TRUE;
    TITLE_STATE = 0; // as Load Data leaves it
    func_80061724_3CB24();
    func_800292E8_46E8((void*)func_8003E1B8_195B8);
}
