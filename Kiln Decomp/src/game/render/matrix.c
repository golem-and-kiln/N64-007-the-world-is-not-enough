/* Modular unit render/matrix: Matrix_BuildRotationAndInverse. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Matrix_BuildRotationAndInverse(void * actor_pose, s32 build_forward, s32 build_inverse) {
    RenderActorPose *pose = Render_PtrAsActorPose(actor_pose);
    Vec3s angles_s16;

    if (build_forward != 0) {
        angles_s16.x = (s16)(s32)(pose->rot_rad.x * 651.8986f);
        angles_s16.y = (s16)(s32)(pose->rot_rad.y * 651.8986f);
        angles_s16.z = (s16)(s32)(pose->rot_rad.z * 651.8986f);
        Math_Matrix3x3FromEulerZXY(&angles_s16, Render_S32AsPtr(build_forward));
    }
    if (build_inverse != 0) {
        angles_s16.x = (s16)(s32)-(pose->rot_rad.x * 651.8986f);
        angles_s16.y = (s16)(s32)-(pose->rot_rad.y * 651.8986f);
        angles_s16.z = (s16)(s32)-(pose->rot_rad.z * 651.8986f);
        Math_Matrix3x3FromEulerYXZInv(&angles_s16, Render_S32AsPtr(build_inverse));
    }
}
