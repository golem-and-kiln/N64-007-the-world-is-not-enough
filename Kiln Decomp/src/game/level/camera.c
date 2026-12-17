/* Modular unit level/camera: Camera_SpawnPlayerCameraActor. */

#include "game_api.h"
#include "level/stage_actors.h"

void *Camera_SpawnPlayerCameraActor(void *pos_ptr, void *rot_ptr, s16 player_slot) {
    Vec3f *pos = (Vec3f *)pos_ptr;
    Vec3f *rot = (Vec3f *)rot_ptr;
    StageActorObject *actor;
    TriggerZoneData *zone;
    StageCameraView *cam;
    s32 width_px;
    s32 height_px;
    f32 rx;
    f32 ry;
    f32 rz;

    if (gStageMenu_BootConfig != 0) {
        return NULL;
    }
    cam = StageActors_GetSecondaryCamera();
    if (cam != NULL) {
        Memory_FreeTagged(cam, 0x0E);
        StageActors_SetSecondaryCamera(NULL);
    }
    actor = (StageActorObject *)Actor_AllocAndInsertHead(8, 0, 0);
    if (actor == NULL) {
        return NULL;
    }
    zone = (TriggerZoneData *)actor->ext_data;
    Camera_CreatePlayerSlot(1, StageActors_GetWorldRootPtr());
    cam = StageActors_GetSecondaryCamera();
    width_px = 0x3C;
    height_px = 0x5A;
    Camera_InitStruct(StageActors_GetSecondaryCamPtrPtr());
    if (gHud_DrawSplitscreenBorders_Flag != 0) {
        width_px = 0x78;
        height_px = 0xB4;
    }
    Camera_SetViewportRect(cam, 230.0f, (f32)width_px, 120.0f, (f32)height_px, NULL, 0.0f);
    cam->flags |= 0x100U;
    cam->pos.x = pos->x;
    cam->pos.y = pos->y;
    cam->pos.z = pos->z;
    gAi_MaskCameraVisFlags[0] |= 2U;
    gRender_DrawFrameScene_Buffer_1[0] |= 2U;
    gAi_ExplosionPlayerBits[0] |= 2U;
    cam->flags = (cam->flags & ~7U) | 2U;
    if (rot != NULL) {
        Vec3_ToPitchYawRadians(&cam->rot_rad, rot->x, rot->y, rot->z);
        cam->rot_rad.x = -cam->rot_rad.x;
        cam->rot_rad.z = 3.1415927f;
    }
    Actor_MarkTypeForRemoval(0x1D);
    Actor_MarkTypeForRemoval(0x1E);
    Actor_MarkTypeForRemoval(7);
    actor->actor_type = (u16)player_slot;
    actor->prev_pos.x = pos->x;
    actor->prev_pos.y = pos->y;
    actor->prev_pos.z = pos->z;
    actor->pos.x = actor->prev_pos.x;
    actor->pos.y = actor->prev_pos.y;
    actor->pos.z = actor->prev_pos.z;
    rx = cam->rot_rad.x * 651.8986f;
    actor->rot.x = rx;
    actor->vel.x = rx;
    ry = cam->rot_rad.y * 651.8986f;
    actor->rot.y = ry;
    actor->vel.y = ry;
    rz = cam->rot_rad.z * 651.8986f;
    actor->state_code = 0;
    actor->rot.z = rz;
    actor->vel.z = rz;
    zone->sweep_timer = 0x1EU;
    WorldRoom_AssignActorToRoom(StageActors_GetDefaultWorldRoomList(), actor, 1);
    return actor;
}
