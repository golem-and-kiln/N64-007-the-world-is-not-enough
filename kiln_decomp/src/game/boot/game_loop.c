/* Modular unit boot/game_loop: Game_ResetSessionState, Game_MainLoopTick, Game_ResetFrameTimer and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

static f32 Boot_BitsToFloat(u32 bits);
static u32 Boot_FloatToBits(f32 val);

static u32 Boot_FloatToBits(f32 val) {
    BootFloatBitsConv conv;

    conv.fval = val;
    return conv.bits;
}

static f32 Boot_BitsToFloat(u32 bits) {
    BootFloatBitsConv conv;

    conv.bits = bits;
    return conv.fval;
}

void Game_ResetSessionState(void) {
    void *raw_cams = &gAi_CameraArray;
    Camera **cams = raw_cams;
    u32 i;

    gStageMenu_HiResModeWords = 0;
    for (i = 0; i < 3U; i++) {
        Render_DrawFrameScene();
    }

    Audio_StopAll();
    Scheduler_FlushTaskQueue();
    LevelLoader_ResetEngineState();
    LevelLoader_BeginStageLoad(0xF);
    LevelLoader_PreloadStageAssets(0xF);
    LevelLoader_FinalizeWorldLink();
    LevelLoader_ActivateWorld();
    Hud_CreateOverlayElement(0xF, 0);

    cams[0]->render_flags &= ~CAMERA_FLAG_CLEAR_ACTIVE;
    cams[0]->clear_frames = 0;
    gStage_ProfileSlotStats[0] = 0;
    gCutscene_Tick_Buffer_3[0] = 0;
    gCutscene_Tick_Buffer_4[0] = 0;
    gCutscene_Tick_Buffer_5[0] = 0;
    gStageMenu_HiResModeWords = 1;

    for (i = 0; i < 3U; i++) {
        Render_DrawFrameScene();
    }
    Game_ResetFrameTimer();
}

void Game_MainLoopTick(void) {
    void *raw_cams = &gAi_CameraArray;
    Camera **cams = raw_cams;
    s32 draw_and_render = 0;
    s32 check_save_and_draw = 0;
    s32 poll_pause_exit = 0;

    switch ((GameMode)gGameMode_Set_Buffer[0]) {
        case GAME_MODE_BOOT_MENU:
            StageMenu_ResetGlobalState(0);
            LevelLoader_BootFrontEnd();
            cams[0]->fade_alpha = 0.0f;
            GameMode_Set(GAME_MODE_LOGO_FADE_IN);
            return;

        case GAME_MODE_DEATH_MENU_INIT:
            gGameMode_Set_Buffer[0] = GAME_MODE_DEATH_FADE_IN;
            gGame_MainLoopTick_State_1 = gGame_MainLoopTick_State_6;
            /* fall through */
        case GAME_MODE_DEATH_FADE_IN:
            if (gStage_ProfileSlotStats[0] == 0 && (gGame_MainLoopTick_State_6 - gGame_MainLoopTick_State_1) >= 0x1C3) {
                gGameMode_Set_Buffer[0] = GAME_MODE_PAUSE_ENTER;
            }
            check_save_and_draw = 1;
            break;

        case GAME_MODE_LOGO_FADE_IN:
            cams[0]->fade_alpha += 0.06666667f;
            if (cams[0]->fade_alpha > 1.0f) {
                cams[0]->fade_alpha = 1.0f;
                gGameMode_Set_Buffer[0] = GAME_MODE_INGAME;
            }
            check_save_and_draw = 1;
            break;

        case GAME_MODE_INGAME:
            check_save_and_draw = 1;
            break;

        case GAME_MODE_PAUSE_ENTER:
        case GAME_MODE_MISSION_FAIL:
            if (gStage_ProfileSlotStats[0] == 0) {
                cams[0]->fade_alpha -= (1.0f / 30.0f);
                gGame_MainLoopTick_Buffer_5[0] = 0;
                if (cams[0]->fade_alpha < 0.0f) {
                    cams[0]->fade_alpha = 0.0f;
                    Audio_StopAll();
                    if (gGameMode_Set_Buffer[0] == GAME_MODE_PAUSE_ENTER) {
                        MissionState_EndLevel(8);
                    } else if (gGameMode_Set_Buffer[0] == GAME_MODE_MISSION_FAIL) {
                        MissionState_EndLevel(4);
                    }
                }
            }
            poll_pause_exit = 1;
            break;

        case GAME_MODE_PAUSE_EXIT:
        case GAME_MODE_PAUSE_RETURN:
            if (gStage_ProfileSlotStats[0] == 0) {
                cams[0]->flash_alpha += (1.0f / 15.0f);
                gGame_MainLoopTick_Buffer_5[0] = 0;
                if (cams[0]->flash_alpha > 1.0f) {
                    cams[0]->flash_alpha = 1.0f;
                    gGameMode_Set_Buffer[0] = (gGameMode_Set_Buffer[0] == GAME_MODE_PAUSE_EXIT)
                                                  ? GAME_MODE_PAUSE_ENTER
                                                  : GAME_MODE_MISSION_FAIL;
                }
            }
            poll_pause_exit = 1;
            break;

        case GAME_MODE_STAGE_LOAD:
            Game_ResetSessionState();
            if (gGame_MainLoopTick_Buffer_4[0] == 0x24) {
                gGame_MainLoopTick_Buffer_3[0] = 0;
                gStageMenu_BootConfig = 0;
                gGame_MainLoopTick_Buffer_2[0] = 0xC;
            } else {
                gGame_MainLoopTick_Buffer_1[0] = 0;
                gGame_MainLoopTick_Buffer_3[0] = 1;
            }
            gGameMode_Set_Buffer[0] = GAME_MODE_END_SEQUENCE;
            return;

        case GAME_MODE_END_SEQUENCE:
            Mission_UpdateEndSequence();
            cams[0]->fade_alpha = 0.0f;
            GameMode_Set(GAME_MODE_LOGO_FADE_IN);
            return;

        case GAME_MODE_CUTSCENE_LOAD:
            Game_ResetSessionState();
            gStageMenu_HiResModeWords = 1;
            /* fall through */
        case GAME_MODE_CUTSCENE_INIT:
            Cutscene_UpdatePlayback();
            gGameMode_Set_Buffer[0] = GAME_MODE_CUTSCENE_PLAY;
            return;

        case GAME_MODE_CUTSCENE_PLAY:
            Render_BuildAndSubmitFrame();
            Render_DrawFrameScene();
            if (gGame_MainLoopTick_Flag != 0) {
                gAnim_InitActorRig_Buffer[0] = 0;
                GameMode_Set(GAME_MODE_STAGE_LOAD);
            }
            return;

        case GAME_MODE_CUTSCENE_CLEANUP:
            Cutscene_CleanupAndUnload();
            return;

        case GAME_MODE_FADE_OUT_TO_MODE:
        case GAME_MODE_FADE_IN_TO_MODE:
        case GAME_MODE_FADE_STEP:
            if (gGameMode_Set_Buffer[0] == GAME_MODE_FADE_OUT_TO_MODE ||
                gGameMode_Set_Buffer[0] == GAME_MODE_FADE_IN_TO_MODE) {
                gGame_MainLoopTick_State_2 = Boot_FloatToBits(
                    (gGameMode_Set_Buffer[0] == GAME_MODE_FADE_OUT_TO_MODE) ? -0.06666667f : 0.06666667f);
                gGame_MainLoopTick_State_1 = 4;
                gGameMode_Set_Buffer[0] = GAME_MODE_FADE_STEP;
                gGame_MainLoopTick_State_4 = gGame_MainLoopTick_Buffer_5[0];
            }
            cams[0]->fade_alpha += Boot_BitsToFloat(gGame_MainLoopTick_State_2);
            if (cams[0]->fade_alpha <= 0.0f || cams[0]->fade_alpha >= 1.0f) {
                if (cams[0]->fade_alpha < 0.0f) {
                    cams[0]->fade_alpha = 0.0f;
                } else if (cams[0]->fade_alpha > 1.0f) {
                    cams[0]->fade_alpha = 1.0f;
                }
                if (gGame_MainLoopTick_State_1 > 0) {
                    gGame_MainLoopTick_State_1--;
                } else {
                    gGame_MainLoopTick_Buffer_5[0] = gGame_MainLoopTick_State_4;
                    GameMode_Set(gGame_MainLoopTick_State_3);
                }
            }
            Render_DrawFrameScene();
            return;

        case GAME_MODE_DEMO_STOP:
            Demo_StopPlayback();
            return;

        case GAME_MODE_MULTIPLAYER_SETUP:
            Menu_FinishMultiplayerSetup();
            Render_BuildAndSubmitFrame();
            Render_DrawFrameScene();
            if (gGame_MainLoopTick_Flag != 0) {
                GameMode_Set(GAME_MODE_STAGE_LOAD);
            }
            return;

        default:
            return;
    }

    if (check_save_and_draw != 0) {
        if (gGame_MainLoopTick_Flag != 0) {
            GameMode_Set(GAME_MODE_STAGE_LOAD);
            return;
        }
        SaveData_GetLastError();
        if (gMath_DemoMode[0] == 0 && gGame_MainLoopTick_Buffer_3[0] != 0) {
            if (gStageMenu_BootConfig == 0) {
                if (SaveData_IsValidBlockType(0xA3, 0) == 0) {
                    Mission_TriggerEndSequence(0);
                }
            } else {
                s32 player_count = gGame_MainLoopTick_State_5;

                if (player_count > 0 && gStage_ProfileSlotStats[0] == 0) {
                    s32 idx;
                    for (idx = 0; idx < player_count; idx++) {
                        if (SaveData_IsValidBlockType(0xA3, (u16)idx) == 0) {
                            Mission_TriggerEndSequence(0);
                            break;
                        }
                        if (gStage_ProfileSlotStats[0] != 0) {
                            break;
                        }
                    }
                }
            }
        }
        draw_and_render = 1;
    } else if (poll_pause_exit != 0) {
        if (gGame_MainLoopTick_Flag != 0) {
            GameMode_Set(GAME_MODE_STAGE_LOAD);
            return;
        }
        draw_and_render = 1;
    }

    if (draw_and_render != 0) {
        Render_BuildAndSubmitFrame();
        Render_DrawFrameScene();
    }
}

void Game_ResetFrameTimer(void) {
    u64 now = osGetTime();

    gGame_ResetFrameTimer_Block_3 = 0;
    gGame_ResetFrameTimer_Block_4 = 0;
    Render_WriteTimePair(&gGame_ResetFrameTimer_Block_5, &gGame_ResetFrameTimer_Block_6, now);
    gGame_ResetFrameTimer_Block_1 = 0;
    gGame_ResetFrameTimer_Block_2 = 0;
}
