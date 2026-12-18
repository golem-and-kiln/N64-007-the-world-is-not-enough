/* Modular unit render/render_camera: Camera_InitStruct, Camera_AllocStruct, Camera_AttachWorldRoot and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Camera_InitStruct(void ** camera) {
    RenderCameraState *cam = Render_PtrAsCamera(camera);
    cam->world_root = NULL;
    cam->hud_cmd_head = NULL;
    cam->pass_flags = 0;
    cam->viewport_mode = 0;
    cam->scissor_x = 0;
    cam->scissor_y = 0;
    cam->scissor_enabled = 0;
    cam->active_flag = 1;
    cam->pos.z = 0.0f;
    cam->pos.y = 0.0f;
    cam->pos.x = 0.0f;
    cam->rot.x = 0.0f;
    cam->rot.y = 0.0f;
    cam->target_offset.y = 0.0f;
    cam->near_plane = 0.0f;
    cam->target_offset.x = 0.0f;
    cam->target_offset.z = 0.0f;
    cam->rot.z = 3.1415927f;
    cam->bob_scale = 1.0f;
    cam->aspect_ratio = 1.0f;
    cam->fov_scale = 2.0f;
}

void * Camera_AllocStruct(void) {
    void *cam = Render_AllocTaggedPtr(0x14C, 0xE);
    Camera_InitStruct(Render_PtrAsVoidPtrSlot(cam));
    return cam;
}

void * Camera_AttachWorldRoot(void * camera, s32 world_root) {
    RenderCameraState *cam = Render_PtrAsCamera(camera);
    if (cam == NULL) {
        return NULL;
    }
    cam->pass_flags = world_root;
    return cam;
}

void Camera_SnapToActorPose(void * actor, void * camera) {
    RenderActorPose *pose = Render_PtrAsActorPose(actor);
    RenderCameraState *cam = Render_PtrAsCamera(camera);

    cam->pos = pose->pos;
    cam->rot.x = pose->cam_angles.x * 0.0015339808f;
    cam->rot.y = pose->cam_angles.y * 0.0015339808f;
    cam->rot.z = (pose->cam_angles.z * 0.0015339808f) + 3.1415927f;
}

void Camera_ApplyWalkingBob(void * camera, f32 bob_weight) {
    RenderCameraState *cam = Render_PtrAsCamera(camera);
    f32 next_phase = cam->bob_phase + 0.052359883f;
    f32 amp_x = (cam->bob_scale - 1.0f) * bob_weight;
    f32 amp_y;
    f32 amp_z;

    cam->bob_phase = next_phase;
    amp_y = (cam->bob_scale - 1.0f) * bob_weight;
    cam->rot.x += amp_x * sinf(2.0f * next_phase);
    amp_z = (cam->bob_scale - 1.0f) * bob_weight;
    cam->rot.y += amp_y * sinf(cam->bob_phase);
    cam->rot.z += amp_z * sinf(cam->bob_phase * 3.0f);
}
