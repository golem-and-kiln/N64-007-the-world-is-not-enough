/* Modular unit core/player: Player_CheckAllDeadInGameplay. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void Player_CheckAllDeadInGameplay(void) {
    if ((gMath_DemoMode[0] == 0U) &&
        ((GameMode_GetCurrent() == 1U) || (GameMode_GetCurrent() == 9U)) &&
        (gGame_MainLoopTick_Buffer_5[0] != 0) &&
        (gAnim_InitActorRig_Buffer[0] == 0U)) {
        TwineActor **players = Core_GetPlayerActorTable();
        u32 idx;

        for (idx = 0U; idx < 4U; idx += 1U) {
            TwineActor *player = players[idx];

            if ((player != NULL) &&
                (player->type_id == TWINE_ACTOR_TYPE_PLAYER) &&
                (Stats_GetCounterC((s32)idx, 0x15) != 0) &&
                ((u32)(player->sub_state - 2) >= 2U)) {
                Mission_TriggerEndSequence((s32)(idx & 0xFFU));
                return;
            }
        }
    }
}
