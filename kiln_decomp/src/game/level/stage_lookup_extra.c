/* Modular unit level/stage_lookup_extra: TwineStageLookup_RemapIndex, StageLookup_MapMissionId. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

u32 TwineStageLookup_RemapIndex(u16 entry_index) {
    s32 count = gGame_MainLoopTick_State_5;

    if ((s32)entry_index < count) {
        return (u32)entry_index;
    }
    return (u32)(((s32)entry_index - count + 4) & 0xFFFF);
}

s32 StageLookup_MapMissionId(s32 entry_index) {
    s32 idx = entry_index & 0xFFFF;

    if (idx < gGame_MainLoopTick_State_5) {
        return idx;
    }
    return (entry_index + gGame_MainLoopTick_State_5 - 4) & 0xFFFF;
}
