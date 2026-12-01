/* Modular unit ai/camera: Camera_ApplyExplosionShake. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Camera_ApplyExplosionShake(void *origin, f32 intensity) {
    u32 slot_idx;

    for (slot_idx = 0U; slot_idx < 4U; slot_idx++) {
        AiCameraState *cam = Ai_GetCamera((s32)slot_idx);
        if (cam != NULL) {
            f32 shake = (100.0f - Vec3_DistanceApprox(origin, &cam->world_pos)) * intensity;
            if (shake > 0.0f) {
                cam->shake_intensity = shake;
            }
            if ((Ai_GetExplosionPlayerBits()[0] & (1 << slot_idx)) != 0) {
                cam->hurt_vignette += 2.0f * shake;
            }
            if (cam->hurt_vignette > 1.0f) {
                cam->hurt_vignette = 1.0f;
            }
            if (cam->hurt_vignette < 0.0f) {
                cam->hurt_vignette = 0.0f;
            }
        }
    }
}
