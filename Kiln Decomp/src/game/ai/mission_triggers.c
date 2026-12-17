/* Modular unit ai/mission_triggers: Mission_ResetTimerDigits, Mission_AdvanceFrameCounters, Mission_SpawnCountdownTimer and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Mission_ResetTimerDigits(void) {
    gRender_SkyColorBytes[0] = 0U;
    gRender_SkyColorBytes[1] = 0U;
    gRender_SkyColorBytes[2] = 0U;
    gMission_ResetTimerDigits_Buffer[0] = 0U;
    gMission_ResetTimerDigits_Buffer[1] = 0U;
    gMission_ResetTimerDigits_Buffer[2] = 0U;
    gStage_HeadColorsArray[0] = 0xFFU;
    gStage_HeadColorsArray[1] = 0xFFU;
    gStage_HeadColorsArray[2] = 0xFFU;
    gRender_FogColorBytes[0] = 0xEBU;
    gRender_FogColorBytes[1] = 0U;
    gRender_FogColorBytes[2] = 0x78U;
    gRender_FogColorBytes[3] = 0U;
    gRender_FogColorBytes[4] = 0x30U;
    gRender_FogColorBytes[5] = 0x9BU;
    gRender_FogColorBytes[6] = 0x28U;
    gRender_FogColorBytes[7] = 0xCDU;
    gRender_FogColorBytes[8] = 0xFFU;
    gCamera_ForegroundPrimaryMesh = 0;
    gCamera_ForegroundSecondaryMesh = 0;
    gMission_ResetTimerDigits_Value_1 = 0.0f;
    gMission_ResetTimerDigits_Value_2 = 0.0f;
}

void Mission_AdvanceFrameCounters(void) {
    gRender_SetupViewportEntry_Counter += 1;
    gMission_ResetTimerDigits_Value_2 += gBoot_InitCoreSubsystems_Block_4;
    gMission_ResetTimerDigits_Value_1 += gMission_AdvanceFrameCounters_Value;
}

void Mission_SpawnCountdownTimer(void *timer_def, s8 state_flag) {
    AiTimerSpawnDef *def = Ai_AsTimerSpawnDef(timer_def);
    AiActor *timer_actor = Ai_AsActor(Actor_AllocAndInsertHead(0x14, 0, 0));

    if (timer_actor != NULL) {
        AiCountdownData *data = Ai_AsCountdownData(timer_actor->data);
        u32 idx;
        u8 kind;

        data->trigger_value = (u8)state_flag;
        for (idx = 0U; idx < 9U; idx++) {
            data->digits[idx] = (u8)def->digits[idx];
        }
        data->flag_slot = (u8)def->flag_slot;
        kind = def->model_ref->model_kind;
        if (kind >= 0x91U) {
            if (kind < 0x93U) {
                timer_actor->type = AI_ACTOR_KIND_COUNTDOWN_TEN_MS;
            } else if (kind < 0x95U) {
                timer_actor->type = 0x64U;
            }
        }
    }
}

s32 Mission_StepDigitRoll(u8 current_digit, u8 target_digit, s8 *delta_out) {
    s16 diff = (s16)((s32)target_digit - (s32)current_digit);

    if (diff >= 0xD) {
        diff = 0xC;
    }
    if (diff < -0xC) {
        diff = -0xC;
    }
    if (diff != 0) {
        *delta_out = 1;
    }
    return (s32)(s8)diff;
}

void Mission_UpdateCountdownTimer(void *timer_entity) {
    AiActor *timer_actor = Ai_AsActor(timer_entity);
    AiCountdownData *data = Ai_AsCountdownData(timer_actor->data);
    u8 *mission_flags = Ai_GetMissionFlagTable();

    switch ((AiCountdownState)timer_actor->lifecycle_state) {
    case AI_COUNTDOWN_IDLE:
        if (mission_flags[data->flag_slot] != data->trigger_value) {
            timer_actor->lifecycle_state = AI_COUNTDOWN_WAIT_FLAG;
        }
        break;
    case AI_COUNTDOWN_WAIT_FLAG:
        if (mission_flags[data->flag_slot] == data->trigger_value && gMission_UpdateCountdownTimer_Ptr == 0) {
            gMission_UpdateCountdownTimer_Ptr = 1;
            timer_actor->lifecycle_state = AI_COUNTDOWN_ROLLING;
        }
        break;
    case AI_COUNTDOWN_ROLLING: {
        s8 changed = 0;

        gRender_SkyColorBytes[0] = (u8)(gRender_SkyColorBytes[0] + Mission_StepDigitRoll(gRender_SkyColorBytes[0], data->digits[0], &changed));
        gRender_SkyColorBytes[1] = (u8)(gRender_SkyColorBytes[1] + Mission_StepDigitRoll(gRender_SkyColorBytes[1], data->digits[1], &changed));
        gRender_SkyColorBytes[2] = (u8)(gRender_SkyColorBytes[2] + Mission_StepDigitRoll(gRender_SkyColorBytes[2], data->digits[2], &changed));
        gMission_ResetTimerDigits_Buffer[0] = (u8)(gMission_ResetTimerDigits_Buffer[0] + Mission_StepDigitRoll(gMission_ResetTimerDigits_Buffer[0], data->digits[3], &changed));
        gMission_ResetTimerDigits_Buffer[1] = (u8)(gMission_ResetTimerDigits_Buffer[1] + Mission_StepDigitRoll(gMission_ResetTimerDigits_Buffer[1], data->digits[4], &changed));
        gMission_ResetTimerDigits_Buffer[2] = (u8)(gMission_ResetTimerDigits_Buffer[2] + Mission_StepDigitRoll(gMission_ResetTimerDigits_Buffer[2], data->digits[5], &changed));
        if (timer_actor->type == AI_ACTOR_KIND_COUNTDOWN_TEN_MS) {
            gStage_HeadColorsArray[0] = (u8)(gStage_HeadColorsArray[0] + Mission_StepDigitRoll(gStage_HeadColorsArray[0], data->digits[6], &changed));
            gStage_HeadColorsArray[1] = (u8)(gStage_HeadColorsArray[1] + Mission_StepDigitRoll(gStage_HeadColorsArray[1], data->digits[7], &changed));
            gStage_HeadColorsArray[2] = (u8)(gStage_HeadColorsArray[2] + Mission_StepDigitRoll(gStage_HeadColorsArray[2], data->digits[8], &changed));
        } else {
            if (data->digits[8] != 0U) {
                gCombat_TraceSurfaceImpact_Ptr = data->digits[8];
            }
            if (data->digits[7] != 0U) {
                Ai_SetCameraFovScale((f32)data->digits[7]);
                Camera_SetAllFieldOfView(60.0f);
            }
        }
        if (changed == 0) {
            gMission_UpdateCountdownTimer_Ptr = 0;
            timer_actor->lifecycle_state = AI_COUNTDOWN_IDLE;
        }
        break;
    }
    default:
        break;
    }
}

void Mission_LoadBriefingStrings(void) {
    AiBriefingSlot **bank_ptrs = Ai_GetBriefingBankPtrs();
    s32 *rom_tables = Ai_GetBriefingRomTables();
    s32 rom_base = Ai_GetRomBaseAddr();
    s32 rom_offset = 0;
    u32 bank_idx;
    char str_buf[0x400];

    for (bank_idx = 0U; bank_idx < 3U; bank_idx++) {
        AiBriefingSlot *slots = bank_ptrs[bank_idx];
        if (slots->text_id != 0xFFFFU) {
            s32 rom_ptr = rom_tables[bank_idx];
            while (slots->text_id != 0xFFFFU) {
                Dma_RomReadAligned((s32)(uintptr_t)(&rom_offset), rom_base + rom_ptr, 4U);
                Dma_RomReadAligned((s32)(uintptr_t)(str_buf), rom_base + rom_offset, 0x400U);
                slots->byte_len = (u16)Ai_Strlen(str_buf);
                slots->rom_offset = rom_offset;
                slots += 1;
                rom_ptr += 4;
            }
        }
    }
}

void Mission_FormatObjectiveText(s32 *out_buf, s32 objective_id) {
    u32 lang = Text_GetCurrentLanguage() & 0xFFFFU;
    u32 bank_idx = 0U;
    AiBriefingSlot *slot;
    u8 *out_bytes = Ai_AsU8Ptr(out_buf);

    gHud_QueueTextMessage_State_1 = objective_id;
    switch ((AiBriefingLangId)lang) {
    case AI_LANG_FRENCH:
        bank_idx = 1U;
        break;
    case AI_LANG_GERMAN:
        bank_idx = 2U;
        break;
    default:
        bank_idx = 0U;
        break;
    }

    slot = Ai_GetBriefingBankPtrs()[bank_idx];
    if (slot->text_id != 0xFFFFU) {
        while ((s32)slot->text_id != objective_id) {
            slot += 1;
            if (slot->text_id == 0xFFFFU) {
                *out_bytes = 0U;
                return;
            }
        }
        Dma_RomReadAligned((s32)(uintptr_t)(out_bytes), Ai_GetRomBaseAddr() + slot->rom_offset, (u32)slot->byte_len);
        out_bytes[slot->byte_len] = 0U;
    } else {
        *out_bytes = 0U;
    }
}
