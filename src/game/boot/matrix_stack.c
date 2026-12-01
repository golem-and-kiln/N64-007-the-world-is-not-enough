/* Modular unit boot/matrix_stack: Matrix_SetScaleF, Matrix_SetScaleTranslateF, Matrix_BuildActorTransformF and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

void Matrix_SetScaleF(f32 *mtx_raw, f32 scale) {
    void *raw = mtx_raw;
    Mtx4f *mtx = raw;
    s32 row;
    s32 col;

    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            mtx->m[row][col] = (row == col) ? scale : 0.0f;
        }
    }
    mtx->m[3][3] = 1.0f;
}

void Matrix_SetScaleTranslateF(void *mtx_ptr, f32 x, f32 y, f32 z, f32 scale) {
    Mtx4f *mtx = mtx_ptr;

    Matrix_SetScaleF(&mtx->m[0][0], scale);
    mtx->m[3][0] = x;
    mtx->m[3][1] = y;
    mtx->m[3][2] = z;
}

void Matrix_BuildActorTransformF(void *actor_ptr, f32 scale) {
    Actor *actor = actor_ptr;
    void *raw_mtx = &gCamera_ScratchMatrixA;
    Mtx4f *mtx = raw_mtx;

    guPositionF(mtx->m, actor->rot.x * 0.087890625f, actor->rot.y * 0.087890625f,
                actor->rot.z * 0.087890625f, scale, actor->pos.x * 64.0f, actor->pos.y * 64.0f,
                actor->pos.z * 64.0f);
}

void Matrix_BuildReflectionTransformF(void *actor_ptr, void *plane_ctx_ptr) {
    Actor *actor = actor_ptr;
    Room *plane_ctx = plane_ctx_ptr;
    void *raw_mtx = &gCamera_ScratchMatrixA;
    Mtx4f *mtx = raw_mtx;
    f32 water_y = plane_ctx->water_plane->height;

    guPositionF(mtx->m, actor->rot.x * 0.087890625f, actor->rot.y * 0.087890625f,
                actor->rot.z * 0.087890625f, actor->scale, actor->pos.x * 64.0f,
                (water_y - (actor->pos.y - water_y)) * 64.0f, actor->pos.z * 64.0f);
    gModelRender_DrawActor_Value_1 = -gModelRender_DrawActor_Value_1;
    gMatrix_LoadCutsceneBoneF_Value_2 = -gMatrix_LoadCutsceneBoneF_Value_2;
    gModelRender_DrawActor_Value_4 = -gModelRender_DrawActor_Value_4;
}

void Matrix_LoadCutsceneBoneF(void *actor_ptr) {
    Actor *actor = actor_ptr;
    Mtx3x3Pos *track_mtx = Cutscene_GetTrackTransform(actor);

    gCamera_ScratchMatrixA = track_mtx->m[0][0];
    gModelRender_DrawActor_Value_1 = track_mtx->m[1][0];
    gModelRender_DrawActor_Value_2 = track_mtx->m[2][0];
    gMatrix_LoadCutsceneBoneF_State_1 = 0.0f;

    gMatrix_LoadCutsceneBoneF_Value_1 = track_mtx->m[0][1];
    gMatrix_LoadCutsceneBoneF_Value_2 = track_mtx->m[1][1];
    gMatrix_LoadCutsceneBoneF_Value_3 = track_mtx->m[2][1];
    gMatrix_LoadCutsceneBoneF_State_2 = 0.0f;

    gModelRender_DrawActor_Value_3 = track_mtx->m[0][2];
    gModelRender_DrawActor_Value_4 = track_mtx->m[1][2];
    gModelRender_DrawActor_Value_5 = track_mtx->m[2][2];
    gMatrix_LoadCutsceneBoneF_State_3 = 0.0f;

    gMatrix_LoadCutsceneBoneF_Value_4 = actor->pos.x * 64.0f;
    gMatrix_LoadCutsceneBoneF_Value_5 = actor->pos.y * 64.0f;
    gMatrix_LoadCutsceneBoneF_Value_6 = actor->pos.z * 64.0f;
    gMatrix_LoadCutsceneBoneF_Value_7 = 1.0f;
}
