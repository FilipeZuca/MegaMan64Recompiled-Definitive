#ifndef __STAGE_SELECT_H__
#define __STAGE_SELECT_H__

#include "patch_helpers.h"

DECLARE_FUNC(s32, recomp_stage_pending);
DECLARE_FUNC(void, recomp_stage_start, u8* stage, u8* saveBuffer); // from here on the game uses a copy of the save file
DECLARE_FUNC(void, recomp_stage_end);                               // back to the player's own save file
DECLARE_FUNC(void, recomp_stage_note_slot, s32 slot);
DECLARE_FUNC(s32, recomp_stage_invincible);

#endif
