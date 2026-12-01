/* Modular unit math/mission_dispatch: Mission_GetDifficultyLevel, Mission_InitObjectives, Mission_ResetPlayerStats and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

static s32 MathUtil_FilterStickAxis(s16 raw_axis);

u32 Mission_GetDifficultyLevel(void) {
    return (u32)gMission_GetDifficultyLevel_State;
}

void Mission_InitObjectives(void) {
    Mission_ResetAllPlayerStats();
}

void Mission_ResetPlayerStats(s32 player_index) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];

    memset(stats, 0, sizeof(TwinePlayerMissionStats));
    stats->flag_00 = 0U;
    stats->flag_01 = 1U;
    stats->flag_04 = 1U;
    stats->flag_02 = 0U;
    stats->player_active = 0U;
    stats->flag_05 = 1U;
    stats->flag_08 = 1U;
    stats->flag_07 = 1U;
    stats->flag_06 = 1U;
    stats->config_id = 0;
    Mission_ClearLevelConfig(player_index);
}

s32 Mission_CountActivePickups(s32 max_slots) {
    u16 *pickup_flags = MathUtil_GetActivePickupFlags();
    s32 limit = max_slots & 0xFF;
    s32 active_count = 0;
    s32 slot_idx = 0;

    do {
        if (pickup_flags[slot_idx & 0xFF] != 0U) {
            active_count++;
        }
        if ((active_count & 0xFF) == (limit + 1)) {
            break;
        }
        slot_idx++;
    } while ((u32)(slot_idx & 0xFF) < 4U);

    if (limit == 0) {
        return 0;
    }
    return slot_idx & 0xFF;
}

void Mission_ResetStageProgress(void) {
    gMission_GetDifficultyLevel_State = 0U;
    Mission_UpdateFrameAndDemo();
}

void Mission_SetLevelConfig(u8 level_id, u8 difficulty) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[level_id];

    if (stats->config_id != (s16)difficulty) {
        s32 idx;

        stats->config_id = (s16)difficulty;
        switch ((TwineLevelConfigId)difficulty) {
        case TWINE_CFG_0:
        case TWINE_CFG_1:
        case TWINE_CFG_4:
        case TWINE_CFG_5:
            stats->player_active = 1U;
            break;
        default:
            stats->player_active = 0U;
            break;
        }

        for (idx = 0; idx < TWINE_NUM_STATS; idx++) {
            stats->entries[idx].counter_slot = 0;
            stats->entries[idx].flags &= 0x1DU;
        }
    }

    stats->config_byte = difficulty;
    Input_ClearControllerState_2164();
}

void Mission_ClearLevelConfig(s32 player_index) {
    TwinePlayerMissionStats *stats = &MathUtil_GetPlayerStatsTable()[player_index];
    s16 prev_cfg = stats->config_id;

    stats->config_id = -1;
    Mission_SetLevelConfig((u8)player_index, (u8)prev_cfg);
}

void Mission_UpdateObjectiveTable(s8 *objectives, s32 unused_a, s32 unused_b, s32 flag_mode) {
    TwineObjectiveDef *defs = MathUtil_S8ToObjectiveDefs(objectives);
    TwineStatSlot *stat_slots = (OpaquePtr)(uintptr_t)(u32)(flag_mode);
    TwinePlayerMissionStats *stats_table = MathUtil_GetPlayerStatsTable();
    s32 *action_slots = MathUtil_GetInputActionSlots();
    s32 idx = 0;

    if (defs[0].stat_id != -1) {
        do {
            TwineObjectiveDef *def = &defs[idx & 0xFFFF];
            s8 stat_id = def->stat_id;
            s32 matched = 0;

            if ((MathUtil_GetDemoMode() == TWINE_DEMO_MODE_PLAYBACK) ||
                ((SaveData_IsValidBlockType(0xA3, unused_a & 0xFF) & 0xFFFFU) != 0U)) {
                u16 active_flag = 0U;
                u16 btn_mask;

                if ((def->flags & 0x10U) != 0U) {
                    active_flag = stats_table[unused_a & 0xFF].player_active;
                }
                btn_mask = def->button_mask;
                if (((btn_mask != 0U) || (active_flag != 0U)) &&
                    !(((unused_b & btn_mask) == (def->flags & 1U)) && (active_flag == 0U))) {
                    /* Objective condition blocked by button mask or active flag */
                } else if ((def->stick_mask == 0U) && (def->action_idx == 0U)) {
                    TwineStatSlot *slot = &stat_slots[stat_id];

                    slot->counter_slot = ((def->flags & 4U) != 0U) ? 2 : 1;
                    if ((def->flags & 2U) != 0U) {
                        slot->flags |= 0x40U;
                    } else {
                        slot->flags &= 0xBFU;
                    }
                } else {
                    if (def->action_idx != 0U) {
                        matched = action_slots[def->action_idx];
                    } else {
                        matched = (unused_b & def->stick_mask) | active_flag;
                    }
                    if ((def->flags & 8U) != 0U) {
                        matched = (matched == (s32)def->stick_mask) ? 1 : 0;
                    }
                    if ((def->flags & 2U) != 0U) {
                        stat_slots[stat_id].flags |= 0x20U;
                    } else {
                        stat_slots[stat_id].flags &= 0xDFU;
                    }
                }
            }

            {
                s32 is_active = (matched != 0) ? 1 : 0;
                TwineStatSlot *slot = &stat_slots[stat_id];
                u8 cur_flags = slot->flags;
                u8 prev_edge_pair;

                gMission_GetDifficultyLevel_State |= (u16)is_active;
                if (((cur_flags & 1U) ^ (u32)is_active) & (u32)is_active) {
                    cur_flags |= 2U;
                } else {
                    cur_flags &= 0xFDU;
                }
                if (is_active != 0) {
                    cur_flags = (u8)((cur_flags | 1U) | 8U);
                } else {
                    cur_flags &= 0xFEU;
                }
                prev_edge_pair = cur_flags;
                if (((cur_flags & 8U) != 0U) && ((((prev_edge_pair >> 2) ^ (prev_edge_pair >> 3)) & 1U) != 0U)) {
                    cur_flags |= 0x10U;
                } else {
                    cur_flags &= 0xEFU;
                }
                if ((cur_flags & 8U) != 0U) {
                    cur_flags |= 4U;
                } else {
                    cur_flags &= 0xFBU;
                }
                cur_flags &= 0xF7U;
                slot->flags = cur_flags;
            }

            idx++;
        } while (defs[idx & 0xFFFF].stat_id != -1);
    }
}

void Mission_SetPauseMode(s32 pause_mode) {
    gMission_SetPauseMode_State = pause_mode;
}

void Mission_ResetAllPlayerStats(void) {
    TwinePlayerMissionStats *stats = MathUtil_GetPlayerStatsTable();
    TwineControllerPad *pads = MathUtil_GetControllerPads();
    s16 *profile_states = MathUtil_GetInputProfileStates();
    s32 idx;

    for (idx = 0; idx < TWINE_MAX_PLAYERS; idx++) {
        Input_SetControllerMask(idx & 0xFFFF, 0);
        Mission_ResetPlayerStats(idx);
        stats[idx].stick_x = (s32)pads[idx].stick_x;
        stats[idx].stick_y = (s32)pads[idx].stick_y;
        profile_states[idx] = 0;
    }
}

static s32 MathUtil_FilterStickAxis(s16 raw_axis) {
    s32 deadzoned;
    s32 scaled;

    if (raw_axis < 0) {
        deadzoned = (s32)raw_axis + 4;
        if (deadzoned > 0) {
            deadzoned = 0;
        }
    } else {
        deadzoned = (s32)raw_axis - 4;
        if (deadzoned < 0) {
            deadzoned = 0;
        }
    }

    scaled = (deadzoned << 16) / 61;
    if (scaled < -0x10000) {
        scaled = -0x10000;
    } else if (scaled > 0x10000) {
        scaled = 0x10000;
    }
    return scaled;
}

void Mission_UpdateFrameAndDemo(void) {
    TwineControllerPad *pads = MathUtil_GetControllerPads();
    TwinePlayerMissionStats *stats = MathUtil_GetPlayerStatsTable();
    TwinePlayerActor **players = MathUtil_GetPlayers();
    s16 *profile_states = MathUtil_GetInputProfileStates();
    s32 *action_slots = MathUtil_GetInputActionSlots();
    s16 player_count;
    s32 player_idx;

    Input_PollSiAndPak();
    if (MathUtil_GetDemoMode() == TWINE_DEMO_MODE_RECORD) {
        Demo_RecordInputFrame();
    }
    if (MathUtil_GetDemoMode() == TWINE_DEMO_MODE_PLAYBACK) {
        Demo_PlaybackInputFrame();
    }

    for (player_idx = 0; player_idx < TWINE_MAX_PLAYERS; player_idx++) {
        s32 stick_x_val = MathUtil_FilterStickAxis(pads[player_idx].stick_x);
        s32 stick_y_val = MathUtil_FilterStickAxis(pads[player_idx].stick_y);
        s32 raw_x = (s32)pads[player_idx].stick_x;
        s32 raw_y = (s32)pads[player_idx].stick_y;
        s32 dir_x;
        s32 dir_y;

        stats[player_idx].stick_dx = stick_x_val - stats[player_idx].stick_x;
        stats[player_idx].stick_x = stick_x_val;
        dir_x = Math_SignS32(raw_x & ((Math_AbsS32(raw_x) < 0x21) ? 0 : -1));
        if (dir_x != stats[player_idx].dir_x) {
            stats[player_idx].dir_x = dir_x;
            stats[player_idx].edge_x = dir_x;
        } else {
            stats[player_idx].edge_x = 0;
        }

        stats[player_idx].stick_dy = stick_y_val - stats[player_idx].stick_y;
        stats[player_idx].stick_y = stick_y_val;
        dir_y = Math_SignS32(raw_y & ((Math_AbsS32(raw_y) < 0x21) ? 0 : -1));
        if (dir_y != stats[player_idx].dir_y) {
            stats[player_idx].dir_y = dir_y;
            stats[player_idx].edge_y = dir_y;
        } else {
            stats[player_idx].edge_y = 0;
        }
    }

    player_count = (gStageMenu_BootConfig != 0) ? (s16)MathUtil_GetMultiplayerPlayerCount() : 4;
    for (player_idx = 0; player_idx < (s32)player_count; player_idx++) {
        TwinePlayerActor *player = players[player_idx];
        u8 cfg_preset = stats[player_idx].config_byte;
        s32 controller_port = 0;
        u16 held_buttons;

        memset(action_slots, 0, 0x24);
        if (player != NULL) {
            u16 z_btn;
            u16 b_btn;
            u16 a_btn;
            s16 prof_state;
            s32 keep_running = 1;

            controller_port = (s32)player->ext_data->controller_port;
            held_buttons = pads[controller_port].held_buttons;
            prof_state = profile_states[controller_port];
            z_btn = held_buttons & 0x2000U;
            b_btn = held_buttons & 0x4000U;
            a_btn = held_buttons & 0x8000U;

            while (keep_running != 0) {
                switch ((TwineInputProfileState)(prof_state & 7)) {
                case TWINE_INPUT_PROF_IDLE:
                    if (z_btn != 0U) {
                        prof_state = 1;
                    } else if (b_btn != 0U) {
                        prof_state = 2;
                    } else if (a_btn != 0U) {
                        prof_state = 3;
                    } else {
                        keep_running = 0;
                    }
                    break;
                case TWINE_INPUT_PROF_Z:
                    if (z_btn == 0U) {
                        prof_state = 0;
                    } else {
                        action_slots[1] = 1;
                        if (b_btn != 0U) {
                            action_slots[2] = 1;
                        }
                        keep_running = 0;
                    }
                    break;
                case TWINE_INPUT_PROF_B:
                    if (b_btn != 0U) {
                        if (z_btn != 0U) {
                            action_slots[5] = 1;
                            prof_state = 4;
                        } else if (a_btn != 0U) {
                            action_slots[6] = 1;
                            prof_state = 5;
                        } else {
                            keep_running = 0;
                        }
                    } else if ((prof_state & 8) == 0) {
                        action_slots[2] = 1;
                        prof_state = 0;
                    } else if (a_btn == 0U) {
                        prof_state = 0;
                    } else if (z_btn != 0U) {
                        action_slots[3] = 1;
                        prof_state = 6;
                    } else {
                        keep_running = 0;
                    }
                    break;
                case TWINE_INPUT_PROF_A:
                    if (a_btn == 0U) {
                        if ((prof_state & 8) == 0) {
                            action_slots[4] = 1;
                        }
                        prof_state = 0;
                    } else if (z_btn != 0U) {
                        action_slots[3] = 1;
                        prof_state = 6;
                    } else if (b_btn != 0U) {
                        action_slots[7] = 1;
                        prof_state = 7;
                    } else {
                        keep_running = 0;
                    }
                    break;
                case TWINE_INPUT_PROF_Z_B:
                    if (z_btn != 0U) {
                        keep_running = 0;
                    } else {
                        prof_state = (b_btn != 0U) ? 0xA : 0;
                    }
                    break;
                case TWINE_INPUT_PROF_B_A:
                    if (a_btn != 0U) {
                        keep_running = 0;
                    } else {
                        prof_state = (b_btn != 0U) ? 0xA : 0;
                    }
                    break;
                case TWINE_INPUT_PROF_A_Z:
                    if (z_btn != 0U) {
                        keep_running = 0;
                    } else {
                        prof_state = (a_btn != 0U) ? 0xB : 0;
                    }
                    break;
                case TWINE_INPUT_PROF_B_ALT:
                    if (b_btn != 0U) {
                        keep_running = 0;
                    } else {
                        prof_state = (a_btn != 0U) ? 0xB : 0;
                    }
                    break;
                }
            }
            profile_states[controller_port] = prof_state;
        } else {
            held_buttons = pads[player_idx].held_buttons;
        }

        {
            s32 ctrl_byte = controller_port & 0xFF;
            s32 slot_addr = (s32)(uintptr_t)(stats[player_idx].entries);

            Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_11), ctrl_byte, (s32)held_buttons, slot_addr);
            if ((player != NULL) && (MathUtil_IsCutsceneOrPauseFlagSet() == 0U)) {
                switch ((TwineControlPresetIndex)cfg_preset) {
                case TWINE_CTRL_PRESET_0:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_1), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_5), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_1:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_2), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_5), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_2:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_6), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_10), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_3:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_7), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_10), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_4:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_3), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_5), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_5:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_4), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_5), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                case TWINE_CTRL_PRESET_6:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_8), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_10), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                default:
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_9), ctrl_byte, (s32)held_buttons, slot_addr);
                    Mission_UpdateObjectiveTable(MathUtil_GetObjectiveTableS8(&gMission_UpdateFrameAndDemo_Block_10), ctrl_byte, (s32)held_buttons, slot_addr);
                    break;
                }
            }
        }
    }
}

s32 Mission_DispatchGuardLevelEvent(void *guard, s32 event_id) {
    s32 res = 0;

    switch ((TwineUtilStageId)gAi_ApplyCollisionStep_State) {
    case TWINE_UTIL_STAGE_COURIER:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_Courier_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_Courier_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_Courier_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_Courier_GuardEvt4(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_KING_RANSOM:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_KingRansom_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_KingRansom_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_KingRansom_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_KingRansom_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_KingRansom_GuardEvt5(guard, event_id);
            break;
        case TWINE_GUARD_EVT_6:
            res = Overlay_KingRansom_GuardEvt6(guard, event_id);
            break;
        case TWINE_GUARD_EVT_7:
            res = Overlay_KingRansom_GuardEvt7(guard, event_id);
            break;
        case TWINE_GUARD_EVT_8:
            res = Overlay_KingRansom_GuardEvt8(guard, event_id);
            break;
        case TWINE_GUARD_EVT_9:
            res = Overlay_KingRansom_GuardEvt9(guard, event_id);
            break;
        case TWINE_GUARD_EVT_10:
            res = Overlay_KingRansom_GuardEvt10(guard, event_id);
            break;
        case TWINE_GUARD_EVT_11:
            res = Overlay_KingRansom_GuardEvt11(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_THAMES_CHASE:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_ThamesChase_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_ThamesChase_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_ThamesChase_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_ThamesChase_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_ThamesChase_GuardEvt5(guard, event_id);
            break;
        case TWINE_GUARD_EVT_6:
            res = Overlay_ThamesChase_GuardEvt6(guard, event_id);
            break;
        case TWINE_GUARD_EVT_7:
            res = Overlay_ThamesChase_GuardEvt7(guard, event_id);
            break;
        case TWINE_GUARD_EVT_8:
            res = Overlay_ThamesChase_GuardEvt8(guard, event_id);
            break;
        case TWINE_GUARD_EVT_9:
            res = Overlay_ThamesChase_GuardEvt9(guard, event_id);
            break;
        case TWINE_GUARD_EVT_10:
            res = Overlay_ThamesChase_GuardEvt10(guard, event_id);
            break;
        case TWINE_GUARD_EVT_11:
            res = Overlay_ThamesChase_GuardEvt11(guard, event_id);
            break;
        case TWINE_GUARD_EVT_12:
            res = Overlay_ThamesChase_GuardEvt12(guard, event_id);
            break;
        case TWINE_GUARD_EVT_13:
            res = Overlay_ThamesChase_GuardEvt13(guard, event_id);
            break;
        case TWINE_GUARD_EVT_14:
            res = Overlay_ThamesChase_GuardEvt14(guard, event_id);
            break;
        case TWINE_GUARD_EVT_15:
            res = Overlay_ThamesChase_GuardEvt15(guard, event_id);
            break;
        case TWINE_GUARD_EVT_16:
            res = Overlay_ThamesChase_GuardEvt16(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_UNDERGROUND_LAIR:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_UndergroundLair_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_UndergroundLair_GuardEvt3(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_COLD_RECEPTION:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_ColdReception_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_ColdReception_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_ColdReception_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_ColdReception_GuardEvt5(guard, event_id);
            break;
        case TWINE_GUARD_EVT_6:
            res = Overlay_ColdReception_GuardEvt6(guard, event_id);
            break;
        case TWINE_GUARD_EVT_7:
            res = Overlay_ColdReception_GuardEvt7(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_NIGHT_WATCH:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_2:
            res = Overlay_NightWatch_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_NightWatch_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_NightWatch_GuardEvt5(guard, event_id);
            break;
        case TWINE_GUARD_EVT_6:
            res = Overlay_NightWatch_GuardEvt6(guard, event_id);
            break;
        case TWINE_GUARD_EVT_7:
            res = Overlay_NightWatch_GuardEvt7(guard, event_id);
            break;
        case TWINE_GUARD_EVT_8:
            res = Overlay_NightWatch_GuardEvt8(guard, event_id);
            break;
        case TWINE_GUARD_EVT_9:
            res = Overlay_NightWatch_GuardEvt9(guard, event_id);
            break;
        case TWINE_GUARD_EVT_10:
            res = Overlay_NightWatch_GuardEvt10(guard, event_id);
            break;
        case TWINE_GUARD_EVT_11:
            res = Overlay_NightWatch_GuardEvt11(guard, event_id);
            break;
        case TWINE_GUARD_EVT_12:
            res = Overlay_NightWatch_GuardEvt12(guard, event_id);
            break;
        case TWINE_GUARD_EVT_13:
            res = Overlay_NightWatch_GuardEvt13(guard, event_id);
            break;
        case TWINE_GUARD_EVT_14:
            res = Overlay_NightWatch_GuardEvt14(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_1:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_2:
            res = Overlay_Walkways1_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_Walkways1_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_Walkways1_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_Walkways1_GuardEvt5(guard, event_id);
            break;
        case TWINE_GUARD_EVT_6:
            res = Overlay_Walkways1_GuardEvt6(guard, event_id);
            break;
        case TWINE_GUARD_EVT_7:
            res = Overlay_Walkways1_GuardEvt7(guard, event_id);
            break;
        case TWINE_GUARD_EVT_8:
            res = Overlay_Walkways1_GuardEvt8(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_2:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_Walkways2_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_Walkways2_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_Walkways2_GuardEvt3(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_TURNCOAT:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_Turncoat_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_12:
            res = Overlay_Turncoat_GuardEvt12(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_FALLING_OUT:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_FallingOut_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_FallingOut_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_FallingOut_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_FallingOut_GuardEvt5(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_MIDNIGHT_DEPARTURE:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_MidnightDeparture_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_MidnightDeparture_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_MidnightDeparture_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_MidnightDeparture_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_MidnightDeparture_GuardEvt5(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_MELTDOWN:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_1:
            res = Overlay_Meltdown_GuardEvt1(guard, event_id);
            break;
        case TWINE_GUARD_EVT_2:
            res = Overlay_Meltdown_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_Meltdown_GuardEvt3(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    case TWINE_UTIL_STAGE_A_NEW_DAY:
        switch ((TwineGuardEventId)(event_id & 0xFF)) {
        case TWINE_GUARD_EVT_2:
            res = Overlay_NewDay_GuardEvt2(guard, event_id);
            break;
        case TWINE_GUARD_EVT_3:
            res = Overlay_NewDay_GuardEvt3(guard, event_id);
            break;
        case TWINE_GUARD_EVT_4:
            res = Overlay_NewDay_GuardEvt4(guard, event_id);
            break;
        case TWINE_GUARD_EVT_5:
            res = Overlay_NewDay_GuardEvt5(guard, event_id);
            break;
        default:
            return 0;
        }
        break;
    default:
        return 0;
    }

    return (s32)(s8)(res & 0xFF);
}

void Mission_HandleGuardScriptTrigger(void *guard, s32 trigger_id) {
    TwineUtilActor *guard_actor = guard;
    s32 trig = trigger_id & 0xFF;

    switch ((TwineUtilStageId)gAi_ApplyCollisionStep_State) {
    case TWINE_UTIL_STAGE_COURIER:
        if (trig == TWINE_GUARD_TRIG_2) {
            Turret_ClearActiveFlags(guard);
        }
        break;
    case TWINE_UTIL_STAGE_THAMES_CHASE:
        switch ((TwineGuardTriggerId)trig) {
        case TWINE_GUARD_TRIG_3:
        case TWINE_GUARD_TRIG_7:
            Turret_ClearActiveFlags(guard);
            Turret_SetLockedState(guard);
            break;
        default:
            break;
        }
        break;
    case TWINE_UTIL_STAGE_UNDERGROUND_LAIR:
        if (trig == TWINE_GUARD_TRIG_1) {
            guard_actor->flags &= 0xFBFFFE39U;
        }
        break;
    case TWINE_UTIL_STAGE_COLD_RECEPTION:
        if (trig == TWINE_GUARD_TRIG_3) {
            guard_actor->flags &= 0xFFFFFF3FU;
        }
        break;
    case TWINE_UTIL_STAGE_NIGHT_WATCH:
        switch ((TwineGuardTriggerId)trig) {
        case TWINE_GUARD_TRIG_2:
        case TWINE_GUARD_TRIG_4:
        case TWINE_GUARD_TRIG_5:
        case TWINE_GUARD_TRIG_6:
        case TWINE_GUARD_TRIG_8:
        case TWINE_GUARD_TRIG_11:
            Turret_ClearActiveFlags(guard);
            Turret_SetLockedState(guard);
            break;
        case TWINE_GUARD_TRIG_13:
            Turret_ClearActiveFlags(guard);
            break;
        default:
            break;
        }
        break;
    case TWINE_UTIL_STAGE_TURNCOAT:
        if (trig == TWINE_GUARD_TRIG_3) {
            Turret_ClearActiveFlags(guard);
            Turret_SetLockedState(guard);
        }
        break;
    case TWINE_UTIL_STAGE_MELTDOWN:
        if (trig == TWINE_GUARD_TRIG_2) {
            Turret_ClearActiveFlags(guard);
        }
        break;
    default:
        break;
    }
}
