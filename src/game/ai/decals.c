/* Modular unit ai/decals: Decal_ComputeSurfaceNormal, Decal_PlaceSurfaceMark, Decal_PlaceOrientedMark and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Decal_ComputeSurfaceNormal(s32 surface_mat, void *hit_pos, f32 offset) {
    Vec3f *pos = (Vec3f *)hit_pos;

    if (surface_mat != 0) {
        Vec3f origin;
        Vec3_Sub(pos, (OpaquePtr)(uintptr_t)(u32)(surface_mat), &origin);
        gBeam_SpawnTracer_Value_1 = origin.x;
        gBeam_SpawnTracer_Value_2 = origin.y;
        gBeam_SpawnTracer_Value_3 = origin.z;
    } else {
        gBeam_SpawnTracer_Value_1 = pos->x;
        gBeam_SpawnTracer_Value_2 = pos->y;
        gBeam_SpawnTracer_Value_3 = pos->z;
    }
    gBeam_SpawnTracer_Value_4 = offset;
    gBeam_SpawnTracer_Value_5 = offset * 0.5f;
}

void Decal_PlaceSurfaceMark(void *hit_obj, s32 unused_arg, s32 decal_type, s32 flags) {
    AiDecalModel *decal_model = Ai_AsDecalModel(hit_obj);

    gBeam_SpawnTracer_State = decal_model->bank_tag >> 20U;
    gBeam_SubdivideSegment_Value = (f32)(u32)decal_type;
    gDecal_PlaceSurfaceMark_State = flags;
    gBeam_SpawnTracer_Counter = 0;
    Ai_WriteDecalSurfaceWord((u32)decal_model->surface_alpha);
    Render_SubmitSkinnedMesh(Ai_AsVoidPtrSlot(hit_obj), unused_arg, NULL, NULL, 1);
}

void Decal_PlaceOrientedMark(void *hit_obj, void *room, s32 decal_type, f32 nx, f32 ny, f32 nz, s32 flags, s32 color) {
    AiDecalModel *decal_model = Ai_AsDecalModel(hit_obj);
    f32 rot_mat[9];
    s16 euler_s16[3];
    Vec3f normal_vec;

    normal_vec.x = nx;
    normal_vec.y = ny;
    normal_vec.z = nz;
    gBeam_SpawnTracer_State = decal_model->bank_tag >> 20U;
    gBeam_SubdivideSegment_Value = (f32)(u32)flags;
    gDecal_PlaceSurfaceMark_State = color;
    euler_s16[0] = (s16)(s32)nx;
    euler_s16[1] = (s16)(s32)ny;
    euler_s16[2] = (s16)(s32)nz;
    Ai_WriteDecalSurfaceWord((u32)decal_model->surface_alpha);
    Math_Matrix3x3FromEulerZYX(euler_s16, rot_mat);
    gBeam_SpawnTracer_Counter = 0;
    Render_SubmitSkinnedMesh(Ai_AsVoidPtrSlot(hit_obj), (s32)(uintptr_t)(room), (OpaquePtr)(uintptr_t)(u32)(decal_type), &normal_vec, 0);
}

void Decal_SpawnImpactEffect(void *hit_info, void *room, s32 decal_type) {
    AiImpactHitInfo *hit = Ai_AsImpactHitInfo(hit_info);
    AiCollisionTri *tri = hit->tri;
    AiImpactHitInfo *pair = hit->pair_info;
    AiRoomMeta *room_meta = tri->room_meta;

    Decal_ComputeSurfaceNormal(0, room, 0.5f);
    Particle_FreeByOwner((s32)(uintptr_t)(hit), (s32)(uintptr_t)(pair));
    hit->hit_flags_26 &= (u16)~0x1800U;
    pair->hit_flags_26 &= (u16)~0x1800U;
    Decal_PlaceSurfaceMark(room_meta, decal_type, 2, 0x10);
    Actor_SetTypeFlagInRoom(Ai_RoomAsActorSlotPtr(hit->room), 2, 0x20000, tri->pad_40);
    Actor_SetTypeFlagInRoom(Ai_RoomAsActorSlotPtr(pair->room), 2, 0x20000, tri->pad_40);
    Sfx_PlayBulletImpact(Ai_Vec3AsU16Pos(&Ai_AsActor(room)->pos));
}
