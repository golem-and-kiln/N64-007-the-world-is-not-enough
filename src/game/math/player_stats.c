/* Modular unit math/player_stats: Stats_GetCounterA, Stats_GetCounterB, Stats_GetCounterC and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

static s32 MathUtil_ReadStatAxisValue(TwinePlayerMissionStats *stats, s32 stat_id, u8 mask, s32 clear_msb_on_hit);

static s32 MathUtil_ReadStatAxisValue(TwinePlayerMissionStats *stats, s32 stat_id, u8 mask, s32 clear_msb_on_hit) {
    TwineStatSlot *slot = &stats->entries[stat_id];
    s32 stick_vals[2];

    stick_vals[0] = stats->stick_x;
    stick_vals[1] = stats->stick_y;
    if (slot->counter_slot != 0) {
        s32 axis_val = stick_vals[slot->counter_slot - 1];

        if ((slot->flags & 0x40U) == 0U) {
            if (axis_val > 0) {
                return axis_val;
            }
        } else if (axis_val < 0) {
            return axis_val;
        }
    }

    if ((slot->flags & mask) == 0U) {
        return 0;
    }
    if (clear_msb_on_hit && ((slot->flags & 0x80U) != 0U)) {
        slot->flags &= 0x7FU;
        return 0;
    }
    return (s32)((((slot->flags & 0x20U) != 0U) ? 0xFFFF0000U : 0U) | 0x10000U);
}

s32 Stats_GetCounterA(s32 player_index, s32 stat_id) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    return MathUtil_ReadStatAxisValue(stats, stat_id, 0x01U, 0);
}

s32 Stats_GetCounterB(s32 player_index, s32 stat_id) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    return MathUtil_ReadStatAxisValue(stats, stat_id, 0x04U, 0);
}

s32 Stats_GetCounterC(s32 player_index, s32 stat_id) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    return MathUtil_ReadStatAxisValue(stats, stat_id, 0x02U, 1);
}

s32 Stats_GetCounterD(s32 player_index, s32 stat_id) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    return MathUtil_ReadStatAxisValue(stats, stat_id, 0x10U, 0);
}

f32 Stats_ComputeAccuracyRatio(s32 player_index, s32 stat_a, s32 stat_b) {
    s32 val_a = Stats_GetCounterA(player_index, stat_a);

    if (val_a != 0) {
        if (Stats_GetCounterA(player_index, stat_b) != 0) {
            val_a = 0;
        }
    } else {
        val_a = Stats_GetCounterA(player_index, stat_b);
    }
    return (f32)val_a * 0.000015258789f;
}

void Stats_MarkPlayerActive(s32 player_index) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    stats->player_active = 1U;
}

void Stats_SetWeaponUsedFlag(s32 player_index, s32 weapon_id) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    stats->entries[weapon_id].flags |= 0x80U;
}
