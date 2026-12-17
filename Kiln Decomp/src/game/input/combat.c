/* Modular unit input/combat: Combat_TraceSurfaceImpact, Combat_ProcessActorHitReaction. */

#include "game_api.h"
#include "input/controller_and_save.h"

void *Combat_TraceSurfaceImpact(void *origin, u8 *dir, u8 *out_hit, u8 *out_normal) {
    InputCombatActor *actor = origin;
    InputRoomNode *cur_room = actor->room;
    InputLightSource *best_lights[2];
    f32 best_dists[2];
    Vec3f closest_pt;
    Vec3f light_dir;
    const u8 *slot_flags = Input_GetEntitySlotFlags();
    u32 idx;
    u32 sum_r;
    u32 sum_g;
    u32 sum_b;
    u32 ambient_min;
    InputRoomPortal *portal;

    if (cur_room == NULL) {
        return NULL;
    }
    portal = cur_room->meta->portals;
    for (idx = 0; idx < 2U; idx++) {
        best_lights[idx] = NULL;
        best_dists[idx] = 65536.0f;
    }
    while (cur_room != NULL) {
        InputLightSource *light = cur_room->meta->lights;

        while (light != NULL) {
            u8 flag_idx = light->flag_index;

            if (flag_idx == 0 || slot_flags[flag_idx] != 0) {
                f32 dist;

                Vec3_PointToSegmentDistanceSq(&closest_pt, &light->pos_a, &light->pos_b, &actor->pos);
                dist = Vec3_DistanceApprox(&actor->pos, &closest_pt);
                for (idx = 0; idx < 2U; idx++) {
                    if (dist > 0.0f && dist < best_dists[idx]) {
                        if (idx == 0) {
                            best_lights[1] = best_lights[0];
                            best_dists[1] = best_dists[0];
                        }
                        best_lights[idx] = light;
                        best_dists[idx] = dist;
                        break;
                    }
                }
            }
            light = light->next;
        }
        cur_room = NULL;
        if (portal != NULL) {
            cur_room = portal->target_room;
            portal = portal->next;
        }
    }
    sum_r = 0;
    sum_g = 0;
    sum_b = 0;
    for (idx = 0; idx < 2U; idx++) {
        InputLightSource *light = best_lights[idx];

        if (light != NULL) {
            f32 dot;

            light_dir.x = actor->pos.x - light->pos_a.x;
            light_dir.y = actor->pos.y - light->pos_a.y;
            light_dir.z = actor->pos.z - light->pos_a.z;
            Vec3_NormalizeApprox(&light_dir, &light_dir);
            dot = (light_dir.x * light->dir.x) + (light_dir.y * light->dir.y) + (light_dir.z * light->dir.z);
            if (dot > 0.0f) {
                u32 scale_u;

                if (dot >= 2.1474836e9f) {
                    scale_u = (u32)((s32)(dot - 2.1474836e9f) | (s32)0x80000000U);
                } else {
                    scale_u = (u32)(s32)dot;
                }
                scale_u &= 0xFFFFU;
                sum_r += (scale_u * light->color_r) >> 8;
                sum_g += (scale_u * light->color_g) >> 8;
                sum_b += (scale_u * light->color_b) >> 8;
                if (sum_r >= 0x100U) {
                    sum_r = 0xFFU;
                }
                if (sum_g >= 0x100U) {
                    sum_g = 0xFFU;
                }
                if (sum_b >= 0x100U) {
                    sum_b = 0xFFU;
                }
            }
        }
    }
    ambient_min = gCombat_TraceSurfaceImpact_Ptr;
    if (sum_r < ambient_min) {
        sum_r = ambient_min;
    }
    if (sum_g < ambient_min) {
        sum_g = ambient_min;
    }
    if (sum_b < ambient_min) {
        sum_b = ambient_min;
    }
    if (sum_r >= 0x100U) {
        sum_r = 0xFFU;
    }
    if (sum_g >= 0x100U) {
        sum_g = 0xFFU;
    }
    if (sum_b >= 0x100U) {
        sum_b = 0xFFU;
    }
    *dir = (u8)sum_r;
    *out_hit = (u8)sum_g;
    *out_normal = (u8)sum_b;
    return best_lights[0];
}

void Combat_ProcessActorHitReaction(void *actor, void *hit_info) {
    InputCombatActor *combat_actor = actor;
    InputHitDetail *detail = combat_actor->hit_detail;
    Vec3f *hit_pos = hit_info;
    const s16 *disabled_flags = Input_GetDisabledHitSegmentFlags();
    const InputHitPropEntry *prop_table = Input_GetHitPropTable();
    Vec3f pts[50];
    s8 point_count;
    f32 base_y;
    f32 cos_a;
    f32 sin_a;
    s32 i;

    if (disabled_flags[detail->disabled_index * 4] != 0) {
        return;
    }
    point_count = detail->point_count;
    if (((combat_actor->room->room_flags >> 2) & 0x200U) == 0U) {
        if (gRender_DrawFrameScene_Flag_2 != 0xE) {
            InputGfxCmd *cmd = Input_GetDisplayListCursor();

            gRender_DrawFrameScene_Flag_2 = 0xE;
            Input_SetDisplayListCursor(cmd + 1);
            cmd->words[0] = 0xDE000000U;
            cmd->words[1] = (u32)(uintptr_t)&gCombat_ProcessActorHitReaction_Block;
        }
        base_y = detail->base_y;
    } else {
        if (gRender_DrawFrameScene_Flag_2 != 0xF) {
            InputGfxCmd *cmd = Input_GetDisplayListCursor();

            gRender_DrawFrameScene_Flag_2 = 0xF;
            Input_SetDisplayListCursor(cmd + 1);
            cmd->words[0] = 0xDE000000U;
            cmd->words[1] = (u32)(uintptr_t)&gModelRender_SubmitGbiState_Block_7;
        }
        base_y = detail->base_y + 0.01f;
    }
    if (gRender_DrawFrameScene_State_2 != 7) {
        InputGfxCmd *cmd = Input_GetDisplayListCursor();

        gRender_DrawFrameScene_State_2 = 7;
        Input_SetDisplayListCursor(cmd + 1);
        cmd->words[0] = 0xFCFF97FFU;
        cmd->words[1] = 0xFFFDFE38U;
    }
    if (hit_pos != NULL) {
        f32 angle = Math_Atan2Fast(combat_actor->pos.x - hit_pos->x, combat_actor->pos.z - hit_pos->z);

        cos_a = Math_CosRadians(angle);
        sin_a = Math_SinRadians(angle);
    } else {
        cos_a = 1.0f;
        sin_a = 0.0f;
    }
    for (i = 0; i < point_count; i++) {
        f32 rel_height = (detail->segments[i].height_y - kConstFloat_Boot_E4D8) - detail->base_y;

        pts[i].y = base_y;
        pts[i].x = detail->segments[i].x + (cos_a * rel_height);
        pts[i].z = detail->segments[i].z + (sin_a * rel_height);
    }
    for (i = 1; i < point_count; i++) {
        if (prop_table[i].start_index != -1) {
            Vec3f *cur_pt = &pts[i];
            Vec3f *start_pt = &pts[prop_table[i].start_index];
            f32 dx = start_pt->x - cur_pt->x;
            f32 dz = start_pt->z - cur_pt->z;
            InputModelAssetEntry *model_entry = (OpaquePtr)(uintptr_t)(u32)(ModelAsset_FindEntry(prop_table[i].model_id, 0x2A));
            f32 seg_len = Vec2_LengthApprox(dx, dz);
            f32 yaw = Math_Atan2Fast(dx, dz);

            if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
                InputLevelBufferRoot *lvl_root = Input_GetLevelBufferRoot();
                f32 (*mtx)[4] = Input_GetScratchMatrix();
                InputGfxCmd *cmd;

                gAngle_Diff12Bit_State_2++;
                gModelRender_DrawActor_State_13 = lvl_root->mtx_pool_base + (s32)(gAngle_Diff12Bit_State_2 << 6);
                Matrix_SetRotationYTranslateF(&mtx[0][0], cur_pt->x * 64.0f, cur_pt->y * 64.0f, cur_pt->z * 64.0f, Input_F32ToPtrBits(yaw));
                mtx[0][0] *= seg_len;
                mtx[1][0] *= seg_len;
                mtx[2][0] *= seg_len;
                mtx[0][2] *= seg_len;
                mtx[1][2] *= seg_len;
                mtx[2][2] *= seg_len;
                guMtxF2L(mtx, (OpaquePtr)(uintptr_t)(u32)(gModelRender_DrawActor_State_13));
                cmd = Input_GetDisplayListCursor();
                cmd->words[0] = 0xDA380003U;
                cmd->words[1] = (u32)(gModelRender_DrawActor_State_13 - (s32)0x80000000U);
                cmd[1].words[0] = 0xFA000000U;
                cmd[1].words[1] = (u32)(((combat_actor->alpha_level * 2) / 3) & 0xFF);
                Input_SetDisplayListCursor(cmd + 2);
                if (model_entry->dl_ptr != 0 || (ModelAsset_BuildDisplayList(model_entry), model_entry->dl_ptr != 0)) {
                    if ((model_entry->render_flags & 0x80U) == 0U) {
                        model_entry->render_flags = gModelRender_SubmitDlAtS32_Buffer[0];
                    }
                    cmd = Input_GetDisplayListCursor();
                    cmd->words[0] = 0xDE000000U;
                    cmd->words[1] = (u32)model_entry->dl_ptr;
                    Input_SetDisplayListCursor(cmd + 1);
                }
            }
        }
    }
}
