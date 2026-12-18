/* Modular unit boot/game_mode: GameMode_CanTransition, GameMode_GetCurrent, GameMode_Set and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

s32 GameMode_CanTransition(u8 target_mode) {
    switch ((GameMode)target_mode) {
        case GAME_MODE_PAUSE_ENTER:
        case GAME_MODE_PAUSE_EXIT:
        case GAME_MODE_DEATH_MENU_INIT:
        case GAME_MODE_MISSION_FAIL:
        case GAME_MODE_PAUSE_RETURN:
        case GAME_MODE_FADE_OUT_TO_MODE:
        case GAME_MODE_FADE_IN_TO_MODE:
        case GAME_MODE_FADE_STEP:
            if (gGameMode_Set_Buffer[0] != GAME_MODE_INGAME &&
                gGameMode_Set_Buffer[0] != GAME_MODE_CUTSCENE_CLEANUP) {
                return 0;
            }
            return 1;
        default:
            return 1;
    }
}

u32 GameMode_GetCurrent(void) {
    return (u32)gGameMode_Set_Buffer[0];
}

void GameMode_Set(u8 target_mode) {
    if (GameMode_CanTransition(target_mode) != 0) {
        gGameMode_Set_Buffer[0] = target_mode;
    }
}

void GameMode_SetWithSubmode(u8 target_mode, s8 submode) {
    if (GameMode_CanTransition(target_mode) != 0) {
        gGameMode_Set_Buffer[0] = target_mode;
        gGame_MainLoopTick_State_3 = (u8)submode;
    }
}
