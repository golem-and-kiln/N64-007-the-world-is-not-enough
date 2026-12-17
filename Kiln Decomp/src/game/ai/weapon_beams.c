/* Modular unit ai/weapon_beams: Beam_SpawnTracer, Beam_SubdivideSegment, Beam_UpdateTracer. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void *Beam_SpawnTracer(f32 *start_pos, f32 *end_pos, f32 *color, void *owner, s32 beam_type) {
    AiBeamVertex v0 = *Ai_BeamF32AsVertex(start_pos);
    AiBeamVertex v1 = *Ai_BeamF32AsVertex(end_pos);
    AiBeamVertex v2 = *Ai_BeamF32AsVertex(color);
    AiBeamVertex centroid;
    AiActor *beam;

    gBeam_SpawnTracer_Counter += 1;
    beam = Ai_AsActor(Actor_AllocAndInsertHead(0x24, 0, 0));
    if (beam != NULL) {
        AiBeamData *beam_data = Ai_AsBeamData(beam->data);
        Vec3f cam_pos;
        f32 dist0;
        f32 dist1;
        f32 dist2;
        f32 min_dist;
        f32 inv_dist;
        s32 life_ticks;
        AiBeamRig *rig;

        beam->type = AI_ACTOR_KIND_BEAM_TRACER;
        Vec5_TriangleCentroid(&v0, &v1, &v2, &centroid);
        cam_pos.x = gBeam_SpawnTracer_Value_1;
        cam_pos.y = gBeam_SpawnTracer_Value_2;
        cam_pos.z = gBeam_SpawnTracer_Value_3;
        min_dist = Vec3_DistanceApproxAlt(&v0, &cam_pos);
        dist1 = Vec3_DistanceApproxAlt(&v1, &cam_pos);
        if (dist1 < min_dist) {
            min_dist = dist1;
        }
        dist2 = Vec3_DistanceApproxAlt(&v2, &cam_pos);
        if (dist2 < min_dist) {
            min_dist = dist2;
        }
        if (min_dist == 0.0f) {
            min_dist = 0.1f;
        }
        dist0 = min_dist;
        inv_dist = 1.0f / dist0;
        beam_data->velocity.x = (inv_dist * (centroid.pos.x - gBeam_SpawnTracer_Value_1)) + Random_FloatSigned(gBeam_SpawnTracer_Value_4, gBeam_SpawnTracer_Value_5);
        beam_data->velocity.y = (inv_dist * (centroid.pos.y - gBeam_SpawnTracer_Value_2)) + Random_FloatSigned(gBeam_SpawnTracer_Value_4, gBeam_SpawnTracer_Value_5);
        beam_data->velocity.z = (inv_dist * (centroid.pos.z - gBeam_SpawnTracer_Value_3)) + Random_FloatSigned(gBeam_SpawnTracer_Value_4, gBeam_SpawnTracer_Value_5);
        life_ticks = (s32)(dist0 * 8.0f);
        if (life_ticks >= 0x10) {
            life_ticks = 0xF;
        }
        beam_data->life_ticks = life_ticks;

        Vec3_SubDuplicate(&v0, &centroid, &v0);
        Vec3_SubDuplicate(&v1, &centroid, &v1);
        Vec3_SubDuplicate(&v2, &centroid, &v2);

        rig = Ai_AsBeamRig((OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x4C, 0x16)));
        beam->rig = Ai_AsActor(rig)->rig;
        if (rig != NULL) {
            AiBeamVertexBuildBuf *build_buf;
            void *tex_buf;
            void *dl_buf;
            s32 anim_table;

            *rig = *Ai_AsBeamRig(owner);
            rig->tri_count = 3;
            rig->pad_34 = 0;
            rig->prim_flags = 1;
            build_buf = (AiBeamVertexBuildBuf *)(OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x3C, 0x2D));
            if (build_buf == NULL) {
                Memory_FreeTagged(rig, 0x16);
                beam->flags |= 0x1U;
                return NULL;
            }
            Math_Vec3Scale(&v0.pos.x, 8.0f, &build_buf->verts[0]);
            Math_Vec3Scale(&v1.pos.x, 8.0f, &build_buf->verts[1]);
            Math_Vec3Scale(&v2.pos.x, 8.0f, &build_buf->verts[2]);

            build_buf->uv[0] = (s16)(s32)v0.u;
            build_buf->uv[1] = (s16)(s32)v0.v;
            build_buf->rgba[0] = (u8)(s32)v0.r;
            build_buf->rgba[1] = (u8)(s32)v0.g;
            build_buf->rgba[2] = (u8)(s32)v0.b;
            build_buf->rgba[3] = (u8)((s32)v0.a | 0x40);

            build_buf->uv[2] = (s16)(s32)v1.u;
            build_buf->uv[3] = (s16)(s32)v1.v;
            build_buf->rgba[4] = (u8)(s32)v1.r;
            build_buf->rgba[5] = (u8)(s32)v1.g;
            build_buf->rgba[6] = (u8)(s32)v1.b;
            build_buf->rgba[7] = (u8)((s32)v1.a | 0x40);

            build_buf->uv[4] = (s16)(s32)v2.u;
            build_buf->uv[5] = (s16)(s32)v2.v;
            build_buf->rgba[8] = (u8)(s32)v2.r;
            build_buf->rgba[9] = (u8)(s32)v2.g;
            build_buf->rgba[10] = (u8)(s32)v2.b;
            build_buf->rgba[11] = (u8)((s32)v2.a | 0x40);

            tex_buf = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x30, 0x2D));
            beam_data->tex_table_buf = tex_buf;
            if (tex_buf == NULL) {
                Memory_FreeTagged(rig, 0x2D);
                Memory_FreeTagged(build_buf, 0x2D);
                beam->flags |= 0x1U;
                return NULL;
            }
            dl_buf = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x100, 0x2D));
            beam_data->dl_buf = dl_buf;
            if (dl_buf == NULL) {
                Memory_FreeTagged(rig, 0x2D);
                Memory_FreeTagged(build_buf, 0x2D);
                Memory_FreeTagged(tex_buf, 0x2D);
                beam->flags |= 0x1U;
                return NULL;
            }
            Render_SetActiveTextureTable((s32)(uintptr_t)(beam_data->tex_table_buf), dl_buf);
            rig->dl_ptr = beam_data->dl_buf;
            anim_table = ModelAsset_GetAnimTable((s32)gBeam_SpawnTracer_State);
            Render_BuildMaterialDisplayList(Ai_GetDecalCmdStream(),
                                            Ai_GetBuildBufVertsU16(build_buf),
                                            Ai_GetBuildBufColorsU16(build_buf),
                                            Ai_GetBuildBufBaseU16(build_buf),
                                            3, 1.0f, anim_table,
                                            ModelAsset_GetBoneTable((s32)gBeam_SpawnTracer_State),
                                            1, NULL, NULL);
            Memory_FreeTagged(build_buf, 0x2D);

            beam->pos = centroid.pos;
            beam->prev_pos = beam->pos;
            Vec3_Zero(&beam->prev_rot);
            Vec3_Zero(&beam->rot);
            beam->team_or_slot = 3;
            beam->alpha_byte = 0xFFU;
            beam->lifecycle_state = AI_BEAM_UPDATE;
            beam->anim_time = 0.125f;
            beam->anim_rate = 5.0f;
            ListNode_InsertIntoRoomList(beam, Ai_S32ToVoidPtrPtr(beam_type));
            return beam;
        }
        beam->flags |= 0x1U;
        return NULL;
    }
    return beam;
}

void Beam_SubdivideSegment(f32 step, f32 *p0, f32 *p1, f32 *p2, void *out_verts, s32 depth) {
    AiBeamVertex *v0 = Ai_BeamF32AsVertex(p0);
    AiBeamVertex *v1 = Ai_BeamF32AsVertex(p1);
    AiBeamVertex *v2 = Ai_BeamF32AsVertex(p2);
    AiBeamVertex mid;
    AiBeamVertex edge_a;
    AiBeamVertex edge_b;
    AiBeamVertex edge_c;
    f32 next_step = step + 1.0f;
    f32 w0 = Random_Float(0.5f);
    f32 w1 = Random_Float(0.5f);
    f32 w2 = 1.0f - (w0 + w1);

    mid.pos.x = (v0->pos.x * w0) + (v1->pos.x * w1) + (v2->pos.x * w2);
    mid.pos.y = (v0->pos.y * w0) + (v1->pos.y * w1) + (v2->pos.y * w2);
    mid.pos.z = (v0->pos.z * w0) + (v1->pos.z * w1) + (v2->pos.z * w2);
    mid.u = (v0->u * w0) + (v1->u * w1) + (v2->u * w2);
    mid.v = (v0->v * w0) + (v1->v * w1) + (v2->v * w2);
    mid.r = (v0->r * w0) + (v1->r * w1) + (v2->r * w2);
    mid.g = (v0->g * w0) + (v1->g * w1) + (v2->g * w2);
    mid.b = (v0->b * w0) + (v1->b * w1) + (v2->b * w2);
    mid.a = (v0->a * w0) + (v1->a * w1) + (v2->a * w2);

    if (next_step < gBeam_SubdivideSegment_Value) {
        Vec3Pair_Midpoint(p0, p1, &edge_a);
        Vec3Pair_Midpoint(p1, p2, &edge_b);
        Vec3Pair_Midpoint(p2, p0, &edge_c);
        Beam_SubdivideSegment(next_step, p0, p1, &mid.pos.x, out_verts, depth);
        Beam_SubdivideSegment(next_step, p1, p2, &mid.pos.x, out_verts, depth);
        Beam_SubdivideSegment(next_step, p2, p0, &mid.pos.x, out_verts, depth);
        return;
    }

    if (Beam_SpawnTracer(p0, p1, &mid.pos.x, out_verts, depth) != NULL &&
        Beam_SpawnTracer(p1, p2, &mid.pos.x, out_verts, depth) != NULL) {
        Beam_SpawnTracer(p2, p0, &mid.pos.x, out_verts, depth);
    }
}

void Beam_UpdateTracer(void *beam_entity) {
    AiActor *beam = Ai_AsActor(beam_entity);
    AiBeamData *beam_data = Ai_AsBeamData(beam->data);
    AiRoomNode *room = beam->room;

    if (beam_data->life_ticks > 0) {
        beam_data->life_ticks -= 1;
    }
    if (beam_data->life_ticks == 0) {
        switch ((AiBeamState)beam->lifecycle_state) {
        case AI_BEAM_UPDATE: {
            Vec3f step_delta;
            u32 sfx_roll;

            step_delta.x = beam_data->velocity.x * 0.033333335f;
            step_delta.y = beam_data->velocity.y * 0.033333335f;
            step_delta.z = beam_data->velocity.z * 0.033333335f;
            Vec3_Add(&step_delta, &beam->pos, &beam->pos);
            Vec3_Add(&beam_data->velocity, &beam->rot, &beam->rot);
            beam_data->velocity.y -= 0.32666668f;
            if (beam->pos.y < room->meta->water_height) {
                ListNode_Unlink(beam);
                sfx_roll = TwineRandom_Range(0x20U);
                if (sfx_roll < 4U) {
                    Sfx_PlayBulletRicochet(Ai_Vec3AsU16Pos(&beam->pos));
                } else if (sfx_roll == 4U) {
                    Sfx_PlayBulletImpact(Ai_Vec3AsU16Pos(&beam->pos));
                }
                beam->lifecycle_state = AI_BEAM_DONE;
            }
            break;
        }
        case AI_BEAM_FREE:
            Memory_FreeTagged(beam_data->dl_buf, 0x2D);
            Memory_FreeTagged(beam_data->tex_table_buf, 0x2D);
            Memory_FreeTagged(beam->rig, 0x16);
            beam->flags |= 0x1U;
            break;
        default:
            beam->lifecycle_state += 1;
            beam->model_flags &= ~1U;
            break;
        }
    }
}
