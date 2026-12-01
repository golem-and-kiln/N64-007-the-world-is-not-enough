/* Modular unit level/camera_collision: Camera_SnapToPlayerEye, Camera_AimYawAtActor, Camera_SmoothPitchToActor and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

void Camera_SnapToPlayerEye(void * player_actor, void * camera) {
    WorldActor * actor = player_actor;
    WorldCamera * cam = camera;
    ActorPoseState * pose = actor->extra_state;
    f32 look_offset;

    cam->pos.x = actor->pos.x;
    cam->pos.y = actor->pos.y + pose->eye_height;
    cam->pos.z = actor->pos.z;

    look_offset = pose->look_pitch * 1024.0f;
    cam->rot_rad.y = actor->rot.y * 0.0015339808f;
    cam->rot_rad.x = (actor->rot.x - look_offset) * 0.0015339808f;
    cam->rot_rad.z = (actor->rot.z * 0.0015339808f) + 3.1415927f;
}

void Camera_AimYawAtActor(void * target_actor, void * camera) {
    WorldActor * target = target_actor;
    WorldCamera * cam = camera;

    cam->rot_rad.y = Math_Atan2Fast(target->pos.x - cam->pos.x, target->pos.z - cam->pos.z);
}

void Camera_SmoothPitchToActor(void * target_actor, void * camera, f32 lerp_factor) {
    WorldActor * target = target_actor;
    WorldCamera * cam = camera;
    f32 dx = target->pos.x - cam->pos.x;
    f32 dz = target->pos.z - cam->pos.z;
    f32 dy = target->pos.y - cam->pos.y;
    f32 horiz_dist = Vec2_LengthApprox(dx, dz);
    f32 target_pitch = -Math_Atan2Fast(dy, horiz_dist);

    cam->rot_rad.x += (target_pitch - cam->rot_rad.x) * lerp_factor;
}

void Camera_SmoothHeightToActor(void * target_actor, void * camera, f32 lerp_factor, f32 height_offset) {
    WorldActor * target = target_actor;
    WorldCamera * cam = camera;
    f32 target_y = target->pos.y + height_offset + 0.0f;

    cam->pos.y += (target_y - cam->pos.y) * lerp_factor;
}

void Camera_OrbitBehindTarget(void * target_pos, void * target_rot, void * camera, f32 lerp_factor, f32 orbit_dist) {
    Vec3f * pos = target_pos;
    Vec3f * rot = target_rot;
    WorldCamera * cam = camera;
    f32 dist = orbit_dist + (-7.0f);
    f32 yaw_angle = rot->y + (-1.466f * 651.8986f);
    f32 sin_yaw = Math_SinBinaryAngle(yaw_angle);
    f32 cos_yaw = Math_CosBinaryAngle(yaw_angle);
    f32 desired_x = pos->x - (dist * sin_yaw);
    f32 desired_z = pos->z - (dist * cos_yaw);

    cam->pos.x += (desired_x - cam->pos.x) * lerp_factor;
    cam->pos.z += (desired_z - cam->pos.z) * lerp_factor;
}

void Camera_UpdateRoomTracking(void * camera) {
    WorldCamera * cam = camera;
    WorldRoom * room = cam->tracked_room;
    PortalStepHit * step_hit;

    if (room == NULL) {
        cam->tracked_room = WorldRoom_FindContainingPoint(&cam->pos.x);
    } else {
        step_hit = Collision_StepRoomAndMesh(room, &cam->prev_pos, &cam->pos, NULL);
        if (step_hit != NULL) {
            cam->tracked_room = step_hit->room;
        }
    }

    if ((cam->tracked_room != NULL) && !WorldRoom_ContainsPoint(&cam->pos.x, cam->tracked_room)) {
        cam->pos = cam->prev_pos;
    } else {
        cam->prev_pos = cam->pos;
    }

    room = cam->tracked_room;
    if (room != NULL) {
        if ((room->room_flags & 0x04000000U) != 0U) {
            cam->flags |= 0x20U;
        } else {
            cam->flags &= ~0x20U;
        }

        if (cam->pos.y <= room->mesh_hdr->water_height) {
            cam->flags |= 0x8U;
        } else {
            cam->flags &= ~0x8U;
        }

        Camera_SetFieldOfView(cam, cam->fov_y);
    } else {
        cam->tracked_room = room;
    }
}

void Camera_SetViewportRect(void * camera, f32 x, f32 y, f32 width, f32 height, void * unused_ptr, f32 fov_y) {
    WorldCamera * cam = camera;
    f32 scaled_y = y;
    f32 scaled_height = height;
    f32 half_w;
    f32 half_h;

    if (gHud_DrawSplitscreenBorders_Flag != 0) {
        scaled_y += scaled_y;
        scaled_height += scaled_height;
    }

    half_w = width * 0.5f;
    half_h = scaled_height * 0.5f;

    cam->half_width = half_w;
    cam->half_height = half_h;
    cam->view_param_70 = unused_ptr;
    cam->view_param_74 = fov_y;
    cam->viewport_x = x;
    cam->viewport_y = scaled_y;
    cam->room = Level_GetDefaultWorldRoom();
    cam->clip_right = half_w;
    cam->clip_bottom = half_h;
    cam->clip_left = -half_w;
    cam->clip_top = -half_h;

    Camera_SetFieldOfView(cam, 60.0f);
}

void Camera_SetFieldOfView(void * camera, f32 fov_y) {
    WorldCamera * cam = camera;
    f32 tan_half_fov;
    f32 depth_scale;
    f32 inv_tan;
    f32 proj_x;
    f32 proj_y;

    if (cam == NULL) {
        return;
    }

    cam->fov_y = fov_y;
    if ((cam->half_width == 0.0f) || (cam->half_height == 0.0f)) {
        return;
    }

    if ((gStageMenu_BootConfig == 0) || (gHud_QueueTextMessage_State_2 == 1)) {
        cam->aspect_ratio = (gWidescreenEnabledFlag[0] == 0) ? (4.0f / 3.0f) : (16.0f / 9.0f);
    } else if (gHud_QueueTextMessage_State_2 == 2) {
        if (gHud_QueueTextMessage_Buffer[0] == 1) {
            cam->aspect_ratio = (gWidescreenEnabledFlag[0] == 0) ? (2.0f / 3.0f) : (8.0f / 9.0f);
        } else {
            cam->aspect_ratio = (gWidescreenEnabledFlag[0] == 0) ? (8.0f / 3.0f) : (32.0f / 9.0f);
        }
    } else if (gHud_QueueTextMessage_State_2 >= 3) {
        cam->aspect_ratio = (gWidescreenEnabledFlag[0] == 0) ? (4.0f / 3.0f) : (16.0f / 9.0f);
    }

    tan_half_fov = Math_Tanf(fov_y * 0.008726646f);
    depth_scale = -(175.0f + 0.2f) / (0.2f - 175.0f);
    inv_tan = 1.0f / tan_half_fov;

    proj_x = (depth_scale * ((cam->clip_right - cam->clip_left) * 0.5f)) * inv_tan;
    proj_y = (depth_scale * ((cam->clip_bottom - cam->clip_top) * 0.5f)) * inv_tan;

    cam->proj_scale_y = proj_y;
    cam->proj_scale_x = proj_x / cam->aspect_ratio;
}

void Camera_SetAllFieldOfView(f32 fov_y) {
    s32 i;

    for (i = 0; i < 6; i++) {
        Camera_SetFieldOfView(Level_GetCameraSlots()[i], fov_y);
    }
}

void Camera_CreatePlayerSlot(s16 slot_index, void * world_root) {
    WorldCamera * cam = Camera_AllocStruct();
    s32 root_val = (s32)(u64)world_root;

    cam = Camera_AttachWorldRoot(cam, root_val);
    Level_GetCameraSlots()[slot_index] = cam;
    cam->player_slot = slot_index;
}
