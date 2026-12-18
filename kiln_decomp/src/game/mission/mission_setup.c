/* Modular unit mission/mission_setup: Mission_TriggerEndSequence, Mission_UpdateEndSequence. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

void Mission_TriggerEndSequence(s32 outcome_code) {
    if (gStageMenu_BootConfig != 0) {
        gMission_TriggerEndSequence_State = 0;
    }
    gGame_MainLoopTick_Buffer_3[0] = 1;
    gGame_MainLoopTick_Buffer_2[0] = 0xB;
    gTitleMenuActor_Spawn_Buffer[0] = 1;
    StageMenu_InitSession(outcome_code & 0xFF);
}

void Mission_UpdateEndSequence(void) {
    u8 next_stage = gGame_MainLoopTick_Buffer_4[0];
    s32 is_multiplayer;
    s32 music_track;
    u8 cam_stage_id;
    u8 demo_mode;

    Scheduler_FlushTaskQueue();
    LevelLoader_LoadStage(next_stage);
    is_multiplayer = (gStageMenu_BootConfig != 0) ? 1 : 0;
    if (is_multiplayer != 0) {
        Hud_DrawSplitscreenBorders();
        Ovl01_Multiplayer_BuildNavGraph((s16)next_stage, 1);
    }

    gStage_ProfileSlotStats[0] = 0;
    gCutscene_Tick_Buffer_3[0] = 0;
    gCutscene_Tick_Buffer_4[0] = 0;
    gCutscene_Tick_Buffer_5[0] = 0;
    gGame_MainLoopTick_Flag = 0;
    gStageMenu_HiResModeWords = Mission_ResetFrameTimer();

    cam_stage_id = Mission_GetCamStageId();
    music_track = -1;
    switch ((MissionStageId)cam_stage_id) {
        case MISSION_STAGE_01:
            music_track = 2;
            break;
        case MISSION_STAGE_02:
        case MISSION_STAGE_11:
        case MISSION_STAGE_41:
            music_track = -1;
            break;
        case MISSION_STAGE_16:
        case MISSION_STAGE_18:
        case MISSION_STAGE_25:
        case MISSION_STAGE_28:
            music_track = 0x11;
            break;
        case MISSION_STAGE_20:
            music_track = 5;
            break;
        case MISSION_STAGE_29:
            music_track = 0xA;
            break;
        case MISSION_STAGE_33:
            music_track = 9;
            break;
        case MISSION_STAGE_34:
            music_track = 8;
            break;
        case MISSION_STAGE_36:
            gStage_ProfileSlotStats[0] = 1;
            if (gStageMenu_BootConfig != 0) {
                music_track = Mission_GetStageMusicTrack(-1);
            }
            break;
        case MISSION_STAGE_38:
            music_track = 0x10;
            break;
        case MISSION_STAGE_40:
            music_track = 0xC;
            break;
        default:
            if (gStageMenu_BootConfig != 0) {
                music_track = Mission_GetStageMusicTrack(-1);
            }
            break;
    }

    if (music_track != -1) {
        Music_PlaySequence(music_track);
    }

    demo_mode = gMath_DemoCycleState[0];
    if ((demo_mode != 0) && (next_stage != 0x24)) {
        if (demo_mode == 1) {
            Demo_StartRecording();
        } else {
            Demo_StartPlayback();
        }
    }
}
