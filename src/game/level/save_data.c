/* Modular unit level/save_data: SaveData_BuildSlotHeader, SaveData_LoadSlot, SaveData_WriteSlot and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

static void StageActors_BuildSlotHeaderFromStr(const char *slot_name);

static void StageActors_BuildSlotHeaderFromStr(const char *slot_name) {
    StageSaveHeaderBuffer *header = StageActors_GetSaveHeaderBuf();
    char *name_buf = StageActors_GetSaveSlotNameBuf();

    sprintf(name_buf, kStr_s_2D38, slot_name);
    header->magic_version = 0x000FU;
    header->pad_00 = 0U;
    Save_PrepareBufferAndName(0, StageActors_SaveHeaderToU16Ptr(header), 0x200);
}

void SaveData_BuildSlotHeader(s16 slot_name_id) {
    StageActors_BuildSlotHeaderFromStr((const char *)StageActors_S16ToPtr(slot_name_id));
}

s32 SaveData_LoadSlot(s32 slot_index) {
    s32 res = Pak_LoadSlot((u16)slot_index) & 0xFFFF;

    if (res == 1) {
        SaveData_DecodeProfileBitStream();
    }
    return res;
}

s32 SaveData_WriteSlot(s32 slot_index) {
    SaveData_EncodeProfileBitStream();
    return Pak_SaveSlot((u16)slot_index) & 0xFFFF;
}

s32 SaveData_FormatPak(s32 controller_port) {
    return Pak_DeleteSlot((u16)controller_port) & 0xFFFF;
}

void SaveData_ProbePak(s32 controller_port) {
    Pak_GetSlotNoteName((u16)controller_port);
}

s32 SaveData_GetSlotStatus(s32 slot_index) {
    return StageActors_ReadPakExtByte(slot_index & 0xFFFF);
}

s32 SaveData_DeleteSlot(s32 slot_index) {
    return Pak_GetSlotBlockCount((u16)slot_index) & 0xFFFF;
}

void SaveData_EnablePakAccess(void) {
    gSaveData_EnablePakAccess_Flag = 1U;
}

void SaveData_DisablePakAccess(void) {
    gSaveData_EnablePakAccess_Flag = 0U;
}

s32 SaveData_IsPakReady(void) {
    return Pak_EnumerateFiles() & 0xFFFF;
}

s32 SaveData_CheckPakPresent(void) {
    return Pak_VerifyAndSelectActivePort() & 0xFFFF;
}

s32 SaveData_GetLastError(void) {
    return Pak_DetectConnectedPaks() & 0xFFFF;
}

s32 SaveData_GetFreeBlocks(void) {
    return Pak_FormatCard() & 0xFFFF;
}

void SaveData_BackupConfigBlock(void) {
    StageSaveSlotBackup *backup = StageActors_GetConfigBackupBlock();
    u8 *game_flags = StageActors_GetLiveGameFlags();
    u8 *mp_slots_raw = StageActors_GetMultiplayerSlotsBytes();
    u8 *backup_mp_raw = StageActors_GetBackupMpBytes(backup);
    u8 *session_state = StageActors_GetLiveSessionState();
    u8 *profile_flags = StageActors_GetLiveProfileFlags();
    StagePlayerSaveRecord *records = StageActors_GetPlayerSaveRecords();
    s32 i;

    for (i = 0; i < 0x40; i++) {
        backup->game_flags[i] = game_flags[i];
    }
    backup->sfx_enabled = gSfx_Play2D_Flag;
    backup->sfx_volume = gSaveData_BackupConfigBlock_Buffer_1[0];
    backup->music_volume = gSaveData_BackupConfigBlock_Buffer_2[0];
    backup->audio_mode = gSaveData_BackupConfigBlock_Buffer_3[0];
    backup->stereo_flag = gMusic_PlayAmbientStream_Buffer[0];
    for (i = 0; i < 0x140; i++) {
        backup_mp_raw[i] = mp_slots_raw[i];
    }
    for (i = 0; i < 0x50; i++) {
        backup->session_state[i] = session_state[i];
    }
    for (i = 0; i < 0x20; i++) {
        backup->profile_flags[i] = profile_flags[i];
    }
    for (i = 0; i < 4; i++) {
        s32 j;
        for (j = 0; j < 6; j++) {
            backup->mp_packed_slots[i][j] = records[i].skin_flags[j];
        }
        backup->mp_packed_slots[i][6] = records[i].flag_6;
        backup->mp_packed_slots[i][7] = records[i].flag_7;
        backup->mp_packed_slots[i][8] = records[i].option_a;
        backup->mp_packed_slots[i][9] = records[i].option_b;
    }
}

void SaveData_RestoreConfigBlock(void) {
    StageSaveSlotBackup *backup = StageActors_GetConfigBackupBlock();
    u8 *game_flags = StageActors_GetLiveGameFlags();
    u8 *mp_slots_raw = StageActors_GetMultiplayerSlotsBytes();
    u8 *backup_mp_raw = StageActors_GetBackupMpBytes(backup);
    u8 *session_state = StageActors_GetLiveSessionState();
    u8 *profile_flags = StageActors_GetLiveProfileFlags();
    StagePlayerSaveRecord *records = StageActors_GetPlayerSaveRecords();
    s32 i;

    for (i = 0; i < 0x40; i++) {
        game_flags[i] = backup->game_flags[i];
    }
    gSfx_Play2D_Flag = backup->sfx_enabled;
    gSaveData_BackupConfigBlock_Buffer_1[0] = backup->sfx_volume;
    gSaveData_BackupConfigBlock_Buffer_2[0] = backup->music_volume;
    gSaveData_BackupConfigBlock_Buffer_3[0] = backup->audio_mode;
    gMusic_PlayAmbientStream_Buffer[0] = backup->stereo_flag;
    for (i = 0; i < 0x140; i++) {
        mp_slots_raw[i] = backup_mp_raw[i];
    }
    for (i = 0; i < 0x50; i++) {
        session_state[i] = backup->session_state[i];
    }
    for (i = 0; i < 0x20; i++) {
        profile_flags[i] = backup->profile_flags[i];
    }
    for (i = 0; i < 4; i++) {
        s32 j;
        for (j = 0; j < 6; j++) {
            records[i].skin_flags[j] = backup->mp_packed_slots[i][j];
        }
        records[i].flag_6 = backup->mp_packed_slots[i][6];
        records[i].flag_7 = backup->mp_packed_slots[i][7];
        records[i].option_a = backup->mp_packed_slots[i][8];
        records[i].option_b = backup->mp_packed_slots[i][9];
    }
}

void SaveData_RefreshSlotsAndState(void) {
    StageActors_BuildSlotHeaderFromStr(kStr_TWINE_2D44);
    Pak_ScanDirectory();
    gHud_DrawRadarAndMarkers_State = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    gGame_MainLoopTick_State_5 = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    gHud_QueueTextMessage_State_2 = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    switch ((SaveDataPakStatusCode)gPak_MapPfsError_State) {
    case SAVE_PAK_STATUS_REMOVED:
        gPak_MapPfsError_State = (s16)SAVE_PAK_STATUS_READY;
        break;
    case SAVE_PAK_STATUS_OK:
        if (gPak_ScanDirectory_Flag_2 != 0) {
            gPak_MapPfsError_State = (s16)SAVE_PAK_STATUS_CHANGED;
        }
        break;
    default:
        break;
    }
}

s32 SaveData_GetSlotSize(s32 slot_index) {
    return Pak_IsSlotOccupied((u16)slot_index) & 0xFFFF;
}

u32 SaveData_IsValidBlockType(s32 block_type, s32 slot_index) {
    u16 type = (u16)block_type;
    u16 idx = (u16)slot_index;

    if (type == 0xA3U) {
        return (u32)StageActors_GetPakSlotValidFlagsA3()[idx];
    }
    if (type == 0xA5U) {
        return (u32)StageActors_GetPakSlotValidFlagsA5()[idx];
    }
    if (type == 0xA6U) {
        return (u32)StageActors_GetPakSlotValidFlagsA6()[idx];
    }
    return 1U;
}

s32 SaveData_FindSlotByType(s32 block_type) {
    u16 type = (u16)block_type;
    u16 *flags_a3 = StageActors_GetPakSlotValidFlagsA3();
    u16 *flags_a5 = StageActors_GetPakSlotValidFlagsA5();
    u16 *flags_a6 = StageActors_GetPakSlotValidFlagsA6();
    s32 count = 0;
    s32 i = 0;

    for (i = 0; i < 4; i++) {
        if (type == 0xA3U) {
            if (flags_a3[i] != 0U) {
                count++;
            } else {
                break;
            }
        } else if (type == 0xA5U) {
            if (flags_a5[i] != 0U) {
                count++;
            }
        } else if (type == 0xA6U) {
            if (flags_a6[i] != 0U) {
                count++;
            }
        }
    }
    return count & 0xFFFF;
}

s32 SaveData_GetMaxSlots(void) {
    return Pak_GetFreeBlocks() & 0xFFFF;
}

s32 SaveData_GetStateCode(void) {
    return (s32)gPak_MapPfsError_State;
}

void SaveData_ResetControllerPak(void) {
    gPak_MapPfsError_State = (s16)SAVE_PAK_STATUS_OK;
}

void SaveData_ResetPlayerProfile(void) {
    StageMultiplayerSlotConfig *mp_slots = StageActors_GetMultiplayerSlots();
    StageTimeCounter *best_times = StageActors_GetBestStageTimeCounters();
    StageSaveTimeRecord *level_times = StageActors_GetLevelTimeRecords();
    StageSaveTimeRecord *target_times = StageActors_GetTargetTimeRecords();
    u16 *target_presets = StageActors_GetTargetTimePresets();
    u8 *weapon_unlocks = StageActors_GetWeaponUnlockFlags();
    u8 *cheats_a = StageActors_GetUnlockedCheatsA();
    u8 *cheats_b = StageActors_GetUnlockedCheatsB();
    u8 *cheats_c = StageActors_GetUnlockedCheatsC();
    s32 i;
    s32 j;
    u16 packed_time;

    Mission_InitObjectives();
    StageActors_BuildSlotHeaderFromStr(kStr_TWINE_2D44);
    TimeCounter_Init(StageActors_GetMissionTimer(), 0x1E);
    gStageMenu_BootConfig = 0;
    gGame_MainLoopTick_Buffer_2[0] = 0;
    gGame_MainLoopTick_Buffer_3[0] = 0;
    gStageMenu_SetActivePage_Buffer[0] = 0;
    gTitleMenuActor_Spawn_Buffer[0] = 0;
    gMenu_UpdatePauseScreen_State_2 = 1;
    gSaveData_ResetPlayerProfile_State_1 = 0;
    gSaveData_ResetPlayerProfile_State_2 = 1;
    gMenu_SelectedMissionLevelId = 2;
    gMenu_UpdatePauseScreen_Buffer[0] = 2;
    gOvl_Difficulty[0] = 0;
    gStage_ProfileSlotStats[0] = 0;
    gCutscene_Tick_Buffer_3[0] = 0;
    gCutscene_Tick_Buffer_4[0] = 0;
    gCutscene_Tick_Buffer_5[0] = 0;
    gGame_MainLoopTick_Flag = 0;
    gStage_LiveProfileFlags = 0;
    gPlayer_InitDefaultWeapons_Buffer[0] = 0;
    gPlayer_Init_Flag = 0;
    gMenu_LaunchSelectedStage_Buffer[0] = 0;
    gSaveData_ResetPlayerProfile_State_7 = 0;
    memset(cheats_a, 0, 4);
    memset(cheats_b, 0, 3);
    memset(cheats_c, 0, 3);
    memset(weapon_unlocks, 0, 0x0B);
    weapon_unlocks[0] = 1U;

    gSaveData_BackupConfigBlock_Buffer_2[0] = 6U;
    gSfx_Play2D_Flag = 1;
    gMusic_PlayAmbientStream_Buffer[0] = 1U;
    gSaveData_BackupConfigBlock_Buffer_3[0] = 0U;
    gSaveData_BackupConfigBlock_Buffer_1[0] = 0x0AU;
    Audio_SetSfxVolume(0x0A);
    Audio_SetMusicVolume((s32)gSaveData_BackupConfigBlock_Buffer_2[0]);

    gRender_DrawFrameScene_Buffer_1[0] = 0x1FU;
    gStage_LiveGameFlags[0] = 0U;
    gRender_DrawFrameScene_Buffer_2[0] = 1;
    gAi_ExplosionPlayerBits[0] = 1U;
    gAi_MaskCameraVisFlags[0] = 0x0FU;
    gSaveData_ResetPlayerProfile_State_3 = 1;
    gSaveData_ResetPlayerProfile_State_4 = 1;
    gSaveData_ResetPlayerProfile_State_5 = 1;
    gViewport_EmitEntityScissor_Flag = 1;
    gCamera_UpdateScreenFlash_State = 2;
    gSaveData_ResetPlayerProfile_State_6 = 1;
    gRender_BuildAndSubmitFrame_Flag = 1;
    gStageMenu_HiResModeWords = 1;
    gHud_DrawSplitscreenBorders_Flag = 0;
    gRender_SetCycleType_Flag = 0;
    gVideo_SetExpansionPakHiRes_State_1 = 1;
    gVideo_SetExpansionPakHiRes_State_2 = 0;
    gVideo_SetExpansionPakHiRes_State_3 = 0;
    gVideo_ApplyBrightnessGamma_Buffer[0] = 0U;
    gMenu_OpenOptionsAudio_Buffer_1[0] = 0U;
    gHud_QueueTextMessage_Buffer[0] = 0U;
    gMenu_OpenOptionsAudio_Buffer_2[0] = (gRender_DrawFrameScene_Flag_1 == 0) ? 1U : 0U;

    Video_ResetDisplayAndBuffers();
    TimeCounter_Init(StageActors_GetProfileTimerA(), 0x1E);
    TimeCounter_Init(StageActors_GetProfileTimerB(), 0x1E);
    gStage_ProfileDifficultyState[0] = 0U;
    gMenu_EnterBriefingScreen_Buffer[0] = 0U;
    gHud_UpdatePlayerDisplay_Buffer[0] = 1U;
    gMenu_OpenPauseScreen_Buffer_2[0] = 0U;
    gMenu_EnterDifficultySelect_TextPrompt[0] = 0U;
    gMenu_OpenPauseScreen_Buffer_1[0] = 0x18U;
    gMenu_OpenPauseScreen_Flag = 0;
    gGame_MainLoopTick_Buffer_1[0] = 0U;
    gHud_DrawRadarAndMarkers_State = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    gMenu_FormatMissionTimer_Flag = 0;
    gGame_MainLoopTick_State_5 = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    gHud_QueueTextMessage_State_2 = SaveData_FindSlotByType(0xA3) & 0xFFFF;
    gMenu_UpdateMissionSelect_Buffer[0] = 0U;

    for (i = 0; i < 0x0B; i++) {
        if (i < 4) {
            Mission_SetLevelConfig(i, 2);
        }
        mp_slots[i].team_or_skin = 2U;
        mp_slots[i].handicap = 0x64U;
        mp_slots[i].costume = 1U;
        mp_slots[i].pad_0B = 0U;
        if (i < 4) {
            mp_slots[i].auto_aim = ((i & 1) == 0) ? 1U : 0U;
        } else {
            mp_slots[i].auto_aim = ((i & 1) != 0) ? 1U : 0U;
        }
    }
    SaveData_InitPlayerNames();
    mp_slots[0].weapon_slot = WeaponRegistry_GetSlotById(0x11);
    mp_slots[1].weapon_slot = WeaponRegistry_GetSlotById(0x52);
    mp_slots[2].weapon_slot = WeaponRegistry_GetSlotById(0x31);
    mp_slots[3].weapon_slot = WeaponRegistry_GetSlotById(0x1A);
    mp_slots[4].weapon_slot = WeaponRegistry_GetSlotById(0x33);
    mp_slots[5].weapon_slot = WeaponRegistry_GetSlotById(0x2A);
    mp_slots[6].weapon_slot = WeaponRegistry_GetSlotById(0x39);
    mp_slots[7].weapon_slot = WeaponRegistry_GetSlotById(0x2E);
    mp_slots[8].weapon_slot = WeaponRegistry_GetSlotById(0x2F);
    mp_slots[9].weapon_slot = WeaponRegistry_GetSlotById(0x37);
    mp_slots[10].weapon_slot = WeaponRegistry_GetSlotById(0x53);

    for (i = 0; i < 2; i++) {
        TimeCounter_Init(&best_times[i], 0x1E);
    }
    for (i = 0; i < 0x0E; i++) {
        for (j = 0; j < 3; j++) {
            TimeCounter_Init(&level_times[i].times[j], 0x1E);
            TimeCounter_Init(&target_times[i].times[j], 0x1E);
            packed_time = target_presets[(i * 3) + j];
            TimeCounter_SetMinutesAndSeconds(
                &target_times[i].times[j], (s32)(packed_time >> 8), (s8)(packed_time & 0xFFU));
        }
    }
    memset(StageActors_GetStageCompletionFlags(), 0, 0x0E);
    gMenu_MissionStats = 0;
    gSaveData_ResetPlayerProfile_State_8 = 0;
    gSaveData_ResetPlayerProfile_Counter = 0;
    gGuardAI_StepMainState_Counter_2 = 0;
    gSaveData_ResetPlayerProfile_State_9 = 0;
}

void SaveData_InitPlayerNames(void) {
    StageMultiplayerSlotConfig *mp_slots = StageActors_GetMultiplayerSlots();
    s32 i;
    void *prefix;
    s32 num;

    for (i = 0; i < 0x0B; i++) {
        if (i < 4) {
            prefix = Text_GetStringPtr(0xAD, NULL);
            num = i + 1;
        } else {
            prefix = Text_GetStringPtr(0x158, NULL);
            num = i - 3;
        }
        sprintf(StageActors_ToCharPtr(mp_slots[i].player_name), kStr_s_d_2D4C, prefix, num);
    }
}

void SaveData_ResetMultiplayerProfile(void) {
    s32 i;

    Mission_InitObjectives();
    gRender_DrawFrameScene_Buffer_2[0] = 1;
    gAi_ExplosionPlayerBits[0] = 1U;
    gRender_DrawFrameScene_Buffer_1[0] = 0x1FU;
    gAi_MaskCameraVisFlags[0] = 0x0FU;
    gOvl_Difficulty[0] = 0U;
    gStage_LiveProfileFlags = 0;
    gPlayer_InitDefaultWeapons_Buffer[0] = 0U;
    gStage_LiveGameFlags[0] = 0U;
    gSaveData_ResetPlayerProfile_State_3 = 1;
    gSaveData_ResetPlayerProfile_State_4 = 1;
    gSaveData_ResetPlayerProfile_State_5 = 1;
    gViewport_EmitEntityScissor_Flag = 1;
    gCamera_UpdateScreenFlash_State = 2;
    gSaveData_ResetPlayerProfile_State_6 = 1;
    gRender_BuildAndSubmitFrame_Flag = 1;
    gStageMenu_HiResModeWords = 1;
    gHud_DrawSplitscreenBorders_Flag = 0;
    gRender_SetCycleType_Flag = 0;
    gVideo_SetExpansionPakHiRes_State_1 = 1;
    gVideo_SetExpansionPakHiRes_State_2 = 0;
    gVideo_SetExpansionPakHiRes_State_3 = 0;
    Video_ResetDisplayAndBuffers();
    for (i = 0; i < 4; i++) {
        Mission_SetLevelConfig(i, 2);
    }
}

void SaveData_DecodeProfileBitStream(void) {
    StageSaveHeaderBuffer *header = StageActors_GetSaveHeaderBuf();
    BitStreamContext *bs = StageActors_GetSaveBitStream();
    StagePlayerSaveRecord *records = StageActors_GetPlayerSaveRecords();
    StageMultiplayerSlotConfig *mp_slots = StageActors_GetMultiplayerSlots();
    StageTimeCounter *best_times = StageActors_GetBestStageTimeCounters();
    StageSaveTimeRecord *level_times = StageActors_GetLevelTimeRecords();
    u8 *stage_comp = StageActors_GetStageCompletionFlags();
    u8 *weapon_unlocks = StageActors_GetWeaponUnlockFlags();
    u8 *cheats_a = StageActors_GetUnlockedCheatsA();
    u8 *cheats_b = StageActors_GetUnlockedCheatsB();
    u8 *cheats_c = StageActors_GetUnlockedCheatsC();
    u16 *preset_table;
    s32 i;
    s32 j;

    if (header->magic_version != 0x000FU) {
        return;
    }
    BitStream_InitReader(bs, (s32)(uintptr_t)(header->payload), 0, 0x1FB);

    for (i = 0; i < 0x0B; i++) {
        for (j = 0; j < 6; j++) {
            records[i].skin_flags[j] = (u8)BitStream_GetBits(bs, 1, 1);
        }
        records[i].option_a = (u8)BitStream_GetBits(bs, 1, 1);
        records[i].option_b = (u8)BitStream_GetBits(bs, 1, 4);
        records[i].flag_6 = (u8)BitStream_GetBits(bs, 1, 1);
        records[i].flag_7 = (u8)BitStream_GetBits(bs, 1, 1);

        mp_slots[i].team_or_skin = (u8)BitStream_GetBits(bs, 4, 4);
        mp_slots[i].weapon_slot = BitStream_GetBits(bs, 1, 0x10);
        mp_slots[i].handicap = (u8)BitStream_GetBits(bs, 1, 8);
        mp_slots[i].auto_aim = (u8)BitStream_GetBits(bs, 1, 1);
        mp_slots[i].costume = (u8)BitStream_GetBits(bs, 1, 4);
        for (j = 0; j < 9; j++) {
            mp_slots[i].player_name[j] = (s8)BitStream_GetBits(bs, 1, 8);
        }
        if (i < 4) {
            Mission_SetLevelConfig(i, (s32)mp_slots[i].team_or_skin);
        }
    }

    gStage_ProfileDifficultyState[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gMenu_EnterBriefingScreen_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 1);
    gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gMenu_OpenPauseScreen_Buffer_1[0] = (u8)BitStream_GetBits(bs, 1, 8);
    gHud_UpdatePlayerDisplay_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gMenu_OpenPauseScreen_Buffer_2[0] = (u8)BitStream_GetBits(bs, 1, 1);
    gMenu_OpenPauseScreen_State_2 = BitStream_GetBits(bs, 4, 0x20);
    TimeCounter_Init(StageActors_GetProfileTimerA(), 0x1E);
    StageActors_GetProfileTimerA()->major_units = BitStream_GetBits(bs, 4, 0x20);

    preset_table = StageActors_GetDifficultyPresetTable((s32)gStage_ProfileDifficultyState[0]);
    StageActors_SetEnemyHealthPresetPtr(preset_table);
    gMenu_OpenPauseScreen_Flag = (s32)preset_table[gMenu_OpenPauseScreen_State_2];

    gMenu_UpdatePauseScreen_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 8);
    gMenu_SelectedMissionLevelId = BitStream_GetBits(bs, 4, 0x20);
    gOvl_Difficulty[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gStage_LiveGameFlags[0] = (u8)BitStream_GetBits(bs, 1, 2);
    gVideo_ApplyBrightnessGamma_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 6);
    gHud_QueueTextMessage_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 1);
    gMenu_OpenOptionsAudio_Buffer_1[0] = (u8)BitStream_GetBits(bs, 1, 1);
    gMenu_OpenOptionsAudio_Buffer_2[0] = (u8)BitStream_GetBits(bs, 1, 2);
    gSfx_Play2D_Flag = BitStream_GetBits(bs, 4, 1);
    gSaveData_BackupConfigBlock_Buffer_1[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gSaveData_BackupConfigBlock_Buffer_2[0] = (u8)BitStream_GetBits(bs, 1, 4);
    gSaveData_BackupConfigBlock_Buffer_3[0] = (u8)BitStream_GetBits(bs, 1, 2);
    gMusic_PlayAmbientStream_Buffer[0] = (u8)BitStream_GetBits(bs, 1, 1);

    for (i = 0; i < 3; i++) {
        TimeCounter_Init(&best_times[i], 0x1E);
        best_times[i].major_units = BitStream_GetBits(bs, 4, 0x0D);
        best_times[i].minor_units = (s8)BitStream_GetBits(bs, 1, 6);
    }
    for (i = 0; i < 0x0E; i++) {
        for (j = 0; j < 3; j++) {
            TimeCounter_Init(&level_times[i].times[j], 0x1E);
            level_times[i].times[j].major_units = BitStream_GetBits(bs, 4, 4);
            level_times[i].times[j].minor_units = (s8)BitStream_GetBits(bs, 1, 6);
        }
        stage_comp[i] = (u8)BitStream_GetBits(bs, 1, 2);
    }
    for (i = 0; i < 0x0B; i++) {
        weapon_unlocks[i] = (u8)BitStream_GetBits(bs, 1, 1);
        if (weapon_unlocks[i] != 0U) {
            WeaponRegistry_DispatchWeaponAction(i, (s32)weapon_unlocks[i]);
        }
    }
    for (i = 0; i < 4; i++) {
        cheats_a[i] = (u8)BitStream_GetBits(bs, 1, 1);
    }
    for (i = 0; i < 3; i++) {
        cheats_b[i] = (u8)BitStream_GetBits(bs, 1, 1);
    }
    for (i = 0; i < 3; i++) {
        cheats_c[i] = (u8)BitStream_GetBits(bs, 1, 1);
    }

    Video_SetExpansionPakHiRes((s32)gStage_LiveGameFlags[0]);
    Camera_SetAllFieldOfView(60.0f);
    Audio_SetSfxVolume((s32)gSaveData_BackupConfigBlock_Buffer_1[0]);
    Audio_SetMasterAudioVolume((s32)gSaveData_BackupConfigBlock_Buffer_2[0]);
}

void SaveData_EncodeProfileBitStream(void) {
    BitStreamContext *bs = StageActors_GetSaveBitStream();
    StagePlayerSaveRecord *records = StageActors_GetPlayerSaveRecords();
    StageMultiplayerSlotConfig *mp_slots = StageActors_GetMultiplayerSlots();
    StageTimeCounter *best_times = StageActors_GetBestStageTimeCounters();
    StageSaveTimeRecord *level_times = StageActors_GetLevelTimeRecords();
    u8 *stage_comp = StageActors_GetStageCompletionFlags();
    u8 *weapon_unlocks = StageActors_GetWeaponUnlockFlags();
    u8 *cheats_a = StageActors_GetUnlockedCheatsA();
    u8 *cheats_b = StageActors_GetUnlockedCheatsB();
    u8 *cheats_c = StageActors_GetUnlockedCheatsC();
    s32 i;
    s32 j;

    BitStream_InitWriter(bs, StageActors_GetSaveHeaderPayloadS8(), 0, 0x1FB);

    for (i = 0; i < 0x0B; i++) {
        for (j = 0; j < 6; j++) {
            BitStream_PutBits(bs, (u32)records[i].skin_flags[j], 1, 1U);
        }
        BitStream_PutBits(bs, (u32)records[i].option_a, 1, 1U);
        BitStream_PutBits(bs, (u32)records[i].option_b, 1, 4U);
        BitStream_PutBits(bs, (u32)records[i].flag_6, 1, 1U);
        BitStream_PutBits(bs, (u32)records[i].flag_7, 1, 1U);

        BitStream_PutBits(bs, (u32)mp_slots[i].team_or_skin, 1, 4U);
        BitStream_PutBits(bs, (u32)mp_slots[i].weapon_slot, 4, 0x10U);
        BitStream_PutBits(bs, (u32)mp_slots[i].handicap, 1, 8U);
        BitStream_PutBits(bs, (u32)mp_slots[i].auto_aim, 1, 1U);
        BitStream_PutBits(bs, (u32)mp_slots[i].costume, 1, 4U);
        for (j = 0; j < 9; j++) {
            BitStream_PutBits(bs, (u32)(u8)mp_slots[i].player_name[j], 1, 8U);
        }
    }

    BitStream_PutBits(bs, (u32)gStage_ProfileDifficultyState[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gMenu_EnterBriefingScreen_Buffer[0], 1, 1U);
    BitStream_PutBits(bs, (u32)gMenu_EnterDifficultySelect_TextPrompt[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gMenu_OpenPauseScreen_Buffer_1[0], 1, 8U);
    BitStream_PutBits(bs, (u32)gHud_UpdatePlayerDisplay_Buffer[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gMenu_OpenPauseScreen_Buffer_2[0], 1, 1U);
    BitStream_PutBits(bs, (u32)gMenu_OpenPauseScreen_State_2, 4, 0x20U);
    BitStream_PutBits(bs, (u32)StageActors_GetProfileTimerA()->major_units, 4, 0x20U);
    BitStream_PutBits(bs, (u32)gMenu_UpdatePauseScreen_Buffer[0], 1, 8U);
    BitStream_PutBits(bs, (u32)gMenu_SelectedMissionLevelId, 4, 0x20U);
    BitStream_PutBits(bs, (u32)gOvl_Difficulty[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gStage_LiveGameFlags[0], 1, 2U);
    BitStream_PutBits(bs, (u32)gVideo_ApplyBrightnessGamma_Buffer[0], 1, 6U);
    BitStream_PutBits(bs, (u32)gHud_QueueTextMessage_Buffer[0], 1, 1U);
    BitStream_PutBits(bs, (u32)gMenu_OpenOptionsAudio_Buffer_1[0], 1, 1U);
    BitStream_PutBits(bs, (u32)gMenu_OpenOptionsAudio_Buffer_2[0], 1, 2U);
    BitStream_PutBits(bs, (u32)gSfx_Play2D_Flag, 4, 1U);
    BitStream_PutBits(bs, (u32)gSaveData_BackupConfigBlock_Buffer_1[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gSaveData_BackupConfigBlock_Buffer_2[0], 1, 4U);
    BitStream_PutBits(bs, (u32)gSaveData_BackupConfigBlock_Buffer_3[0], 1, 2U);
    BitStream_PutBits(bs, (u32)gMusic_PlayAmbientStream_Buffer[0], 1, 1U);

    for (i = 0; i < 3; i++) {
        BitStream_PutBits(bs, (u32)best_times[i].major_units, 4, 0x0DU);
        BitStream_PutBits(bs, (u32)(u8)best_times[i].minor_units, 1, 6U);
    }
    for (i = 0; i < 0x0E; i++) {
        for (j = 0; j < 3; j++) {
            BitStream_PutBits(bs, (u32)level_times[i].times[j].major_units, 4, 4U);
            BitStream_PutBits(bs, (u32)(u8)level_times[i].times[j].minor_units, 1, 6U);
        }
        BitStream_PutBits(bs, (u32)stage_comp[i], 1, 2U);
    }
    for (i = 0; i < 0x0B; i++) {
        BitStream_PutBits(bs, (u32)weapon_unlocks[i], 1, 1U);
    }
    for (i = 0; i < 4; i++) {
        BitStream_PutBits(bs, (u32)cheats_a[i], 1, 1U);
    }
    for (i = 0; i < 3; i++) {
        BitStream_PutBits(bs, (u32)cheats_b[i], 1, 1U);
    }
    for (i = 0; i < 3; i++) {
        BitStream_PutBits(bs, (u32)cheats_c[i], 1, 1U);
    }
    StageActor_NoOp();
}
