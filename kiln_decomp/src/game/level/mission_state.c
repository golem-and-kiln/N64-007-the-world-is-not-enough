/* Modular unit level/mission_state: MissionState_UpdateHudCounters, MissionState_FormatString, MissionState_CountActiveObjectives and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

static u16 StageActors_CountTextLines(MissionTextRef *ref);
static void *StageActors_GetObjectiveNamePtr(s16 obj_index, s32 use_visible_map);

static u16 StageActors_CountTextLines(MissionTextRef *ref) {
    s8 *str;
    u16 lines = 0U;

    if (ref == NULL) {
        return 0U;
    }
    str = StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)ref->text_id, NULL));
    if (str != NULL) {
        lines = 1U;
        while (*str != 0) {
            if (*str == '\n') {
                lines++;
            }
            str++;
        }
    }
    ref->line_count = lines;
    return lines;
}

void MissionState_UpdateHudCounters(void) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();
    u16 lines;

    lines = StageActors_CountTextLines(briefing->briefing_text_a);
    if (gMissionState_UpdateHudCounters_State < lines) {
        gMissionState_UpdateHudCounters_State = lines;
    }
    lines = StageActors_CountTextLines(briefing->briefing_text_b);
    if (gMissionState_UpdateHudCounters_State < lines) {
        gMissionState_UpdateHudCounters_State = lines;
    }
    lines = StageActors_CountTextLines(briefing->briefing_text_c);
    if (gMissionState_UpdateHudCounters_State < lines) {
        gMissionState_UpdateHudCounters_State = lines;
    }
}

void MissionState_FormatString(void *out_str_ptr, s8 *fmt_str, s32 value) {
    MissionFormattedText *out_str = (MissionFormattedText *)out_str_ptr;
    s8 *cursor = fmt_str;
    s8 *line_start = fmt_str;
    s32 line_idx = 0;

    if (cursor == NULL) {
        out_str->text = fmt_str;
        out_str->length = 0;
        return;
    }
    while (*cursor != 0) {
        if (*cursor == '\n') {
            if (line_idx == value) {
                out_str->text = line_start;
                out_str->length = (s16)(cursor - line_start);
                return;
            }
            line_idx++;
            line_start = cursor + 1;
        }
        cursor++;
    }
    if (line_idx == value) {
        out_str->text = line_start;
        out_str->length = (s16)(cursor - line_start);
        return;
    }
    out_str->text = StageActors_GetObjectiveTextBytes(Text_GetStringPtr(3, NULL));
    out_str->length = 0;
}

s32 MissionState_CountActiveObjectives(void) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 count = 0;
    s32 i;

    if (objs == NULL) {
        return 0;
    }
    for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
        if (((objs[i].flags & 0x0200U) == 0U) &&
            ((u32)gMissionState_InitLevel_State_5 >= (u32)(objs[i].flags & 0xF000U))) {
            count++;
        }
    }
    return count;
}

s32 MissionState_MapVisibleObjectiveIndex(s16 visible_index) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 i;

    if (objs == NULL) {
        return -1;
    }
    for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
        if (objs[i].visible_index == visible_index) {
            return i;
        }
    }
    return -1;
}

void MissionState_InitLevel(s8 level_id, s32 difficulty) {
    MissionBriefingInfo *table = StageActors_GetMissionBriefingTable();
    MissionObjective *objs;
    s32 i;
    s16 visible_idx;
    s8 *text_a;
    s8 *text_b;

    gMissionState_InitLevel_State_1 = 0;
    gMissionState_InitLevel_Buffer[0] = (u8)level_id;
    gMissionState_InitLevel_State_3 = MISSION_OUTCOME_IN_PROGRESS;

    for (i = 0; table[i].stage_id != 0U; i++) {
        if (table[i].level_and_type == (u16)(u8)level_id) {
            objs = table[i].objectives;
            StageActors_SetCurrentMissionBriefing(&table[i]);
            StageActors_SetCurrentMissionObjectives(objs);
            gMissionState_InitLevel_State_2 = table[i].stage_id;
            gMissionState_InitLevel_State_5 = (u16)((u32)(difficulty & 0xFF) << 12);
            gMissionState_InitLevel_State_4 = (u16)table[i].objective_count;

            if (objs != NULL) {
                s32 j;
                for (j = 0; j < (s32)gMissionState_InitLevel_State_4; j++) {
                    u16 flags = objs[j].flags;
                    u16 cleared = (u16)(flags & 0xFDF0U);
                    objs[j].flags = cleared;
                    if ((flags & 0x0400U) != 0U) {
                        objs[j].flags = (u16)(cleared | 0x0200U);
                    }
                }
            }

            visible_idx = 0;
            if (objs != NULL) {
                s32 j;
                for (j = 0; j < (s32)gMissionState_InitLevel_State_4; j++) {
                    objs[j].visible_index = -1;
                    if (((objs[j].flags & 0x0200U) == 0U) &&
                        ((u32)gMissionState_InitLevel_State_5 >= (u32)(objs[j].flags & 0xF000U))) {
                        objs[j].visible_index = visible_idx;
                        text_a = StageActors_GetObjectiveTextBytes(
                            Text_GetStringPtr((s32)objs[j].desc_text_id, NULL));
                        if (text_a != NULL) {
                            text_a[0] = 6;
                            text_a[1] = -1;
                            text_a[2] = (s8)((objs[j].visible_index & 0xFF) + 0x41);
                        }
                        text_b = StageActors_GetObjectiveTextBytes(
                            Text_GetStringPtr((s32)objs[j].name_text_id, NULL));
                        visible_idx++;
                        if (text_b != NULL) {
                            text_b[0] = 6;
                            text_b[1] = -1;
                            text_b[2] = (s8)((objs[j].visible_index & 0xFF) + 0x41);
                        }
                    }
                }
            }
            MissionState_UpdateHudCounters();
            return;
        }
    }

    StageActors_SetCurrentMissionObjectives(NULL);
    gMissionState_InitLevel_Buffer[0] = 0U;
    gMissionState_InitLevel_State_4 = 0U;
    gMissionState_InitLevel_State_5 = 0U;
}

void MissionState_Reset(void) {
    StageActors_SetCurrentMissionObjectives(NULL);
    gMissionState_InitLevel_State_4 = 0U;
    TimeCounter_Reset(StageActors_GetMissionTimer());
}

u32 MissionState_GetStageId(void) {
    return (u32)gMissionState_InitLevel_State_2;
}

u32 MissionState_GetMissionType(void) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();

    if (briefing == NULL) {
        return 2U;
    }
    return (u32)briefing->level_and_type;
}

s32 MissionState_GetResultTextId(void) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 i;
    u16 flags;
    u32 state;

    if (gMissionState_InitLevel_State_3 == MISSION_OUTCOME_ABORTED) {
        return 0x76;
    }
    if ((u32)gMissionState_InitLevel_State_3 < (u32)MISSION_OUTCOME_EVALUATE) {
        if (gMissionState_InitLevel_State_3 == MISSION_OUTCOME_FAILED) {
            return 0x9F;
        }
    } else if (gMissionState_InitLevel_State_3 == MISSION_OUTCOME_COMPLETE_ALT) {
        return 0x75;
    }

    if (objs != NULL) {
        for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
            flags = objs[i].flags;
            if (((u32)gMissionState_InitLevel_State_5 >= (u32)(flags & 0xF000U)) && ((flags & 0x0200U) == 0U)) {
                state = (u32)(flags & 0x0FU);
                if (state == 2U) {
                    return 0x9F;
                }
                if (state == 0U) {
                    return 0x9E;
                }
            }
        }
    }
    return 0xA0;
}

u32 MissionState_EvaluateStatus(void) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    u32 result = (u32)MISSION_OUTCOME_COMPLETE;
    s32 i;
    u16 flags;
    u32 state;

    if ((gMissionState_InitLevel_State_3 == MISSION_OUTCOME_FAILED) ||
        (gMissionState_InitLevel_State_3 == MISSION_OUTCOME_ABORTED)) {
        return (u32)gMissionState_InitLevel_State_3;
    }
    if (objs != NULL) {
        for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
            flags = objs[i].flags;
            if ((u32)gMissionState_InitLevel_State_5 >= (u32)(flags & 0xF000U)) {
                state = (u32)(flags & 0x0FU);
                if (state == 2U) {
                    return (u32)MISSION_OUTCOME_FAILED;
                }
                if (state == 0U) {
                    result = (u32)MISSION_OUTCOME_IN_PROGRESS;
                }
            }
        }
    }
    return result;
}

void MissionState_SetOutcome(s32 outcome_code) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 i;
    u16 flags;
    u32 status;

    switch ((MissionOutcomeCode)outcome_code) {
    case MISSION_OUTCOME_FAILED:
    case MISSION_OUTCOME_COMPLETE_ALT:
        if (objs != NULL) {
            for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
                flags = objs[i].flags;
                if (((flags & 0x0FU) != 0U) || ((flags & 0xF0U) != 0U)) {
                    if ((flags & 0x0FU) != 1U) {
                        objs[i].flags = (u16)((flags & 0xFFF0U) | 2U);
                    }
                }
            }
        }
        gMissionState_InitLevel_State_3 = (s32)MissionState_EvaluateStatus();
        gMissionState_InitLevel_State_3 = outcome_code;
        break;
    case MISSION_OUTCOME_COMPLETE:
        gMissionState_InitLevel_State_3 = outcome_code;
        if (objs != NULL) {
            for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
                objs[i].flags = (u16)((objs[i].flags & 0xFFF0U) | 1U);
            }
        }
        break;
    case MISSION_OUTCOME_IN_PROGRESS:
        break;
    case MISSION_OUTCOME_ABORTED:
        gMissionState_InitLevel_State_3 = outcome_code;
        break;
    case MISSION_OUTCOME_EVALUATE:
        if (objs != NULL) {
            for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
                flags = objs[i].flags;
                if (((flags >> 4) & 0x0FU) == (flags & 0x0FU)) {
                    objs[i].flags = (u16)((flags & 0xFFF0U) | 1U);
                }
            }
        }
        status = MissionState_EvaluateStatus();
        gMissionState_InitLevel_State_3 = (s32)status;
        if (status == (u32)MISSION_OUTCOME_IN_PROGRESS) {
            MissionState_SetOutcome(MISSION_OUTCOME_FAILED);
        }
        break;
    default:
        break;
    }
}

void MissionState_EndLevel(s32 outcome_code) {
    u8 next_mode = 1U;

    Rumble_StopAll();
    MissionState_SetOutcome(outcome_code);
    LevelLoader_RequestStageTransition(0x24);
    if (MissionState_EvaluateStatus() != (u32)MISSION_OUTCOME_ABORTED) {
        Menu_CheckUnlockablesAndCheats();
        next_mode = 0x10U;
    }
    gTitleMenuActor_Spawn_Buffer[0] = next_mode;
    StageMenu_ExitToGameplay();
}

s32 MissionState_IsSpecialObjectiveReady(void) {
    if ((MissionState_GetMissionType() == 0x21U) &&
        (MissionState_EvaluateStatus() == (u32)MISSION_OUTCOME_COMPLETE)) {
        return 1;
    }
    return 0;
}

u32 MissionState_GetBriefingParam(s32 param_id, s32 sub_index) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    MissionTextRef *text_ref;
    s32 count;
    s32 i;

    switch ((MissionBriefingField)(param_id & 0xFFFF)) {
    case MISSION_BRIEFING_OBJECTIVE_COUNT:
        if (objs == NULL) {
            return 0U;
        }
        if ((sub_index & 0xFFFF) == 1) {
            count = 0;
            for (i = 0; i < (s32)gMissionState_InitLevel_State_4; i++) {
                if (((objs[i].flags & 0x0200U) == 0U) &&
                    ((u32)gMissionState_InitLevel_State_5 >= (u32)(objs[i].flags & 0xF000U))) {
                    count++;
                }
            }
            return (u32)(count & 0xFFFF);
        }
        return (u32)gMissionState_InitLevel_State_4;
    case MISSION_BRIEFING_BACKGROUND:
        text_ref = briefing->briefing_text_a;
        return (text_ref != NULL) ? (u32)text_ref->line_count : 0U;
    case MISSION_BRIEFING_Q_BRANCH:
        text_ref = briefing->briefing_text_b;
        return (text_ref != NULL) ? (u32)text_ref->line_count : 0U;
    case MISSION_BRIEFING_MI6:
        text_ref = briefing->briefing_text_c;
        return (text_ref != NULL) ? (u32)text_ref->line_count : 0U;
    default:
        return 0U;
    }
}

void *MissionState_GetObjectiveText(s32 field_id, s16 obj_index) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();
    MissionFormattedText *out_str = StageActors_GetFormattedObjectiveText();
    MissionTextRef *text_ref;

    out_str->text = StageActors_GetObjectiveTextBytes(Text_GetStringPtr(3, NULL));
    out_str->length = 0;
    if (briefing != NULL) {
        switch ((MissionBriefingField)(field_id & 0xFFFF)) {
        case MISSION_BRIEFING_OBJECTIVE_COUNT:
            out_str->text = StageActors_GetObjectiveTextBytes(
                Text_GetStringPtr((s32)(MissionState_GetObjectiveFlags(obj_index, 1) & 0xFFFFU), NULL));
            out_str->length = (s16)strlen((const char *)out_str->text);
            break;
        case MISSION_BRIEFING_BACKGROUND:
            text_ref = briefing->briefing_text_a;
            if (text_ref != NULL) {
                MissionState_FormatString(out_str,
                    StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)text_ref->text_id, NULL)),
                    (s32)(u16)(obj_index - 1));
            }
            break;
        case MISSION_BRIEFING_Q_BRANCH:
            text_ref = briefing->briefing_text_b;
            if (text_ref != NULL) {
                MissionState_FormatString(out_str,
                    StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)text_ref->text_id, NULL)),
                    (s32)(u16)(obj_index - 1));
            }
            break;
        case MISSION_BRIEFING_MI6:
            text_ref = briefing->briefing_text_c;
            if (text_ref != NULL) {
                MissionState_FormatString(out_str,
                    StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)text_ref->text_id, NULL)),
                    (s32)(u16)(obj_index - 1));
            }
            break;
        default:
            break;
        }
    }
    return out_str;
}

s32 MissionState_IsObjectiveComplete(s16 obj_index, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 idx;
    u32 state;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s32)(s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s32)(s16)(obj_index - 1);
    }
    if (idx < 0) {
        return 3;
    }
    state = (u32)(objs[idx].flags & 0x0FU);
    if (state == 1U) {
        return 0xA0;
    }
    if (state == 2U) {
        return 0x9F;
    }
    if (MissionState_EvaluateStatus() != (u32)MISSION_OUTCOME_ABORTED) {
        return 0x9E;
    }
    return 0x76;
}

s32 MissionState_GetObjectiveState(s16 obj_index, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 idx;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s32)(s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s32)(s16)(obj_index - 1);
    }
    if (idx < 0) {
        return 3;
    }
    return (s32)(objs[idx].flags & 0x0FU);
}

u32 MissionState_GetObjectiveFlags(s16 obj_index, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 idx;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s32)(s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s32)(s16)(obj_index - 1);
    }
    if (idx < 0) {
        return 3U;
    }
    return (u32)objs[idx].desc_text_id;
}

void *MissionState_BuildObjectiveLabel(s16 obj_index, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s8 *buf = StageActors_GetObjectiveLabelBuffer();
    s16 idx;
    u32 state;
    s32 status_id;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s16)(obj_index - 1);
    }
    if (idx < 0) {
        return Text_GetStringPtr(3, NULL);
    }
    state = (u32)(objs[idx].flags & 0x0FU);
    if (state == 1U) {
        status_id = 0xA0;
    } else {
        status_id = (state == 2U) ? 0x9F : 0x9E;
    }
    sprintf(StageActors_ToCharPtr(buf), kStr_s_c_s_2DD0,
        Text_GetStringPtr(0xA4, NULL),
        (s32)(s8)((objs[idx].visible_index & 0xFF) + 0x41),
        Text_GetStringPtr(status_id, NULL));
    return buf;
}

static void *StageActors_GetObjectiveNamePtr(s16 obj_index, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 idx;
    u16 text_id;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s32)(s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s32)(s16)(obj_index - 1);
    }
    text_id = (idx >= 0) ? objs[idx].name_text_id : 3U;
    return Text_GetStringPtr((s32)text_id, NULL);
}

void MissionState_GetObjectiveName(s16 obj_index, s32 use_visible_map) {
    (void)StageActors_GetObjectiveNamePtr(obj_index, use_visible_map);
}

u32 MissionState_SetObjectiveState(s16 obj_index, s32 new_state, s32 use_visible_map) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s32 idx;
    u16 flags;

    if ((use_visible_map & 0xFFFF) == 1) {
        idx = (s32)(s16)MissionState_MapVisibleObjectiveIndex(obj_index);
    } else {
        idx = (s32)(s16)(obj_index - 1);
    }
    if (idx < 0) {
        return 3U;
    }
    flags = objs[idx].flags;
    if ((u32)gMissionState_InitLevel_State_5 >= (u32)(flags & 0xF000U)) {
        objs[idx].flags = (u16)((flags & 0xFFF0U) | (u16)new_state);
        return MissionState_EvaluateStatus();
    }
    return 3U;
}

void MissionState_NotifyObjectiveHud(s16 obj_index) {
    MissionObjective *objs = StageActors_GetCurrentMissionObjectives();
    s16 idx = (s16)(obj_index - 1);
    s8 *text_a;
    s8 *text_b;

    if ((idx >= 0) && ((s32)idx < (s32)gMissionState_InitLevel_State_4)) {
        if ((objs[idx].flags & 0x0200U) != 0U) {
            objs[idx].flags &= 0xFDFFU;
            objs[idx].visible_index = (s16)MissionState_CountActiveObjectives();
            text_a = StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)objs[idx].desc_text_id, NULL));
            if (text_a != NULL) {
                text_a[2] = (s8)((objs[idx].visible_index & 0xFF) + 0x41);
            }
            text_b = StageActors_GetObjectiveTextBytes(Text_GetStringPtr((s32)objs[idx].name_text_id, NULL));
            if (text_b != NULL) {
                text_b[2] = (s8)((objs[idx].visible_index & 0xFF) + 0x41);
            }
        }
    }
}

u32 MissionState_GetDifficulty(void) {
    return (u32)(gMissionState_InitLevel_State_5 >> 12);
}

s32 MissionState_GetActiveFlags(void) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();

    if (briefing == NULL) {
        return 0;
    }
    return briefing->active_flags;
}

u32 MissionState_GetRewardFlags(void) {
    MissionBriefingInfo *briefing = StageActors_GetCurrentMissionBriefing();

    if (briefing == NULL) {
        return 0U;
    }
    return (u32)briefing->reward_flags;
}

void MissionState_CompleteObjective(u32 obj_index) {
    s16 idx;
    void *camera0 = StageActors_GetCameraSlot0();
    void *name_str;

    if (obj_index == 0U) {
        return;
    }
    if (obj_index < 0x0AU) {
        idx = (s16)obj_index;
        if ((MissionState_GetObjectiveState(idx, 0) != 3) &&
            (MissionState_GetObjectiveState(idx, 0) != 1)) {
            MissionState_SetObjectiveState(idx, 1, 0);
            gHud_QueueTextMessage_Counter++;
            Hud_QueueTextMessage(0, camera0,
                StageActors_ToHudTextPtr(MissionState_BuildObjectiveLabel(idx, 0)),
                -1, -1, 0, 0, 0, 3, 0, 0);
            name_str = StageActors_GetObjectiveNamePtr(idx, 0);
            Hud_QueueTextMessage(0, camera0, StageActors_ToHudTextPtr(name_str), -1, 1, 0, 0, 0, 3, 0, 0);
        }
        return;
    }
    if (obj_index >= 0x14U) {
        idx = (s16)(obj_index - 0x14U);
        MissionState_NotifyObjectiveHud(idx);
        gHud_QueueTextMessage_Counter++;
        Hud_QueueTextMessage(0, camera0,
            StageActors_ToHudTextPtr(Text_GetStringPtr(0xA3, NULL)),
            -1, -1, 0, 0, 0, 3, 0, 0);
        name_str = StageActors_GetObjectiveNamePtr(idx, 0);
        Hud_QueueTextMessage(0, camera0, StageActors_ToHudTextPtr(name_str), -1, 1, 0, 0, 0, 3, 0, 0);
        return;
    }
    idx = (s16)(obj_index - 0x0AU);
    if ((MissionState_GetObjectiveState(idx, 0) != 3) &&
        (MissionState_GetObjectiveState(idx, 0) != 2)) {
        Hud_CreatePauseBanner();
        MissionState_SetObjectiveState(idx, 2, 0);
        gHud_QueueTextMessage_Counter++;
        Hud_QueueTextMessage(0, camera0,
            StageActors_ToHudTextPtr(MissionState_BuildObjectiveLabel(idx, 0)),
            -1, -1, 0, 0, 0, 3, 0, 0);
        name_str = StageActors_GetObjectiveNamePtr(idx, 0);
        Hud_QueueTextMessage(0, camera0, StageActors_ToHudTextPtr(name_str), -1, 1, 0, 0, 0, 3, 0, 0);
    }
}
