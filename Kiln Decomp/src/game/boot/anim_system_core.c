/* Modular unit boot/anim_system_core: Anim_BuildActorBoneMatrices, Anim_SetActorAnimProfile, Anim_ResetActorAnimProfile and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

AnimQuatLerpFn sAnimQuatLerpFn = NULL;
AnimEulerToMatrixFn sAnimEulerToMatrixFn = NULL;
AnimFixedEulerToQuatFn sAnimFixedEulerToQuatFn = NULL;
static void ModelRender_SubmitDlAtU32(ModelEntry *model, u32 *dl_cursor_slot);
static void Render_PushGfxCmdAtU32(u32 *cursor_slot, u32 w0, u32 w1);

void Boot_DmaReadSync(void *dst_ptr, s32 rom_addr, u32 size) {
    u8 *dst = dst_ptr;

    Dma_RomReadSync(dst, rom_addr, size);
}

void Anim_CopyPoseWords(void *dst_ptr, const void *src_ptr, u32 byte_count) {
    u32 *dst = dst_ptr;
    const u32 *src = src_ptr;

    TwineMemory_CopyWords(dst, src, byte_count);
}

void Anim_PlaySfxAtPos(s32 sfx_id, void *pos_ptr) {
    u16 *pos = pos_ptr;

    Sfx_PlayAtPosById(sfx_id, pos);
}

void Anim_PlayActorActionSfx(Actor *actor, void *pos_ptr) {
    Sfx_PlayActorActionSound(actor, (u16)(uintptr_t)pos_ptr);
}

s32 Anim_ForceStartActorClip(void *actor_ptr, s16 clip_id) {
    Actor *actor = actor_ptr;

    actor->anim->channel.current_clip_id = 0;
    return Anim_StartActorClip(actor, clip_id);
}

WeaponRegistrySlot *Anim_FindWeaponRegistrySlot(u8 char_id) {
    void *raw_table = &gCore_WeaponEntries;
    WeaponRegistrySlot *slots = raw_table;
    s32 i = 0;

    while (slots[i].slot_id != 0) {
        if (slots[i].char_id == char_id) {
            return &slots[i];
        }
        i++;
    }
    return &slots[i];
}

s32 Anim_ClampS32(s32 val, s32 min_val, s32 max_val) {
    if (val < min_val) {
        return min_val;
    }
    if (val > max_val) {
        return max_val;
    }
    return val;
}

s16 Anim_ClampS16(s16 val, s16 min_val, s16 max_val) {
    if (val < min_val) {
        return min_val;
    }
    if (val > max_val) {
        return max_val;
    }
    return val;
}

f32 Anim_ClampF32(f32 val, f32 min_val, f32 max_val) {
    if (val < min_val) {
        return min_val;
    }
    if (val > max_val) {
        return max_val;
    }
    return val;
}

void Render_PushGfxCmd(u32 w0, u32 w1) {
    GfxCmd *dl = (OpaquePtr)(uintptr_t)(u32)(gCamera_MainDlCmd);

    dl->w0 = w0;
    dl->w1 = w1;
    dl++;
    gCamera_MainDlCmd = (s32)(uintptr_t)(dl);
}

static void Render_PushGfxCmdAtU32(u32 *cursor_slot, u32 w0, u32 w1) {
    GfxCmd *dl = (OpaquePtr)(uintptr_t)(u32)(*cursor_slot);

    dl->w0 = w0;
    dl->w1 = w1;
    dl++;
    *cursor_slot = (u32)(uintptr_t)(dl);
}

void ModelRender_SubmitDlAtS32(ModelEntry *model, s32 *dl_cursor_slot) {
    if (model->display_list == 0) {
        ModelAsset_BuildDisplayList(model);
    }
    if (model->display_list != 0) {
        GfxCmd *dl = (OpaquePtr)(uintptr_t)(u32)(*dl_cursor_slot);

        if ((model->loaded_flag & 0x80) == 0) {
            model->loaded_flag = gModelRender_SubmitDlAtS32_Buffer[0];
        }
        dl->w0 = 0xDE000000U;
        dl->w1 = model->display_list;
        dl++;
        *dl_cursor_slot = (s32)(uintptr_t)(dl);
    }
}

static void ModelRender_SubmitDlAtU32(ModelEntry *model, u32 *dl_cursor_slot) {
    if (model->display_list == 0) {
        ModelAsset_BuildDisplayList(model);
    }
    if (model->display_list != 0) {
        if ((model->loaded_flag & 0x80) == 0) {
            model->loaded_flag = gModelRender_SubmitDlAtS32_Buffer[0];
        }
        Render_PushGfxCmdAtU32(dl_cursor_slot, 0xDE000000U, model->display_list);
    }
}

void Anim_BuildActorBoneMatrices(void *actor_ptr, void *camera_mtx, void *model_arg,
                                 s32 flags_arg, s32 unused_param, u8 draw_mode) {
    Actor *actor = actor_ptr;
    AnimActorState *anim = actor->anim;
    AnimChannelState *channel = &anim->channel;
    Mtx4f gbi_float_mtx;
    Mtx3x3Pos aim_rot_mtx;
    Mtx3x3Pos root_mtx;
    Mtx3x3Pos bone_matrices[40];
    Vec3s angle_vec;
    Vec3s bone_angles;
    Vec3f local_pos;
    Vec3f aim_fwd;
    Vec3f aim_out;
    Vec3f world_bone_pos;
    void *raw_skel_table = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *skel_descs = raw_skel_table;
    void *raw_frame_mtx_pool = (OpaquePtr)(uintptr_t)(u32)(gCamera_FrameContext);
    RenderFrameWorkArea *work = raw_frame_mtx_pool;
    s32 storage_mode;
    s32 use_keyframe_positions;
    s32 angle_word_offset;
    s32 quat_word_offset;
    s32 has_extra_bones;
    CharacterActionState *char_state;
    s32 *pose_words;
    Vec3f *pose_vec_base;
    Quat4f *pose_quat_base;
    SkeletonBone *bones;
    s32 bone_idx;
    void *raw_aim = &gAngle_Diff12Bit_Block_2;
    Vec3f *aim_init = raw_aim;

    (void)camera_mtx;
    (void)model_arg;
    (void)flags_arg;
    (void)unused_param;

    aim_out = *aim_init;

    if (channel->active_clip_id < 0) {
        return;
    }

    storage_mode = channel->flags & ANIM_FLAG_STORAGE_MASK;
    use_keyframe_positions = 0;
    switch ((AnimStorageMode)storage_mode) {
        default:
        case ANIM_STORAGE_PACKED_ROOT:
            angle_word_offset = 5;
            quat_word_offset = 0;
            break;
        case ANIM_STORAGE_QUAT_ROOT:
            angle_word_offset = 5;
            quat_word_offset = (s32)channel->bone_count + 5;
            break;
        case ANIM_STORAGE_PACKED_FULL:
            quat_word_offset = 0;
            use_keyframe_positions = 1;
            angle_word_offset = ((s32)channel->bone_count * 3) + 2;
            break;
        case ANIM_STORAGE_QUAT_FULL:
            use_keyframe_positions = 1;
            angle_word_offset = ((s32)channel->bone_count * 3) + 2;
            quat_word_offset = angle_word_offset + (s32)channel->bone_count;
            break;
    }

    has_extra_bones = (skel_descs[channel->skeleton_id].has_positions == 0) ? 1 : 0;
    char_state = NULL;
    if (actor->actor_type == 2 || actor->actor_type == 3) {
        char_state = actor->char_state;
    }

    pose_words = channel->pose_out->words;
    {
        void *raw_pose_words = pose_words;
        pose_vec_base = raw_pose_words;
        pose_quat_base = raw_pose_words;
    }

    angle_vec.x = (s16)(s32)actor->rot.x;
    angle_vec.y = (s16)(s32)actor->rot.y;
    angle_vec.z = (s16)(s32)actor->rot.z;
    sAnimEulerToMatrixFn(&angle_vec, &root_mtx);

    if (actor->scale != 1.0f) {
        s32 row;
        s32 col;
        for (row = 0; row < 3; row++) {
            for (col = 0; col < 3; col++) {
                root_mtx.m[row][col] *= actor->scale;
            }
        }
    }

    if (draw_mode != 0) {
        return;
    }

    gbi_float_mtx.m[0][3] = 0.0f;
    gbi_float_mtx.m[1][3] = 0.0f;
    gbi_float_mtx.m[2][3] = 0.0f;
    gbi_float_mtx.m[3][3] = 1.0f;

    bones = Anim_LoadSkeletonEntry(channel->skeleton_id);
    bone_idx = 0;
    while (bones[bone_idx].bone_idx >= 0) {
        SkeletonBone *bone = &bones[bone_idx];
        Mtx3x3Pos *bone_mtx = &bone_matrices[bone->bone_idx];
        s32 dl_pool_idx;
        u8 *mtx_pool_bytes = work->mtx_pool;

        if (quat_word_offset == 0) {
            u32 packed = (u32)pose_words[(angle_word_offset + bone_idx) - 2];
            bone_angles.x = (s16)((packed >> 22) * 4U);
            bone_angles.y = (s16)((packed >> 10) & 0xFFE);
            bone_angles.z = (s16)((packed << 1) & 0xFFE);
            sAnimEulerToMatrixFn(&bone_angles, bone_mtx);
        } else {
            Quat4f *quat_ptr = &pose_quat_base[(quat_word_offset - 2) / 4 + bone_idx];
            Quat4f quat_copy;

            (void)quat_ptr;
            {
                s32 *q_words = &pose_words[(quat_word_offset - 2) + (bone_idx * 4)];
                void *raw_q = q_words;
                Quat4f *q = raw_q;
                quat_copy = *q;
            }
            Quat_ToMatrix3x3(&quat_copy, bone_mtx);
        }

        if (channel->flags & ANIM_FLAG_HEAD_AIM_ACTIVE) {
            if (bone_idx == 0xE) {
                bone_angles.x = (s16)(channel->aim_yaw[0] - channel->aim_yaw[1]);
                bone_angles.z = (s16)(channel->aim_pitch[0] - channel->aim_pitch[1]);
                Math_Matrix3x3FromEulerXZ(&bone_angles, &aim_rot_mtx);
                Math_Matrix3x3MultiplyInPlace(&aim_rot_mtx, bone_mtx);
            } else if (bone_idx == 7) {
                bone_angles.y = (s16)(-channel->aim_yaw[1]);
                bone_angles.z = channel->aim_pitch[1];
                Math_Matrix3x3FromEulerYZ(&bone_angles, &aim_rot_mtx);
                Math_Matrix3x3MultiplyInPlace(&aim_rot_mtx, bone_mtx);
            }
        }

        if (char_state != NULL && gStageMenu_BootConfig != 0) {
            if (bone_idx == 7) {
                s16 yaw_limit = (s16)(s32)(char_state->head_yaw_ratio * 4096.0f);
                s16 pitch_limit = (s16)(s32)(char_state->head_pitch_ratio * 4096.0f);

                bone_angles.y = yaw_limit;
                bone_angles.z = pitch_limit;
                if (yaw_limit != 0 || pitch_limit != 0) {
                    bone_angles.y = Anim_ClampS16(bone_angles.y, -0xDC, 0xDC);
                    bone_angles.z = Anim_ClampS16(bone_angles.z, -0xDC, 0xDC);
                    Math_Matrix3x3FromEulerYZ(&bone_angles, &aim_rot_mtx);
                    Math_Matrix3x3MultiplyInPlace(&aim_rot_mtx, bone_mtx);
                }
            } else if (bone_idx == 0xB || bone_idx == 8) {
                if (char_state->turn_rate != 0) {
                    char_state->turn_rate -= 4;
                    if (char_state->turn_rate < 0) {
                        char_state->turn_rate = 0;
                    }
                    bone_angles.y = 0;
                    bone_angles.z = char_state->turn_rate;
                    Math_Matrix3x3FromEulerYZ(&bone_angles, &aim_rot_mtx);
                    Math_Matrix3x3MultiplyInPlace(&aim_rot_mtx, bone_mtx);
                }
            }
        }

        if (use_keyframe_positions == 0) {
            local_pos = bone->offset;
        } else {
            void *raw_vec = &pose_words[bone_idx * 3];
            Vec3f *v = raw_vec;
            local_pos = *v;
        }

        if (bone_idx == 0) {
            Mtx3x3Pos *parent_root = (actor->flags & ACTOR_FLAG_CUTSCENE_TRACK)
                                         ? Cutscene_GetTrackTransform(actor)
                                         : &root_mtx;
            bone_mtx->pos = local_pos;
            Math_Matrix3x3MultiplyInPlace(parent_root, bone_mtx);
        } else {
            Mtx3x3Pos *parent_mtx = &bone_matrices[bone->parent_idx];

            Math_Matrix3x3TransformVec3(parent_mtx, &local_pos, &bone_mtx->pos);
            bone_mtx->pos.x += parent_mtx->pos.x;
            bone_mtx->pos.y += parent_mtx->pos.y;
            bone_mtx->pos.z += parent_mtx->pos.z;
            Math_Matrix3x3MultiplyInPlace(parent_mtx, bone_mtx);
            if (has_extra_bones != 0 && bone_idx == 0xE) {
                aim_fwd.x = 0.0f;
                aim_fwd.y = 1.0f;
                aim_fwd.z = 0.0f;
                Math_Matrix3x3TransformVec3(bone_mtx, &aim_fwd, &aim_out);
                channel->facing_yaw = (s16)(s32)(Math_Atan2Fast(aim_out.x, aim_out.z) * 651.8986f);
                channel->facing_pitch = (s16)(s32)(Math_Atan2Fast(aim_out.x, Vec2_LengthApprox(aim_out.x, aim_out.z)) * 651.8986f);
            }
        }

        world_bone_pos.x = bone_mtx->pos.x + actor->pos.x;
        world_bone_pos.y = bone_mtx->pos.y + actor->pos.y;
        world_bone_pos.z = bone_mtx->pos.z + actor->pos.z;

        local_pos = bone->tip_offset;
        Math_Matrix3x3TransformVec3InPlace(bone_mtx, &local_pos);

        anim->bone_starts[bone_idx] = world_bone_pos;
        anim->bone_ends[bone_idx].x = world_bone_pos.x + local_pos.x;
        anim->bone_ends[bone_idx].y = world_bone_pos.y + local_pos.y;
        anim->bone_ends[bone_idx].z = world_bone_pos.z + local_pos.z;

        if (!(actor->flags & ACTOR_FLAG_HIDE_BONE_MODELS) && (u32)gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
            void *mtx_addr;
            ModelEntry *bone_model;
            u32 mtx_phys;

            gbi_float_mtx.m[0][0] = bone_mtx->m[0][0] * 0.015625f;
            gbi_float_mtx.m[1][0] = bone_mtx->m[0][1] * 0.015625f;
            gbi_float_mtx.m[2][0] = bone_mtx->m[0][2] * 0.015625f;
            gbi_float_mtx.m[0][1] = bone_mtx->m[1][0] * 0.015625f;
            gbi_float_mtx.m[1][1] = bone_mtx->m[1][1] * 0.015625f;
            gbi_float_mtx.m[2][1] = bone_mtx->m[1][2] * 0.015625f;
            gbi_float_mtx.m[0][2] = bone_mtx->m[2][0] * 0.015625f;
            gbi_float_mtx.m[1][2] = bone_mtx->m[2][1] * 0.015625f;
            gbi_float_mtx.m[2][2] = bone_mtx->m[2][2] * 0.015625f;
            gbi_float_mtx.m[3][0] = world_bone_pos.x * 64.0f;
            gbi_float_mtx.m[3][1] = world_bone_pos.y * 64.0f;
            gbi_float_mtx.m[3][2] = world_bone_pos.z * 64.0f;

            dl_pool_idx = gAngle_Diff12Bit_State_2 + 1;
            gAngle_Diff12Bit_State_2 = dl_pool_idx;
            mtx_addr = &mtx_pool_bytes[dl_pool_idx << 6];
            guMtxF2L(gbi_float_mtx.m, mtx_addr);
            mtx_phys = (u32)((uintptr_t)mtx_addr - 0x80000000U);

            Render_PushGfxCmd(0xDA380003U, mtx_phys);

            bone_model = channel->bone_models[bone_idx];
            if (bone_model != NULL) {
                ModelRender_SubmitDlAtS32(bone_model, &gCamera_MainDlCmd);

                if (bone_idx == 0xA && has_extra_bones != 0) {
                    ModelEntry *primary = channel->held_model_primary;
                    ModelEntry *secondary = channel->held_model_secondary;

                    if (primary != NULL) {
                        ModelRender_SubmitDlAtS32(primary, &gCamera_MainDlCmd);
                    }
                    if (secondary != NULL) {
                        Render_PushGfxCmdAtU32(&gCamera_OverlayPostDlCmd, 0xDA380003U, mtx_phys);
                        ModelRender_SubmitDlAtU32(secondary, &gCamera_OverlayPostDlCmd);
                        channel->held_model_secondary = NULL;
                    }
                }
            }
            if (bone_idx == 0x25) {
                ModelEntry *head_model = channel->head_model;

                if (head_model != NULL) {
                    channel->head_model = NULL;
                    Render_PushGfxCmdAtU32(&gCamera_OverlayPreDlCmd, 0xDA380003U, mtx_phys);
                    ModelRender_SubmitDlAtU32(head_model, &gCamera_OverlayPreDlCmd);
                }
            }
        }
        bone_idx++;
    }

    (void)pose_vec_base;
    (void)pose_quat_base;

    if (channel->flags & ANIM_FLAG_HEAD_AIM_ACTIVE) {
        if (!(channel->flags & ANIM_FLAG_HEAD_AIM_HOLD)) {
            Anim_UpdateActorBlendAndHeading(actor, NULL, 1, 0x15);
            Anim_UpdateActorBlendAndHeading(actor, NULL, 0, 0x53);
            if (channel->aim_yaw[0] == 0 && channel->aim_pitch[0] == 0 &&
                channel->aim_yaw[1] == 0 && channel->aim_pitch[1] == 0) {
                channel->flags &= ~ANIM_FLAG_HEAD_AIM_ACTIVE;
            }
        } else {
            channel->flags &= ~ANIM_FLAG_HEAD_AIM_HOLD;
        }
    }
}

void Anim_SetActorAnimProfile(void *actor_ptr, s8 profile_id) {
    Actor *actor = actor_ptr;
    void *raw_models = &gAnim_AdvanceActorPose_Block_7;
    AnimProfileModelField *models = raw_models;

    actor->anim->profile_id = profile_id;
    if (profile_id != 0) {
        actor->anim->channel.held_model_primary = (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry(
            models[profile_id].variant_id, models[profile_id].model_id));
        return;
    }
    actor->anim->channel.held_model_primary = NULL;
    actor->anim->channel.held_model_secondary = NULL;
}

void Anim_ResetActorAnimProfile(void *actor_ptr) {
    Actor *actor = actor_ptr;
    s8 saved_profile = actor->anim->profile_id;

    Anim_SetActorAnimProfile(actor, 0);
    actor->anim->profile_id = saved_profile;
}

void Anim_StartActorActionState(void *actor_ptr, s8 action_id) {
    Actor *actor = actor_ptr;
    CharacterActionState *char_state = actor->char_state;

    char_state->action_id = action_id;
    char_state->action_mode = ANIM_ACTION_BEGIN_BLEND_IN;
    char_state->action_timer = 0;
}

void Anim_TriggerActorSecondaryAction(void *actor_ptr, s8 action_id) {
    Actor *actor = actor_ptr;
    CharacterActionState *char_state = actor->char_state;

    char_state->queued_action_id = action_id;
    char_state->action_mode = ANIM_ACTION_BEGIN_BLEND_OUT;
}

void Anim_ResetActorActionFromProfile(void *actor_ptr) {
    Actor *actor = actor_ptr;
    CharacterActionState *char_state = actor->char_state;
    void *raw_durations = &gAnim_ResetActorActionFromProfile_Block;
    AnimProfileU8Field *durations = raw_durations;
    s8 profile = actor->anim->profile_id;

    Anim_StartActorActionState(actor, profile);
    char_state->action_timer = (s8)(durations[profile].val - 0x14);
}

void Anim_UpdateActorTurnRate(void *actor_ptr) {
    Actor *actor = actor_ptr;
    CharacterActionState *char_state = actor->char_state;
    void *raw_recoils = &gAnim_UpdateActorTurnRate_Block;
    AnimProfileF32Field *recoils = raw_recoils;
    s16 turn_rate;

    turn_rate = (s16)(s32)(recoils[actor->anim->profile_id].val * 2133.3335f);
    turn_rate = (s16)Math_AbsS32(turn_rate);
    if (turn_rate >= 0x101) {
        turn_rate = 0x100;
    }
    char_state->turn_rate = turn_rate;
}

void Anim_ClearBankCaches(void) {
    void *raw_clips = &gAnim_LoadClipEntry_Block_1;
    s16 *clip_ids = raw_clips;
    void *raw_skels = &gAnim_ClearBankCaches_Block_1;
    s16 *skel_ids = raw_skels;
    void *raw_masks = &gAnim_ClearBankCaches_Block_2;
    s32 *mask_ids = raw_masks;
    s32 i;

    gAnim_LoadClipEntry_State_1 = 0;
    gAnim_LoadClipEntry_State_2 = 0;
    for (i = 0; i < ANIM_CLIP_CACHE_SLOTS; i++) {
        clip_ids[i] = 0x7FFF;
    }

    gAnim_ClearBankCaches_State_1 = 0;
    gAnim_ClearBankCaches_State_2 = 0;
    for (i = 0; i < ANIM_SKELETON_CACHE_SLOTS; i++) {
        skel_ids[i] = 0x7FFF;
    }

    gAnim_ClearBankCaches_State_3 = 0;
    gAnim_ClearBankCaches_State_4 = 0;
    for (i = 0; i < ANIM_MASK_CACHE_SLOTS; i++) {
        mask_ids[i] = 0x7FFFFFFF;
    }
}

void *Anim_LoadClipEntry(s16 clip_id) {
    void *raw_ids = &gAnim_LoadClipEntry_Block_1;
    s16 *clip_ids = raw_ids;
    void *raw_entries = &gAnim_LoadClipEntry_Block_2;
    AnimClipHeader *entries = raw_entries;
    s16 start_slot = gAnim_LoadClipEntry_State_2;
    s16 slot = start_slot;

    while (clip_ids[slot] != clip_id) {
        slot--;
        if (slot < 0) {
            slot = ANIM_CLIP_CACHE_SLOTS - 1;
        }
        if (slot == start_slot) {
            s16 evict_slot = gAnim_LoadClipEntry_State_1 - 1;
            AnimClipHeader *dst;

            if (evict_slot < 0) {
                evict_slot = ANIM_CLIP_CACHE_SLOTS - 1;
            }
            dst = &entries[evict_slot];
            gAnim_LoadClipEntry_State_1 = evict_slot;
            Boot_DmaReadSync(dst, (s32)((clip_id << 5) + ROM_ANIM_DATA_BASE + ROM_CLIP_TABLE_OFFSET),
                             sizeof(AnimClipHeader));
            clip_ids[evict_slot] = clip_id;
            gAnim_LoadClipEntry_State_2 = evict_slot;
            return dst;
        }
    }

    gAnim_LoadClipEntry_State_2 = slot;
    return &entries[slot];
}

void *Anim_LoadSkeletonEntry(s16 skeleton_id) {
    void *raw_ids = &gAnim_ClearBankCaches_Block_1;
    s16 *skel_ids = raw_ids;
    void *raw_cache = &gAnim_LoadSkeletonEntry_Block;
    AnimSkeletonCache *cache = raw_cache;
    void *raw_descs = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *descs = raw_descs;
    s16 start_slot = gAnim_ClearBankCaches_State_2;
    s16 slot = start_slot;

    while (skel_ids[slot] != skeleton_id) {
        slot--;
        if (slot < 0) {
            slot = ANIM_SKELETON_CACHE_SLOTS - 1;
        }
        if (slot == start_slot) {
            s16 evict_slot = gAnim_ClearBankCaches_State_1 - 1;
            AnimSkeletonCache *dst;
            s32 bone_count;

            if (evict_slot < 0) {
                evict_slot = ANIM_SKELETON_CACHE_SLOTS - 1;
            }
            dst = &cache[evict_slot];
            bone_count = descs[skeleton_id].bone_count;
            gAnim_ClearBankCaches_State_1 = evict_slot;
            Boot_DmaReadSync(dst, (s32)(descs[skeleton_id].rom_offset + ROM_ANIM_DATA_BASE),
                             (u32)(bone_count << 5));
            dst->bones[bone_count].bone_idx = -1;
            skel_ids[evict_slot] = skeleton_id;
            gAnim_ClearBankCaches_State_2 = evict_slot;
            return dst;
        }
    }

    gAnim_ClearBankCaches_State_2 = slot;
    return &cache[slot];
}

void Anim_LookupBlendMask(s32 mask_id) {
    void *raw_masks = &gAnim_ClearBankCaches_Block_2;
    s32 *masks = raw_masks;
    s16 start_slot = gAnim_ClearBankCaches_State_4;
    s16 slot = start_slot;

    while (masks[slot] != mask_id) {
        slot--;
        if (slot < 0) {
            slot = ANIM_MASK_CACHE_SLOTS - 1;
        }
        if (slot == start_slot) {
            slot = gAnim_ClearBankCaches_State_3 - 1;
            if (slot < 0) {
                slot = ANIM_MASK_CACHE_SLOTS - 1;
            }
            gAnim_ClearBankCaches_State_3 = slot;
            masks[slot] = mask_id;
            break;
        }
    }
    gAnim_ClearBankCaches_State_4 = slot;
}

void Anim_InitSystem(void) {
    void *raw_descs = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *descs = raw_descs;
    s32 i = 0;

    gAnim_InitSystem_Flag = 0;
    Anim_ClearBankCaches();
    Anim_SelectInterpolatorMode(0);

    while (descs[i].rom_offset != 0) {
        descs[i].has_positions = (descs[i].bone_count != gAnim_InitSystem_State_1) ? 1 : 0;
        i++;
    }

    gAnim_InitSystem_State_2 = (s32)(uintptr_t)(Anim_MeasureClipBounds(0x1D0, 4, 0));
    gAnim_InitSystem_State_3 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x331, 4, 0));
    gAnim_InitSystem_State_4 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x245, 4, 0));
    gAnim_InitSystem_State_5 = (s32)(uintptr_t)(Anim_MeasureClipBounds(0x1D1, 4, 0));
    gAnim_InitSystem_State_6 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x248, 4, 0));
    gAnim_InitSystem_State_7 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x247, 4, 0));
    gAnim_InitSystem_State_8 = (s32)(uintptr_t)(Anim_MeasureClipBounds(0x1DC, 4, 0));
    gAnim_InitSystem_State_12 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x4D, 4, 0));
    gAnim_InitSystem_State_13 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x65, 1, 0));
    gAnim_InitSystem_State_14 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x6B, 1, 0));
    gAnim_InitSystem_State_9 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x1CE, 2, 0));
    gAnim_InitSystem_State_10 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x1D9, 4, 1));
    gAnim_InitSystem_State_11 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x1DB, 4, 1));
    gAnim_InitSystem_State_15 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x26E, 4, 0));
    gAnim_InitSystem_State_16 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0xB3, 4, 0));
    gAnim_InitSystem_State_17 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x91, 1, 0));
    gAnim_InitSystem_State_18 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x90, 1, 0));
    gAnim_InitSystem_State_19 = (s32)(uintptr_t)(Anim_MeasureClipBounds(0x94, 4, 0));
    gAnim_InitSystem_State_20 = (s32)(uintptr_t)(Anim_MeasureClipBounds(0xC0, 4, 0));
    gAnim_InitSystem_State_21 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x1CA, 7, 0));
    gAnim_InitSystem_State_22 = (u32)(uintptr_t)(Anim_MeasureClipBounds(0x1CB, 7, 0));
}

void Anim_SelectInterpolatorMode(s32 mode) {
    if (mode != 1) {
        sAnimQuatLerpFn = Quat_Nlerp;
        sAnimEulerToMatrixFn = Math_Matrix3x3FromEulerZYX;
        sAnimFixedEulerToQuatFn = Quat_FromFixedEuler;
    } else {
        sAnimQuatLerpFn = Quat_Slerp;
        sAnimEulerToMatrixFn = Math_Matrix3x3FromEulerTrig;
        sAnimFixedEulerToQuatFn = Quat_FromFixedEulerExact;
    }
    gAnim_SelectInterpolatorMode_State_1 = (u32)(uintptr_t)sAnimQuatLerpFn;
    gAnim_SelectInterpolatorMode_State_2 = (u32)(uintptr_t)sAnimEulerToMatrixFn;
    gAnim_SelectInterpolatorMode_State_3 = (u32)(uintptr_t)sAnimFixedEulerToQuatFn;
}

void Anim_FreeActorState(void *actor_ptr) {
    Actor *actor = actor_ptr;

    if (actor->anim != NULL) {
        Memory_FreeTagged(actor->anim, ANIM_POSE_ALLOC_TAG);
        actor->anim = NULL;
    }
}

s32 Anim_GetCharacterRigFlags(s32 character_id) {
    if ((u32)(character_id - 0x2B) < 0x5EU) {
        void *raw_ptrs = &gAnim_InitActorRig_Block_1;
        s16 **char_ptrs = raw_ptrs;
        s16 *entry = &gAnim_InitActorRig_Block_2;

        while (*char_ptrs != NULL) {
            s16 *cur_id = *char_ptrs;

            char_ptrs++;
            if (*cur_id == character_id) {
                s32 variant_count = 1;
                void *raw_entries = entry;
                AnimHeadSwapEntry *swaps = raw_entries;

                swaps++;
                while (swaps->bone_idx == 0xE) {
                    variant_count++;
                    swaps++;
                }
                return variant_count;
            }
            while (*entry >= 0) {
                entry += 3;
            }
            entry++;
        }
    }
    return 0;
}

void Anim_RemapClipBounds(s32 *clip_id, s32 *variant_id) {
    void *raw_headers = &gAnim_RemapClipBounds_Block_1;
    AnimRemapHeader *headers = raw_headers;
    void *raw_variants = &gAnim_RemapClipBounds_Block_2;
    AnimRemapVariant *variants = raw_variants;
    s32 i;
    s32 v_idx = 0;

    for (i = 0; i < 19; i++) {
        s16 remaining = headers[i].variant_count;

        while (remaining > 0) {
            if (*clip_id == headers[i].clip_id && *variant_id == variants[v_idx].from_variant) {
                s8 target = variants[v_idx].to_variant;

                *variant_id = target;
                if (target < 0) {
                    *clip_id = -1;
                }
                return;
            }
            v_idx++;
            remaining--;
        }
    }
}

s32 Anim_FindWeaponVariantData(s16 weapon_id, s8 character_class, s32 *out_flags) {
    void *raw_weapons = &gAnim_FindWeaponVariantData_Block_1;
    s16 **weapons = raw_weapons;
    void *raw_classes = &gAnim_FindWeaponVariantData_Block_2;
    s8 *classes = raw_classes;
    s32 found_weapon = 0;
    s32 class_idx = 0;
    s32 w_idx = 0;

    while (weapons[w_idx] != NULL) {
        s16 entry_weapon = *weapons[w_idx];

        if (weapon_id == entry_weapon) {
            found_weapon = 1;
        }

        while (classes[class_idx] >= 0) {
            if (weapon_id == entry_weapon && character_class == classes[class_idx]) {
                if (weapon_id == gAnim_FindWeaponVariantData_State_2) {
                    if (character_class == 2) {
                        *out_flags = 0;
                    }
                    if (character_class == 0x1E) {
                        *out_flags = 1;
                    }
                }
                if (weapon_id == gAnim_FindWeaponVariantData_State_1) {
                    if (character_class == 2) {
                        *out_flags = 0;
                    }
                    if (character_class == 0x16) {
                        *out_flags = 1;
                    }
                }
                return 1;
            }
            class_idx++;
        }
        class_idx++;
        w_idx++;
    }

    if (found_weapon == 0 && character_class < 0x25) {
        if (character_class == 2) {
            *out_flags = 0;
        }
        if (character_class == 0x14) {
            *out_flags = 1;
        }
        return 1;
    }

    return 0;
}

void Anim_ResolveCharacterClip(s32 *clip_id, s32 *variant_id, s8 character_class, void *actor_ptr) {
    Actor *actor = actor_ptr;
    s32 resolved_clip = *clip_id;
    s32 resolved_variant = *variant_id;
    s32 slot_flag = -1;
    Actor *parent_actor;

    if ((u32)(resolved_clip - 0x1DF) < 0x1CU) {
        if (gStageMenu_BootConfig != 0 && gHud_UpdatePlayerDisplay_Buffer[0] == 0) {
            resolved_clip = -1;
        } else if (Anim_FindWeaponVariantData((s16)resolved_clip, character_class, &slot_flag) != 0) {
            if (gAnim_InitSystem_Flag != 0 ||
                (gStageMenu_BootConfig != 0 && resolved_clip != 0x1EE && gHud_UpdatePlayerDisplay_Buffer[0] < 2U)) {
                resolved_clip = -1;
            }
            if (resolved_clip >= 0) {
                resolved_clip = gAnim_ResolveCharacterClip_State;
            }
        } else if (gAnim_InitSystem_Flag != 0) {
            s32 is_class_27 = (character_class == 0x27) ? 1 : 0;

            if (((resolved_clip == 0x1F8 || resolved_clip == 0x1EA) && is_class_27) ||
                (resolved_clip == 0x1E6 && character_class == 0x29) ||
                (resolved_clip == 0x1E7 && is_class_27) ||
                (resolved_clip == 0x1F0 && is_class_27) ||
                (resolved_clip == 0x1EB && is_class_27)) {
                resolved_clip = -1;
            }
        } else if (gStageMenu_BootConfig != 0 && gHud_UpdatePlayerDisplay_Buffer[0] < 3U) {
            Anim_RemapClipBounds(&resolved_clip, &resolved_variant);
        }

        parent_actor = actor->parent;
        if (parent_actor != NULL && resolved_clip >= 0 && parent_actor->actor_type == 2) {
            WeaponRegistrySlot *reg_slot = Anim_FindWeaponRegistrySlot(parent_actor->anim->channel.character_id);
            void *raw_clip_table = &gAnim_ResolveCharacterClip_Block_1;
            s16 *override_clips = raw_clip_table;
            void *raw_var_table = &gAnim_ResolveCharacterClip_Block_2;
            s8 *override_vars = raw_var_table;
            void *raw_alt_clips = &gAnim_ResolveCharacterClip_Block_3;
            s16 *alt_clips = raw_alt_clips;
            void *raw_class_pairs = &gAnim_ResolveCharacterClip_Block_4;
            AnimClassVariantPair *class_pairs = raw_class_pairs;

            WeaponRegistry_TouchActiveSlot();
            if (slot_flag >= 0 && (reg_slot->flags & 0x38)) {
                s32 idx = (s32)((reg_slot->flags >> 2) & 0xE) + slot_flag;

                resolved_clip = override_clips[idx];
                resolved_variant = override_vars[idx];
            }

            if (reg_slot->flags & 6) {
                s32 pair_idx = 0;

                while (class_pairs[pair_idx].class_id >= 0) {
                    if (class_pairs[pair_idx].class_id == character_class) {
                        resolved_clip = alt_clips[(reg_slot->flags & 6) >> 1];
                        resolved_variant = class_pairs[pair_idx].variant_id;
                        break;
                    }
                    pair_idx++;
                }
            }
        }
    }

    *clip_id = resolved_clip;
    *variant_id = resolved_variant;
}
