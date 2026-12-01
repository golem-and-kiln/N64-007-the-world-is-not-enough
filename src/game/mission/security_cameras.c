/* Modular unit mission/security_cameras: SecurityCam_Spawn, SecurityCam_Update. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

void *SecurityCam_Spawn(f32 *pos, void *rot, s32 model_id, s32 path_id, u8 flags, u8 room_flag, s32 cam_data) {
    MissionActor *cam_actor = Mission_AllocActorHead(ACTOR_KIND_SECURITY_CAM, pos, rot);

    if (cam_actor != NULL) {
        SecurityCamState *cam = Mission_GetCamState(cam_actor);

        cam->point_count = (s16)(path_id & 0xFF);
        cam->points = (SplineControlPoint *)(uintptr_t)model_id;
        cam->segment_index = -1;
        cam->progress = 0.0f;
        cam->speed = 1.0f / (f32)(u32)cam_data;
        Path_EvaluateSplinePoint(Mission_GetCamSpline(cam), 0, 0.0f);

        cam_actor->main_state = SECURITY_CAM_PHASE_IDLE;
        cam_actor->kind = ACTOR_KIND_SECURITY_CAM;
        cam->cam_flags = flags;
        cam->room_flag = room_flag;

        if (model_id == 0) {
            CameraState *slot0 = Mission_GetCameraSlot(0);
            Camera_SnapToActorPose(cam_actor, slot0);
            slot0->mode_flags = 1;
            WorldRoom_AssignActorToRoom(Mission_GetDefaultSpawnRoom(), cam_actor, 0);
        }
    }
    return cam_actor;
}

void SecurityCam_Update(void *cam_entity) {
    MissionActor *cam_actor = cam_entity;
    SecurityCamState *cam = Mission_GetCamState(cam_actor);
    CameraState *cutscene_cam;
    MissionActor *player;
    u32 idx;

    switch ((SecurityCamPhase)cam_actor->main_state) {
        case SECURITY_CAM_PHASE_IDLE:
            if (Mission_GetStageAlertFlag(cam->cam_flags) == 0) {
                return;
            }
            if (gGame_MainLoopTick_Buffer_5[0] == 0) {
                cam_actor->runtime_flags |= 1;
                return;
            }
            player = Mission_GetPlayerActor();
            gGame_MainLoopTick_Buffer_5[0] = 0;
            {
                Vec3f *spawn_pos = &player->pos;
                Vec3f *spawn_dir = (Vec3f *)&player->move_speed;

                if (Player_IsControllable(player) != 0) {
                    for (idx = 0; idx < (u32)gSecurityCam_Update_State; idx++) {
                        if (Mission_GetPlayerCheckpointId(idx) == cam->cam_flags) {
                            spawn_pos = Mission_GetPlayerCheckpointPos(idx);
                            spawn_dir = Mission_GetPlayerCheckpointDir(idx);
                            break;
                        }
                    }
                    Player_Respawn(player, spawn_pos, spawn_dir);
                    Anim_SelectInterpolatorMode(1);
                    cam_actor->main_state = SECURITY_CAM_PHASE_ACTIVATE;
                }
            }
            return;

        case SECURITY_CAM_PHASE_ACTIVATE:
            Camera_CreatePlayerSlot(2, Mission_GetStageRoomHead());
            cutscene_cam = Mission_GetCutsceneCamera();
            Mission_InitCutsceneCamera(cutscene_cam);
            Camera_SetViewportRect(cutscene_cam, 160.0f, 120.0f, 320.0f, 180.0f, NULL, 0.0f);
            Camera_SnapToActorPose(cam_actor, cutscene_cam);
            cutscene_cam->mode_flags |= 0x10;
            gAi_ExplosionPlayerBits[0] = (gAi_ExplosionPlayerBits[0] | 4) & 0xFE;
            gRender_DrawFrameScene_Buffer_1[0] &= 0xFE;
            cam->segment_index = -1;
            cam->progress = 0.01f;
            Camera_SnapToActorPose(cam_actor, cutscene_cam);
            cam_actor->main_state = SECURITY_CAM_PHASE_TRACKING;
            return;

        case SECURITY_CAM_PHASE_TRACKING:
            cam_actor->state_flags |= 1;
            cam->progress += cam->speed;
            Path_AdvanceEntityAlongSpline(cam_actor, Mission_GetCamSpline(cam));
            Camera_SnapToActorPose(cam_actor, Mission_GetCutsceneCamera());
            if ((Mission_GetStageAlertFlag(cam->cam_flags) == 0) || (cam->segment_index >= (cam->point_count - 4))) {
                cam_actor->main_state = SECURITY_CAM_PHASE_SHUTDOWN;
            }
            return;

        case SECURITY_CAM_PHASE_SHUTDOWN:
            Mission_SetStageAlertFlag(cam->room_flag, 1);
            gAi_ExplosionPlayerBits[0] |= 1;
            gRender_DrawFrameScene_Buffer_1[0] |= 1;
            Memory_FreeTagged(Mission_GetCutsceneCamera(), 0xE);
            Mission_SetCutsceneCamera(NULL);
            Anim_SelectInterpolatorMode(0);
            gGame_MainLoopTick_Buffer_5[0] = 1;
            cam_actor->runtime_flags |= 1;
            return;
    }
}
