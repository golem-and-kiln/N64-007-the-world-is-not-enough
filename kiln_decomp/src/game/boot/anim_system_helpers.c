/* Modular unit boot/anim_system_helpers: Anim_UpdateActorKeyframe, Anim_ResetKeyframeVelocity, Anim_GetClipPlaybackSpeed and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

void Anim_UpdateActorKeyframe(void *actor_ptr) {
    Actor *actor = actor_ptr;
    AnimActorState *anim = actor->anim;
    AnimChannelState *channel = &anim->channel;
    AnimClipBoundsTable *table = channel->keyframe_table;
    f32 dist = channel->keyframe_dist;
    f32 total_dist = table->total_distance;
    s32 seg_count;
    s32 seg_idx;
    s32 next_idx;
    f32 seg_span;
    f32 seg_offset;
    f32 frac;

    while (total_dist <= dist) {
        dist -= total_dist;
    }
    while (dist < 0.0f) {
        dist += table->total_distance;
    }

    seg_count = table->segment_count;
    seg_idx = (s32)((dist * (f32)seg_count) / table->total_distance);
    if (!(dist < table->cumulative_dist[seg_idx])) {
        seg_idx++;
        while (table->cumulative_dist[seg_idx] <= dist) {
            seg_idx++;
        }
        next_idx = seg_idx + 1;
    } else {
        while (seg_idx != 0 && dist < table->cumulative_dist[seg_idx - 1]) {
            seg_idx--;
        }
        next_idx = seg_idx + 1;
    }

    if (next_idx >= seg_count) {
        next_idx = 0;
    }

    seg_span = table->cumulative_dist[seg_idx];
    seg_offset = dist;
    if (seg_idx > 0) {
        f32 prev_cum = table->cumulative_dist[seg_idx - 1];
        seg_offset = dist - prev_cum;
        seg_span -= prev_cum;
    }

    frac = seg_offset / seg_span;
    if (!(channel->flags & ANIM_FLAG_KEYFRAME_MODE)) {
        gAnim_AdvanceActorPose_Value = frac;
        Anim_BlendToTargetFrame(actor, channel->active_clip_id, (s16)seg_idx, (u16)next_idx);
        channel->keyframe_dist = dist;
        return;
    }

    Anim_InterpolateTwoFrames(&channel->pose_b->header, (u32)channel->active_clip_id, (u16)seg_idx,
                              (u16)next_idx, frac, (u32)(channel->flags & ANIM_FLAG_LOOPING));
    channel->keyframe_dist = dist;
}

void Anim_ResetKeyframeVelocity(void *actor_ptr) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;
    s16 frame_idx = channel->current_frame;
    AnimClipBoundsTable *table = channel->keyframe_table;
    f32 dist;

    if (frame_idx == 0) {
        dist = 0.0f;
    } else if (frame_idx == 1) {
        dist = table->delta_y;
    } else {
        dist = table->cumulative_dist[frame_idx - 2];
    }
    channel->keyframe_dist = dist;
}

f32 Anim_GetClipPlaybackSpeed(void *actor_ptr, s32 frame_idx, s32 clip_id) {
    Actor *actor = actor_ptr;
    s32 is_female = actor->anim->channel.flags & ANIM_FLAG_FEMALE_RIG;
    AnimClipBoundsTable *table = NULL;

    if (clip_id == 0x165) {
        table = (OpaquePtr)(uintptr_t)(u32)((is_female != 0) ? gAnim_InitSystem_State_20 : gAnim_InitSystem_State_5);
    } else if (clip_id == 0x15F) {
        table = (OpaquePtr)(uintptr_t)(u32)((is_female != 0) ? gAnim_InitSystem_State_19 : gAnim_InitSystem_State_2);
    } else if (clip_id == 0x16B) {
        table = (OpaquePtr)(uintptr_t)(u32)(gAnim_InitSystem_State_8);
    }

    if (table == NULL || frame_idx == 0) {
        return 0.0f;
    }
    if (frame_idx == 1) {
        return table->delta_y;
    }
    return table->cumulative_dist[frame_idx - 2];
}

void Anim_DecodeClipFrame(s32 *out_pose, u32 clip_id, u16 frame_idx, u32 loop_flag) {
    void *raw_out = out_pose;
    AnimPoseBuffer *pose = raw_out;
    void *raw_skel_descs = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *skel_descs = raw_skel_descs;
    u32 safe_clip = (clip_id < (u32)ANIM_MAX_CLIP_COUNT) ? clip_id : (u32)ANIM_DEFAULT_CLIP_ID;
    AnimClipHeader *hdr = Anim_LoadClipEntry((s16)safe_clip);
    u16 skel_flags = hdr->skeleton_and_flags;
    s16 bone_count = skel_descs[skel_flags & 0x7FFF].bone_count;
    s32 full_positions = skel_flags & 0x8000;
    u32 header_val = (u32)bone_count << 16;
    s32 pos_vec_words;
    s32 pos_vec_count;
    s32 total_words;
    s32 packed_pos_bytes;
    u16 clamped_frame;
    s32 frame_stride_halfwords;
    void *raw_payload = pose->words;
    Vec3f *out_vecs = raw_payload;
    u8 *payload_bytes = raw_payload;
    s32 i;

    if (full_positions != 0) {
        pos_vec_words = bone_count * 3;
        header_val |= (loop_flag != 0) ? 3U : 2U;
        pos_vec_count = bone_count;
    } else {
        pos_vec_words = 3;
        header_val |= (loop_flag != 0) ? 1U : 0U;
        pos_vec_count = 1;
    }

    pose->header = header_val;
    total_words = pos_vec_words + bone_count;
    packed_pos_bytes = pos_vec_count * 6;
    clamped_frame = (frame_idx < hdr->frame_count) ? frame_idx : 0U;
    frame_stride_halfwords = (pos_vec_count * 3) + (bone_count * 2);

    Dma_RomReadSync(raw_payload,
                    (u32)((hdr->data_rom_offset + (u32)(frame_stride_halfwords * clamped_frame * 2)) -
                          (u32)packed_pos_bytes) +
                        ROM_ANIM_DATA_BASE,
                    total_words * 4);

    if (pos_vec_count > 0) {
        void *raw_packed = &payload_bytes[packed_pos_bytes];
        AnimPackedHalfwordVec3 *packed_vecs = raw_packed;

        for (i = 0; i < pos_vec_count; i++) {
            out_vecs[i].x = ((f32)packed_vecs[i].x * hdr->pos_scale.x) + hdr->pos_bias.x;
            out_vecs[i].y = ((f32)packed_vecs[i].y * hdr->pos_scale.y) + hdr->pos_bias.y;
            out_vecs[i].z = ((f32)packed_vecs[i].z * hdr->pos_scale.z) + hdr->pos_bias.z;
        }
    }

    if (loop_flag != 0) {
        s32 q_word = total_words;
        for (i = 0; i < bone_count; i++) {
            u32 packed_rot = (u32)pose->words[pos_vec_words + i];
            Vec3f euler;
            void *raw_quat = &pose->words[q_word];
            Quat4f *quat_out = raw_quat;

            euler.x = (f32)((packed_rot >> 22) * 4U);
            euler.y = (f32)((packed_rot >> 10) & 0xFFE);
            euler.z = (f32)((packed_rot << 1) & 0xFFE);
            sAnimFixedEulerToQuatFn(&euler, quat_out);
            q_word += 4;
        }
    }
}

void Anim_ComputeSkeletonBounds(s16 *bone_hierarchy, s32 *pose_data, f32 *out_bounds, s32 count) {
    void *raw_bones = bone_hierarchy;
    SkeletonBone *bones = raw_bones;
    void *raw_pose = pose_data;
    AnimPoseBuffer *pose = raw_pose;
    void *raw_root = pose->words;
    Vec3f *root_pos = raw_root;
    void *raw_out = out_bounds;
    Vec3f *out_pts = raw_out;
    Mtx3x3Pos bone_matrices[40];
    Vec3s angle_vec;
    Vec3f local_pos;
    s32 i = 0;

    while (bones[i].bone_idx >= 0) {
        SkeletonBone *bone = &bones[i];
        Mtx3x3Pos *bone_mtx = &bone_matrices[bone->bone_idx];
        u32 packed = (u32)pose->words[i + 3];

        angle_vec.x = (s16)((packed >> 22) * 4U);
        angle_vec.y = (s16)((packed >> 10) & 0xFFE);
        angle_vec.z = (s16)((packed << 1) & 0xFFE);
        sAnimEulerToMatrixFn(&angle_vec, bone_mtx);

        if (i == 0) {
            if (count == 0) {
                bone_mtx->pos.x = 0.0f;
                bone_mtx->pos.y = 0.0f;
                bone_mtx->pos.z = 0.0f;
            } else {
                bone_mtx->pos = *root_pos;
            }
        } else {
            Mtx3x3Pos *parent_mtx = &bone_matrices[bone->parent_idx];

            local_pos = bone->offset;
            Math_Matrix3x3TransformVec3(parent_mtx, &local_pos, &bone_mtx->pos);
            bone_mtx->pos.x += parent_mtx->pos.x;
            bone_mtx->pos.y += parent_mtx->pos.y;
            bone_mtx->pos.z += parent_mtx->pos.z;
            Math_Matrix3x3MultiplyInPlace(parent_mtx, bone_mtx);
        }

        out_pts[i] = bone_mtx->pos;
        i++;
    }
}

void Anim_EvalClipFrameBounds(u32 clip_id, u16 frame_idx, f32 *out_bounds, s32 count) {
    AnimPoseBuffer pose;

    Anim_DecodeClipFrame(&pose.header, clip_id, frame_idx, 0U);
    Anim_ComputeSkeletonBounds(Anim_LoadSkeletonEntry(0x11), &pose.header, out_bounds, count);
}

void Anim_GetClipTranslationDelta(u32 clip_id, void *out_delta_ptr) {
    Vec3f *out_delta = out_delta_ptr;
    Vec3f end_bounds[40];
    Vec3f start_bounds[40];
    AnimClipHeader *hdr = Anim_LoadClipEntry((s16)clip_id);

    Anim_EvalClipFrameBounds(clip_id, (u16)(hdr->frame_count - 1U), &end_bounds[0].x, 1);
    Anim_EvalClipFrameBounds(clip_id, 0U, &start_bounds[0].x, 1);
    out_delta->x = end_bounds[0].x - start_bounds[0].x;
    out_delta->y = end_bounds[0].y - start_bounds[0].y;
    out_delta->z = end_bounds[0].z - start_bounds[0].z;
}

void Anim_BlendActorTwoClips(void *actor_ptr, u32 clip_a, u32 clip_b, f32 blend_t, f32 weight) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;
    u32 loop_flag = (u32)(channel->flags & ANIM_FLAG_LOOPING);

    channel->blend_factor = weight;
    Anim_InterpolateClipByPhase(&channel->pose_a->header, clip_a, blend_t, loop_flag);
    Anim_InterpolateClipByPhase(&channel->pose_b->header, clip_b, blend_t, loop_flag);
}

void Anim_InterpolateClipByPhase(s32 *out_pose, u32 clip_id, f32 phase, u32 loop_flag) {
    AnimPoseBuffer pose_a;
    AnimPoseBuffer pose_b;
    AnimClipHeader *hdr = Anim_LoadClipEntry((s16)clip_id);
    s32 max_frame = (s32)hdr->frame_count - 1;
    f32 scaled = (f32)max_frame * phase;
    s32 frame_a = (s32)scaled;
    s32 frame_b = frame_a + 1;

    if (max_frame < frame_b) {
        frame_b = max_frame;
    }

    Anim_DecodeClipFrame(&pose_a.header, clip_id, (u16)frame_a, loop_flag);
    Anim_DecodeClipFrame(&pose_b.header, clip_id, (u16)frame_b, loop_flag);
    Anim_LerpPoseChannels(out_pose, &pose_a.header, &pose_b.header, scaled - (f32)frame_a);
}

void Anim_InterpolateTwoFrames(s32 *out_pose, u32 clip_id, u16 frame_a, u16 frame_b, f32 blend_t, u32 loop_flag) {
    AnimPoseBuffer pose_a;
    AnimPoseBuffer pose_b;

    Anim_DecodeClipFrame(&pose_a.header, clip_id, frame_a, loop_flag);
    Anim_DecodeClipFrame(&pose_b.header, clip_id, frame_b, loop_flag);
    Anim_LerpPoseChannels(out_pose, &pose_a.header, &pose_b.header, blend_t);
}

void Anim_LerpPoseChannels(s32 *out_pose_raw, s32 *pose_a_raw, s32 *pose_b_raw, f32 blend_t) {
    void *raw_out = out_pose_raw;
    void *raw_a = pose_a_raw;
    void *raw_b = pose_b_raw;
    AnimPoseBuffer *out_pose = raw_out;
    AnimPoseBuffer *pose_a = raw_a;
    AnimPoseBuffer *pose_b = raw_b;
    u32 header = pose_a->header;
    s32 bone_count = (s32)(header >> 16);
    s32 pos_word_count = (header & 2U) ? (bone_count * 3) : 3;
    s32 quat_start_word = pos_word_count + bone_count;
    void *raw_va = pose_a->words;
    void *raw_vb = pose_b->words;
    void *raw_vout = out_pose->words;
    Vec3f *va = raw_va;
    Vec3f *vb = raw_vb;
    Vec3f *vout = raw_vout;
    s32 vec_count = pos_word_count / 3;
    s32 i;

    out_pose->header = header;
    for (i = 0; i < vec_count; i++) {
        vout[i].x = ((vb[i].x - va[i].x) * blend_t) + va[i].x;
        vout[i].y = ((vb[i].y - va[i].y) * blend_t) + va[i].y;
        vout[i].z = ((vb[i].z - va[i].z) * blend_t) + va[i].z;
    }

    for (i = 0; i < bone_count; i++) {
        u32 pa = (u32)pose_a->words[pos_word_count + i];
        u32 pb = (u32)pose_b->words[pos_word_count + i];
        s32 ax = (s32)((pa >> 22) * 4U);
        s32 ay = (s32)((pa >> 10) & 0xFFE);
        s32 az = (s32)((pa << 1) & 0xFFE);
        s32 bx = (s32)((pb >> 22) * 4U);
        s32 by = (s32)((pb >> 10) & 0xFFE);
        s32 bz = (s32)((pb << 1) & 0xFFE);
        s32 rx = ax + (s32)((f32)Angle_Diff12Bit(ax, bx) * blend_t);
        s32 ry = ay + (s32)((f32)Angle_Diff12Bit(ay, by) * blend_t);
        s32 rz = az + (s32)((f32)Angle_Diff12Bit(az, bz) * blend_t);

        out_pose->words[pos_word_count + i] = ((rx >> 2) << 22) | ((ry & 0xFFE) << 10) | ((rz & 0xFFE) >> 1);
    }

    if (header & 1U) {
        for (i = 0; i < bone_count; i++) {
            s32 q_off = quat_start_word + (i * 4);
            void *raw_qa = &pose_a->words[q_off];
            void *raw_qb = &pose_b->words[q_off];
            void *raw_qout = &out_pose->words[q_off];
            Quat4f *qa = raw_qa;
            Quat4f *qb = raw_qb;
            Quat4f *qout = raw_qout;

            sAnimQuatLerpFn(blend_t, qa, qb, qout);
        }
    }
}

void Anim_ClearBlendOverride(void *actor_ptr) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;

    if (channel->flags & ANIM_FLAG_POSE_SYNCED) {
        void *raw_a = channel->pose_a->words;
        void *raw_b = channel->pose_b->words;
        Vec3f *root_a = raw_a;
        Vec3f *root_b = raw_b;

        channel->flags &= ~ANIM_FLAG_POSE_SYNCED;
        channel->blend_root_delta.x = root_a->x - root_b->x;
        channel->blend_root_delta.y = root_a->y - root_b->y;
        channel->blend_root_delta.z = root_a->z - root_b->z;
        *root_a = *root_b;
        channel->flags |= ANIM_FLAG_ROOT_VEL_RESET;
    }
}

void Anim_BlendToTargetFrame(void *actor_ptr, s16 clip_id, s16 frame_a, u16 frame_b) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;
    u32 loop_flag = (u32)(channel->flags & ANIM_FLAG_LOOPING);

    if (channel->flags & ANIM_FLAG_POSE_SYNCED) {
        channel->prev_frame = frame_a;
    } else {
        channel->prev_frame = (s16)gAnim_SnapPoseToFrame_State;
    }
    channel->active_clip_id = clip_id;
    channel->current_frame = frame_a;

    Anim_DecodeClipFrame(&channel->pose_a->header, (u32)clip_id, (u16)frame_a, loop_flag);
    Anim_DecodeClipFrame(&channel->pose_b->header, (u32)clip_id, frame_b, loop_flag);
    Anim_ClearBlendOverride(actor);
}

void Anim_CrossfadePoseToFrame(void *actor_ptr, s16 clip_id, s16 frame_idx) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;

    if (channel->flags & ANIM_FLAG_POSE_SYNCED) {
        channel->prev_frame = frame_idx;
    } else {
        channel->prev_frame = (s16)gAnim_SnapPoseToFrame_State;
    }
    channel->active_clip_id = clip_id;
    channel->current_frame = frame_idx;

    Anim_DecodeClipFrame(&channel->pose_a->header, (u32)clip_id, (u16)frame_idx,
                         (u32)(channel->flags & ANIM_FLAG_LOOPING));
    Anim_CopyPoseWords(channel->pose_b, channel->pose_a, (u32)channel->pose_byte_size);
    Anim_ClearBlendOverride(actor);
}

void Anim_SnapPoseToFrame(void *actor_ptr, s16 clip_id, u16 frame_idx) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;

    if (channel->flags & ANIM_FLAG_POSE_SYNCED) {
        channel->prev_frame = (s16)frame_idx;
    } else {
        channel->prev_frame = (s16)gAnim_SnapPoseToFrame_State;
    }
    channel->active_clip_id = clip_id;
    channel->current_frame = (s16)frame_idx;

    Anim_CopyPoseWords(channel->pose_a, channel->pose_out, (u32)channel->pose_byte_size);
    Anim_DecodeClipFrame(&channel->pose_b->header, (u32)clip_id, frame_idx,
                         (u32)(channel->flags & ANIM_FLAG_LOOPING));
    Anim_ClearBlendOverride(actor);
}

void Anim_SwapAndBlendPoseToFrame(void *actor_ptr, s16 clip_id, u16 frame_idx) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;

    if (channel->flags & ANIM_FLAG_POSE_SYNCED) {
        channel->prev_frame = (s16)frame_idx;
    } else {
        channel->prev_frame = (s16)gAnim_SnapPoseToFrame_State;
    }
    channel->active_clip_id = clip_id;
    channel->current_frame = (s16)frame_idx;

    if (!(channel->flags & ANIM_FLAG_KEYFRAME_MODE)) {
        Anim_CopyPoseWords(channel->pose_a, channel->pose_b, (u32)channel->pose_byte_size);
    }
    Anim_DecodeClipFrame(&channel->pose_b->header, (u32)clip_id, frame_idx,
                         (u32)(channel->flags & ANIM_FLAG_LOOPING));
    Anim_ClearBlendOverride(actor);
}

s32 Anim_UpdateActorBlendAndHeading(void *actor_ptr, void *target_pos_ptr, s32 slot_idx, s32 turn_rate) {
    Actor *actor = actor_ptr;
    Vec3f *target_pos = target_pos_ptr;
    AnimActorState *anim = actor->anim;
    AnimChannelState *channel = &anim->channel;
    s32 target_yaw;
    s32 target_pitch;
    s32 step_yaw;
    s32 step_pitch;
    s16 new_yaw;
    s16 new_pitch;

    if (target_pos != NULL) {
        f32 eye_bias = (gAnim_InitActorRig_Buffer[0] != 0) ? 0.0f : 0.2f;
        Vec3f *head_origin = &anim->bone_starts[0];
        f32 dx = target_pos->x - head_origin->x;
        f32 dz = target_pos->z - head_origin->z;
        f32 dy = (target_pos->y - anim->bone_starts[0xE].y) + eye_bias;

        target_yaw = (s32)((f32)(s32)(Math_Atan2Fast(-dx, dz) * 651.8986f) + actor->rot.y) & 0xFFF;
        if (target_yaw >= 0x800) {
            target_yaw -= 0x1000;
        }
        target_pitch = (s32)(Math_Atan2Fast(dy, Vec2_LengthApprox(dx, dz)) * 651.8986f);
        channel->flags |= ANIM_FLAG_HEAD_AIM_ACTIVE | ANIM_FLAG_HEAD_AIM_HOLD;
    } else {
        target_yaw = 0;
        target_pitch = 0;
    }

    step_yaw = ((target_yaw - channel->aim_yaw[slot_idx]) * turn_rate) >> 7;
    step_yaw = Anim_ClampS32(step_yaw, -0x40, 0x40);
    new_yaw = (s16)(channel->aim_yaw[slot_idx] + step_yaw);
    if ((step_yaw >= 0) ? (target_yaw < new_yaw) : (new_yaw < target_yaw)) {
        new_yaw = (s16)target_yaw;
    }
    if (slot_idx == 0) {
        new_yaw = Anim_ClampS16(new_yaw, -0x384, 0x384);
    } else {
        new_yaw = Anim_ClampS16(new_yaw, -0x1C2, 0x1C2);
    }
    channel->aim_yaw[slot_idx] = new_yaw;

    step_pitch = ((target_pitch - channel->aim_pitch[slot_idx]) * turn_rate) >> 7;
    step_pitch = Anim_ClampS32(step_pitch, -0x40, 0x40);
    new_pitch = (s16)(channel->aim_pitch[slot_idx] + step_pitch);
    if ((step_pitch >= 0) ? (target_pitch < new_pitch) : (new_pitch < target_pitch)) {
        new_pitch = (s16)target_pitch;
    }
    channel->aim_pitch[slot_idx] = Anim_ClampS16(new_pitch, -0x258, 0x258);

    return channel->aim_yaw[slot_idx];
}

s32 Anim_FindDefaultCharacterIndex(void) {
    void *raw_char_descs = &gAnim_InitActorRig_Block_3;
    AnimCharDesc *char_descs = raw_char_descs;
    void *raw_skel_descs = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *skel_descs = raw_skel_descs;
    s32 best_idx = 0;
    s16 max_bones = 0;
    s32 i = 0;

    while (char_descs[i].skeleton_id >= 0) {
        s16 bones = skel_descs[char_descs[i].skeleton_id].bone_count;

        if (max_bones < bones) {
            max_bones = bones;
            best_idx = i;
        }
        i++;
    }

    return best_idx;
}

void Anim_UpdateActorFootstepDust(void *actor_ptr) {
    Actor *actor = actor_ptr;
    Actor *parent = actor->parent;
    void *raw_sfx = &gAnim_UpdateActorFootstepDust_Block;
    AnimProfileU16Field *sfx_table = raw_sfx;

    Anim_PlaySfxAtPos(sfx_table[parent->anim->profile_id].val, &parent->pos);
}

void Anim_SetActorMaskBits(void *actor_ptr, s32 enable_flag) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;
    s32 mask_bits = (((enable_flag != 0) ? 3 : 0) | 2) << 2;

    channel->flags = (channel->flags & ~ANIM_FLAG_BLEND_MASK) | mask_bits;
}
