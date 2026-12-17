/* Modular unit boot/anim_system_ext: Anim_AdvanceActorPose, Anim_ComputeClipDisplacement, Anim_MeasureClipBounds. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

void Anim_AdvanceActorPose(void *actor_ptr) {
    Actor *actor = actor_ptr;
    AnimActorState *anim = actor->anim;
    AnimChannelState *channel = &anim->channel;
    void *raw_branch_tbl = &gAnim_AdvanceActorPose_Block_3;
    AnimScriptPtrTable *branch_scripts = raw_branch_tbl;
    void *raw_ev_tbl = &gAnim_AdvanceActorPose_Block_5;
    AnimEventPtrTable *event_streams = raw_ev_tbl;
    void *raw_sub_tbl = &gAnim_AdvanceActorPose_Block_6;
    AnimScriptPtrTable *sub_scripts = raw_sub_tbl;
    void *raw_kf_tbl = &gAnim_AdvanceActorPose_Block_4;
    AnimBoundsPtrTable *kf_tables = raw_kf_tbl;
    void *raw_descs = &gAngle_Diff12Bit_Block_1;
    SkeletonDesc *skel_descs = raw_descs;
    void *raw_char_descs = &gAnim_InitActorRig_Block_3;
    AnimCharDesc *char_descs = raw_char_descs;
    void *raw_models = &gAnim_AdvanceActorPose_Block_7;
    AnimProfileModelField *models = raw_models;

    Mtx3x3Pos root_mtx;
    Mtx3x3Pos bone_matrices[40];
    AnimPoseBuffer interp_pose_a;
    AnimPoseBuffer interp_pose_b;
    Quat4f mounted_quat;
    Quat4f mount_quat;
    Vec3s angle_vec;
    Vec3s bone_angles;
    Vec3f local_pos;
    Vec3f aim_fwd;
    Vec3f aim_out;
    Vec3f root_delta_local;
    Vec3f root_delta_world;
    Vec3f world_bone_pos;

    s32 storage_mode;
    s32 use_keyframe_positions;
    s32 angle_word_offset;
    s32 quat_word_offset;
    s32 has_extra_bones;
    s32 dirty_mask = 0;
    s32 advance_frame_tick = 1;
    s32 keep_running = 1;
    s32 reverse_wrap_step = 1;
    s32 is_visible_world = (actor->flags & ACTOR_FLAG_VISIBLE_WORLD);
    s32 loop_script = 1;
    s32 has_char_blend;
    s32 is_vehicle_or_char;
    CharacterActionState *char_state;
    MountTrackState *mount_state;
    AnimPoseBuffer *blend_target_pose = NULL;

    channel->keyframe_dist += channel->target_speed;
    gAnim_SnapPoseToFrame_State = channel->current_frame;
    gAnim_AdvanceActorPose_Value = channel->blend_factor;

    while (loop_script != 0 && channel->script_pc != NULL && !(channel->flags & ANIM_FLAG_PAUSED)) {
        if (advance_frame_tick != 0) {
            channel->flags &= ~ANIM_FLAG_DELAY_ACTIVE;
            advance_frame_tick = 0;

            if (channel->flags & ANIM_FLAG_FORCE_FIRST_TICK) {
                channel->flags &= ~ANIM_FLAG_FORCE_FIRST_TICK;
            } else {
                if (channel->keyframe_table == NULL) {
                    f32 spd = channel->frame_speed;

                    if (spd > 0.0002f || spd < -0.0002f) {
                        channel->frame_phase += Math_Fabsf(spd);
                        if (channel->frame_phase >= 1.0f) {
                            s32 frames_past;

                            if (spd >= 0.0f) {
                                frames_past = (channel->current_frame + (s32)channel->frame_phase) - channel->max_frame;
                            } else {
                                frames_past = channel->min_frame - (channel->current_frame - (s32)channel->frame_phase);
                            }

                            if (frames_past > 0) {
                                if (channel->blend_factor == 1.0f) {
                                    channel->flags |= (ANIM_FLAG_DELAY_ACTIVE | ANIM_FLAG_HOLD_ACTIVE);
                                } else {
                                    channel->flags |= ANIM_FLAG_DELAY_ACTIVE;
                                }
                                channel->frame_phase = 1.0f;
                                reverse_wrap_step = frames_past;
                            } else {
                                Anim_SwapAndBlendPoseToFrame(actor, channel->active_clip_id,
                                                             (u16)(s16)(channel->frame_speed >= 0.0f
                                                                            ? (channel->current_frame + (s32)channel->frame_phase)
                                                                            : (channel->current_frame - (s32)channel->frame_phase)));
                                channel->frame_phase = Math_Fabsf(channel->frame_phase - (f32)(s32)channel->frame_phase);
                            }
                            dirty_mask |= 1;
                        }
                    }
                } else {
                    f32 clamped_spd = Anim_ClampF32(channel->target_speed, -1.0f, 1.0f);
                    channel->frame_speed = clamped_spd;
                }

                if (channel->flags & ANIM_FLAG_KEYFRAME_MODE) {
                    channel->blend_factor += channel->blend_rate;
                    if (channel->blend_factor >= 1.0f) {
                        channel->blend_factor = 1.0f;
                        channel->flags = (channel->flags & ~ANIM_FLAG_KEYFRAME_MODE) | ANIM_FLAG_HOLD_ACTIVE;
                    }
                    gAnim_AdvanceActorPose_Value = channel->blend_factor;
                    dirty_mask |= 2;
                } else {
                    gAnim_AdvanceActorPose_Value = channel->frame_phase;
                }
            }

            if (channel->event_stream != NULL) {
                if (channel->sound_cooldown != 0) {
                    channel->sound_cooldown--;
                }
                if (channel->current_frame != channel->last_event_frame) {
                    u16 *ev_ptr = channel->event_stream;
                    s32 forward = (channel->frame_speed >= 0.0f) ? 1 : 0;
                    s32 prev_ev_frame = channel->prev_frame - ((channel->last_event_frame < 0) ? 1 : 0);
                    s32 cur_frame = channel->current_frame;

                    channel->last_event_frame = (s16)cur_frame;
                    while (*ev_ptr != ANIM_EVENT_END) {
                        AnimEventOp ev_op = (AnimEventOp)*ev_ptr;
                        u16 trigger_frame = ev_ptr[1];
                        s32 in_window;

                        if (forward != 0) {
                            in_window = (cur_frame >= (s32)trigger_frame && prev_ev_frame < (s32)trigger_frame) ? 1 : 0;
                        } else {
                            in_window = (cur_frame <= (s32)trigger_frame && prev_ev_frame > (s32)trigger_frame) ? 1 : 0;
                        }

                        switch (ev_op) {
                            case ANIM_EVENT_FOOTSTEP_DUST:
                                if (in_window != 0) {
                                    Anim_UpdateActorFootstepDust(actor);
                                }
                                ev_ptr += 2;
                                break;
                            case ANIM_EVENT_PROP_SOUND_COOLDOWN:
                                if (in_window != 0 && channel->sound_cooldown == 0) {
                                    channel->sound_cooldown = 4;
                                    Sfx_PlayPropSoundByType(actor);
                                }
                                ev_ptr += 2;
                                break;
                            case ANIM_EVENT_PROP_SOUND_STAGE:
                                if (in_window != 0) {
                                    anim->prop_sound_type = (gAi_ApplyCollisionStep_State == 0x26) ? 7 : 4;
                                    Sfx_PlayPropSoundByType(actor);
                                }
                                ev_ptr += 2;
                                break;
                            case ANIM_EVENT_PARENT_POS_SFX:
                                if (in_window != 0) {
                                    Actor *pos_owner = (actor->parent != NULL) ? actor->parent : actor;
                                    Anim_PlaySfxAtPos(ev_ptr[2], &pos_owner->pos);
                                }
                                ev_ptr += 3;
                                break;
                            case ANIM_EVENT_ACTOR_ACTION_SFX:
                                if (in_window != 0) {
                                    Anim_PlayActorActionSfx(actor, &actor->pos);
                                }
                                ev_ptr += 2;
                                break;
                            default:
                                break;
                        }
                    }
                }
            }
        }

        {
            s16 cmd = *channel->script_pc++;
            AnimScriptOp op = (AnimScriptOp)(cmd & 0x1F);

            switch (op) {
                case ANIM_OP_BRANCH_TABLE_0:
                case ANIM_OP_BRANCH_TABLE_1:
                case ANIM_OP_BRANCH_TABLE_2:
                case ANIM_OP_BRANCH_TABLE_3: {
                    s16 *target = branch_scripts->scripts[op];
                    channel->script_pc = target;
                    *target = (s16)((*target & 0x1F) | (cmd & ~0x1F));
                    break;
                }
                case ANIM_OP_CROSSFADE_CLIP_REVERSE:
                    channel->flags |= ANIM_FLAG_REVERSE;
                    /* fall through */
                case ANIM_OP_CROSSFADE_CLIP:
                case ANIM_OP_SNAP_CLIP: {
                    s32 blend_mask = (channel->flags >> 2) & 3;
                    s32 use_crossfade = (op == ANIM_OP_SNAP_CLIP)
                                            ? (blend_mask == 1 || blend_mask == 2)
                                            : !(blend_mask == 1 || blend_mask == 3);
                    u16 next_clip = (u16)cmd >> 5;
                    AnimClipHeader *hdr;
                    s16 start_frame;

                    channel->flags &= ~ANIM_FLAG_BLEND_MASK;
                    channel->flags |= ANIM_FLAG_POSE_SYNCED;
                    hdr = Anim_LoadClipEntry((s16)next_clip);
                    channel->min_frame = 0;
                    if (channel->override_end_frame >= 0) {
                        channel->max_frame = channel->override_end_frame;
                        channel->override_end_frame = -1;
                    } else {
                        channel->max_frame = (s16)(hdr->frame_count - 1);
                    }
                    if (channel->flags & ANIM_FLAG_REVERSE) {
                        channel->frame_speed = -channel->playback_rate;
                        start_frame = channel->max_frame;
                    } else {
                        channel->frame_speed = channel->playback_rate;
                        start_frame = channel->min_frame;
                    }
                    if (channel->override_start_frame >= 0) {
                        start_frame = channel->override_start_frame;
                        channel->override_start_frame = -1;
                    }

                    if (use_crossfade != 0) {
                        Anim_CrossfadePoseToFrame(actor, (s16)next_clip, start_frame);
                        channel->frame_phase = 0.0f;
                        channel->blend_factor = 1.0f;
                        channel->last_event_frame = -1;
                        channel->event_stream = NULL;
                        channel->keyframe_table = NULL;
                        gAnim_AdvanceActorPose_Value = channel->frame_phase;
                        channel->flags = (channel->flags | 0x13C0) & ~0x42000;
                        if ((u32)(*char_descs[channel->character_id].body_part_type - 0x1DF) < 0x1CU) {
                            channel->flags &= ~ANIM_FLAG_UPDATE_ROOT_POS;
                        }
                        dirty_mask |= 4;
                    } else {
                        Anim_SnapPoseToFrame(actor, (s16)next_clip, (u16)start_frame);
                        gAnim_AdvanceActorPose_Value = 0.0f;
                        dirty_mask |= 8;
                        channel->flags = (channel->flags | 0x41380) & ~0x2040;
                        channel->last_event_frame = -1;
                        channel->event_stream = NULL;
                        channel->keyframe_table = NULL;
                        channel->frame_phase = 0.0f;
                        channel->blend_factor = 0.0f;
                        channel->blend_rate = channel->blend_step;
                    }
                    break;
                }
                case ANIM_OP_END_OR_QUEUE:
                    if (channel->queued_clip_id != 0) {
                        Anim_ForceStartActorClip(actor, channel->queued_clip_id);
                    } else {
                        channel->flags |= ANIM_FLAG_PAUSED;
                        anim->status_flags &= ~0x40;
                        if (channel->on_end.fn != NULL) {
                            channel->on_end.fn(actor);
                        }
                    }
                    break;
                case ANIM_OP_LOOP_OR_PAUSE:
                    if (is_visible_world != 0) {
                        s16 wrap_frame;

                        if (!(channel->flags & ANIM_FLAG_REVERSE)) {
                            wrap_frame = (s16)(channel->min_frame + reverse_wrap_step - 1);
                            channel->frame_speed = channel->playback_rate;
                        } else {
                            wrap_frame = (s16)(channel->max_frame - reverse_wrap_step - 1);
                            channel->frame_speed = -channel->playback_rate;
                        }
                        Anim_SwapAndBlendPoseToFrame(actor, channel->active_clip_id, (u16)wrap_frame);
                    } else {
                        channel->frame_speed = 0.0f;
                        channel->script_pc--;
                        loop_script = 0;
                    }
                    break;
                case ANIM_OP_PING_PONG: {
                    s16 bounce_frame;

                    if (channel->frame_speed >= 0.0f) {
                        bounce_frame = (s16)(channel->max_frame - reverse_wrap_step - 1);
                    } else {
                        bounce_frame = (s16)(channel->min_frame + reverse_wrap_step - 1);
                    }
                    channel->frame_speed = -channel->frame_speed;
                    Anim_SwapAndBlendPoseToFrame(actor, channel->active_clip_id, (u16)bounce_frame);
                    break;
                }
                case ANIM_OP_SKIP_RELATIVE: {
                    s16 rel = *channel->script_pc;
                    channel->script_pc += rel + 1;
                    break;
                }
                case ANIM_OP_RANDOM_BRANCH: {
                    s16 prob = *channel->script_pc++;
                    s16 off = *channel->script_pc++;
                    if (TwineRandom_Range(100) < (u32)(s32)prob) {
                        channel->script_pc += off;
                    }
                    break;
                }
                case ANIM_OP_PLAY_UI_SFX:
                    Sfx_PlayUiSound(*channel->script_pc++);
                    break;
                case ANIM_OP_PLAY_POS_SFX:
                    Anim_PlaySfxAtPos((u16)*channel->script_pc++, &actor->pos);
                    break;
                case ANIM_OP_SET_EVENT_STREAM:
                    channel->event_stream = event_streams->streams[*channel->script_pc++];
                    break;
                case ANIM_OP_SET_MIN_FRAME:
                    channel->min_frame = *channel->script_pc++;
                    break;
                case ANIM_OP_SET_MAX_FRAME:
                    channel->max_frame = *channel->script_pc++;
                    break;
                case ANIM_OP_JUMP_CLIP:
                    Anim_ForceStartActorClip(actor, *channel->script_pc);
                    break;
                case ANIM_OP_JUMP_SUBROUTINE:
                    channel->script_pc = sub_scripts->scripts[*channel->script_pc];
                    break;
                case ANIM_OP_SET_PLAYBACK_RATE:
                    channel->frame_phase = 0.0f;
                    channel->playback_rate = (f32)(*channel->script_pc++) * (1.0f / 256.0f);
                    break;
                case ANIM_OP_SET_BLEND_STEP:
                    channel->frame_phase = 0.0f;
                    channel->blend_step = (f32)(*channel->script_pc++) * (1.0f / 256.0f);
                    break;
                case ANIM_OP_SET_FRAME_SPEED:
                    channel->frame_phase = 0.0f;
                    channel->frame_speed = (f32)(*channel->script_pc++) * (1.0f / 256.0f);
                    break;
                case ANIM_OP_SET_KEYFRAME_TABLE: {
                    s16 tbl_idx = *channel->script_pc++;
                    channel->keyframe_table = *kf_tables->entries[tbl_idx];
                    channel->flags = (channel->flags & ~0x280) | 0x100;
                    Anim_ResetKeyframeVelocity(actor);
                    break;
                }
                case ANIM_OP_CLEAR_FLAGS:
                    channel->flags &= ~(*channel->script_pc++);
                    break;
                case ANIM_OP_SET_FLAGS:
                    channel->flags |= *channel->script_pc++;
                    break;
                case ANIM_OP_STOP:
                    loop_script = 0;
                    break;
                case ANIM_OP_WAIT_KEYFRAME:
                    if (channel->keyframe_table == NULL) {
                        if ((channel->flags & (ANIM_FLAG_DELAY_ACTIVE | ANIM_FLAG_HOLD_ACTIVE)) ==
                            (ANIM_FLAG_DELAY_ACTIVE | ANIM_FLAG_HOLD_ACTIVE)) {
                            channel->flags &= ~(ANIM_FLAG_DELAY_ACTIVE | ANIM_FLAG_HOLD_ACTIVE);
                            break;
                        }
                    } else if (channel->frame_speed > 0.0002f || channel->frame_speed < -0.0002f) {
                        Anim_UpdateActorKeyframe(actor);
                        dirty_mask |= 0x10;
                    }
                    channel->script_pc--;
                    loop_script = 0;
                    break;
                case ANIM_OP_SET_OVERRIDE_START:
                    channel->override_start_frame = *channel->script_pc++;
                    break;
                case ANIM_OP_DELAY_FRAMES: {
                    s16 count = *channel->script_pc++;
                    if (channel->delay_counter == 0) {
                        channel->delay_counter = count;
                    }
                    channel->delay_counter--;
                    if (channel->delay_counter > 0) {
                        channel->script_pc -= 2;
                        loop_script = 0;
                    } else {
                        channel->flags &= ~(ANIM_FLAG_DELAY_ACTIVE | ANIM_FLAG_HOLD_ACTIVE);
                    }
                    break;
                }
                case ANIM_OP_NOP:
                default:
                    break;
            }
        }
    }

    channel->facing_pitch = 0;
    channel->facing_yaw = (s16)(s32)actor->rot.y;

    if (channel->active_clip_id < 0) {
        return;
    }

    if (actor->actor_type == 2 || actor->actor_type == 3) {
        is_vehicle_or_char = 1;
        char_state = actor->char_state;
        mount_state = char_state->mounted_state;
    } else {
        is_vehicle_or_char = 0;
        char_state = NULL;
        mount_state = (actor->actor_type == 1) ? actor->char_state->ground_mount_state : NULL;
    }

    has_extra_bones = (skel_descs[channel->skeleton_id].has_positions == 0) ? 1 : 0;
    has_char_blend = 0;

    if (is_vehicle_or_char != 0 && mount_state == NULL) {
        if (Math_Fabsf(char_state->move_speed) >= 0.1f ||
            (anim->status_flags & 1) ||
            char_state->action_mode != 0) {
            if (actor->sub_type != 1 && actor->sub_type != 5) {
                has_char_blend = 1;
            }
        }
    }

    keep_running = (channel->flags & ANIM_FLAG_UPDATE_ROOT_POS);
    if (is_visible_world == 0) {
        if (actor->pos.x != actor->prev_pos.x ||
            actor->pos.y != actor->prev_pos.y ||
            actor->pos.z != actor->prev_pos.z) {
            dirty_mask |= 0x20;
        }
    }

    if (channel->flags & ANIM_FLAG_TELEPORTED) {
        channel->flags &= ~ANIM_FLAG_TELEPORTED;
        dirty_mask |= 0x40;
    }

    if (dirty_mask == 0 && has_char_blend == 0) {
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
            use_keyframe_positions = 1;
            quat_word_offset = 0;
            angle_word_offset = ((s32)channel->bone_count * 3) + 2;
            break;
        case ANIM_STORAGE_QUAT_FULL:
            use_keyframe_positions = 1;
            angle_word_offset = ((s32)channel->bone_count * 3) + 2;
            quat_word_offset = angle_word_offset + (s32)channel->bone_count;
            break;
    }

    angle_vec.x = (s16)(s32)actor->rot.x;
    angle_vec.y = (s16)(s32)actor->rot.y;
    angle_vec.z = (s16)(s32)actor->rot.z;
    sAnimEulerToMatrixFn(&angle_vec, &root_mtx);
    if (actor->scale != 1.0f) {
        s32 r;
        s32 c;
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 3; c++) {
                root_mtx.m[r][c] *= actor->scale;
            }
        }
    }

    {
        SkeletonBone *bones = Anim_LoadSkeletonEntry(channel->skeleton_id);
        s32 *pose_a_words = channel->pose_a->words;
        s32 *pose_b_words = channel->pose_b->words;
        s32 *pose_out_words = channel->pose_out->words;
        s32 bone_i;
        s32 fast_copied = 0;

        if (use_keyframe_positions == 0) {
            if (actor->actor_type < 2 || actor->actor_type >= 4) {
                if (gAnim_AdvanceActorPose_Value == 0.0f) {
                    blend_target_pose = channel->pose_b;
                } else if (gAnim_AdvanceActorPose_Value == 1.0f) {
                    blend_target_pose = channel->pose_a;
                }

                if (blend_target_pose != NULL) {
                    s32 *src_words = blend_target_pose->words;

                    for (bone_i = 0; bone_i < (s32)(s8)channel->bone_count; bone_i++) {
                        SkeletonBone *bone = &bones[bone_i];
                        Mtx3x3Pos *bone_mtx = &bone_matrices[bone->bone_idx];

                        if (quat_word_offset == 0) {
                            u32 packed = (u32)src_words[(angle_word_offset + bone_i) - 2];

                            pose_out_words[(angle_word_offset + bone_i) - 2] = (s32)packed;
                            if (is_visible_world == 0) {
                                bone_angles.x = (s16)((packed >> 22) * 4U);
                                bone_angles.y = (s16)((packed >> 10) & 0xFFE);
                                bone_angles.z = (s16)((packed << 1) & 0xFFE);
                                sAnimEulerToMatrixFn(&bone_angles, bone_mtx);
                            }
                        } else {
                            s32 q_off = (quat_word_offset - 2) + (bone_i * 4);
                            void *raw_src_q = &src_words[q_off];
                            void *raw_dst_q = &pose_out_words[q_off];
                            Quat4f *src_q = raw_src_q;
                            Quat4f *dst_q = raw_dst_q;

                            *dst_q = *src_q;
                            if (is_visible_world == 0) {
                                Quat_ToMatrix3x3(dst_q, bone_mtx);
                            }
                        }

                        if (is_visible_world == 0) {
                            local_pos = bone->offset;
                            if (bone_i == 0) {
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
                                if (has_extra_bones != 0 && bone_i == 0xE) {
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
                            anim->bone_starts[bone_i] = world_bone_pos;
                            anim->bone_ends[bone_i].x = world_bone_pos.x + local_pos.x;
                            anim->bone_ends[bone_i].y = world_bone_pos.y + local_pos.y;
                            anim->bone_ends[bone_i].z = world_bone_pos.z + local_pos.z;
                        }
                    }

                    fast_copied = 1;
                }
            }

            if (fast_copied == 0 && has_char_blend != 0) {
                void *raw_banks_a = &gAnim_AdvanceActorPose_Block_1;
                u16 *bank_clips = raw_banks_a;

                if (is_vehicle_or_char != 0 && actor->sub_type == 6) {
                    void *raw_banks_b = &gAnim_AdvanceActorPose_Block_2;
                    bank_clips = raw_banks_b;
                }

                switch ((AnimActionMode)char_state->action_mode) {
                    case ANIM_ACTION_NONE:
                    default: {
                        u8 bank_idx = models[char_state->action_id].anim_bank_idx;
                        f32 phase = 0.5f - (char_state->move_speed * 0.5f);

                        Anim_InterpolateClipByPhase(&interp_pose_a.header, bank_clips[bank_idx], phase, 0);
                        break;
                    }
                    case ANIM_ACTION_BEGIN_BLEND_IN:
                        char_state->blend_weight = 0.0f;
                        char_state->action_mode = ANIM_ACTION_BLENDING_IN;
                        /* fall through */
                    case ANIM_ACTION_BLENDING_IN:
                    case ANIM_ACTION_HOLDING: {
                        u8 bank_idx = models[char_state->action_id].anim_bank_idx;
                        f32 phase = 0.5f - (char_state->move_speed * 0.5f);

                        Anim_InterpolateClipByPhase(&interp_pose_a.header, bank_clips[bank_idx], phase, 0);
                        Anim_InterpolateClipByPhase(&interp_pose_b.header, bank_clips[0], 0.5f, 0);
                        Anim_LerpPoseChannels(&interp_pose_a.header, &interp_pose_a.header, &interp_pose_b.header,
                                              char_state->blend_weight);
                        if (char_state->action_mode == ANIM_ACTION_BLENDING_IN) {
                            f32 next_w = (f32)((f64)char_state->blend_weight + 0.1);
                            if (next_w > 1.0f) {
                                char_state->blend_weight = 1.0f;
                                char_state->action_mode = ANIM_ACTION_HOLDING;
                                if (char_state->action_timer == 0) {
                                    Anim_ResetActorAnimProfile(actor);
                                }
                            } else {
                                char_state->blend_weight = next_w;
                            }
                        } else if (char_state->action_timer != 0) {
                            char_state->action_timer--;
                            if (char_state->action_timer == 0) {
                                char_state->action_mode = ANIM_ACTION_BLENDING_OUT;
                                char_state->queued_action_id = anim->profile_id;
                            }
                        }
                        break;
                    }
                    case ANIM_ACTION_BEGIN_BLEND_OUT:
                        Anim_ResetActorAnimProfile(actor);
                        char_state->action_mode = ANIM_ACTION_BLENDING_OUT;
                        /* fall through */
                    case ANIM_ACTION_BLENDING_OUT:
                    case ANIM_ACTION_FINISHING: {
                        u8 bank_idx = models[char_state->queued_action_id].anim_bank_idx;
                        f32 phase = 0.5f - (char_state->move_speed * 0.5f);

                        Anim_InterpolateClipByPhase(&interp_pose_b.header, bank_clips[0], 0.5f, 0);
                        Anim_InterpolateClipByPhase(&interp_pose_a.header, bank_clips[bank_idx], phase, 0);
                        Anim_LerpPoseChannels(&interp_pose_a.header, &interp_pose_a.header, &interp_pose_b.header,
                                              char_state->blend_weight);
                        if (char_state->action_mode == ANIM_ACTION_FINISHING) {
                            char_state->action_mode = ANIM_ACTION_NONE;
                        } else {
                            f32 next_w = (f32)((f64)char_state->blend_weight - 0.1);
                            if (next_w < 0.0f) {
                                char_state->blend_weight = 0.0f;
                                char_state->action_mode = ANIM_ACTION_FINISHING;
                                char_state->action_id = char_state->queued_action_id;
                                if (is_vehicle_or_char != 0 &&
                                    (char_state->queued_action_id == 0 || char_state->action_active == 0)) {
                                    char_state->action_active = 1;
                                    char_state->action_strength = 0x63;
                                    char_state->blend_alpha = 9999.0f;
                                }
                            } else {
                                char_state->blend_weight = next_w;
                            }
                        }
                        break;
                    }
                }
            }

            if (fast_copied == 0) {
                for (bone_i = 0; bones[bone_i].bone_idx >= 0; bone_i++) {
                    SkeletonBone *bone = &bones[bone_i];
                    Mtx3x3Pos *bone_mtx = &bone_matrices[bone->bone_idx];

                    if (quat_word_offset == 0) {
                        s32 word_idx = (angle_word_offset + bone_i) - 2;
                        u32 packed_a = (u32)pose_a_words[word_idx];
                        s32 ax = (s32)((packed_a >> 22) * 4U);
                        s32 ay = (s32)((packed_a >> 10) & 0xFFE);
                        s32 az = (s32)((packed_a << 1) & 0xFFE);

                        if (keep_running != 0) {
                            u32 packed_b = (u32)pose_b_words[word_idx];
                            s32 bx = (s32)((packed_b >> 22) * 4U);
                            s32 by = (s32)((packed_b >> 10) & 0xFFE);
                            s32 bz = (s32)((packed_b << 1) & 0xFFE);

                            ax = bx + (s32)((f32)Angle_Diff12Bit(bx, ax) * gAnim_AdvanceActorPose_Value);
                            ay = by + (s32)((f32)Angle_Diff12Bit(by, ay) * gAnim_AdvanceActorPose_Value);
                            az = bz + (s32)((f32)Angle_Diff12Bit(bz, az) * gAnim_AdvanceActorPose_Value);
                        }

                        if (has_char_blend != 0) {
                            s32 override_bone = 0;

                            if (bone_i >= 7 && bone_i <= 14) {
                                if (bone_i == 10 || bone_i == 14) {
                                    override_bone = 1;
                                } else {
                                    override_bone = 1;
                                    if (models[anim->profile_id].anim_bank_idx == 0 && char_state != NULL) {
                                        if (char_state->action_mode == 0) {
                                            override_bone = 0;
                                        }
                                    }
                                }
                            }
                            if (override_bone != 0) {
                                u32 ov_packed = (u32)interp_pose_a.words[bone_i + 3];
                                ax = (s32)((ov_packed >> 22) * 4U);
                                ay = (s32)((ov_packed >> 10) & 0xFFE);
                                az = (s32)((ov_packed << 1) & 0xFFE);
                            }
                        }

                        pose_out_words[word_idx] = ((ax >> 2) << 22) | ((ay & 0xFFE) << 10) | ((az & 0xFFE) >> 1);
                        if (is_visible_world == 0) {
                            bone_angles.x = (s16)ax;
                            bone_angles.y = (s16)ay;
                            bone_angles.z = (s16)az;
                            sAnimEulerToMatrixFn(&bone_angles, bone_mtx);
                        }
                    } else {
                        s32 q_off = (quat_word_offset - 2) + (bone_i * 4);
                        void *raw_qa = &pose_a_words[q_off];
                        void *raw_qb = &pose_b_words[q_off];
                        void *raw_qout = &pose_out_words[q_off];
                        Quat4f *qa = raw_qa;
                        Quat4f *qb = raw_qb;
                        Quat4f *qout = raw_qout;
                        s32 use_ov = 0;

                        if (bone_i == 7 || bone_i == 0xE) {
                            use_ov = 1;
                        } else if (bone_i >= 8 && bone_i <= 13) {
                            use_ov = 1;
                            if (models[anim->profile_id].anim_bank_idx == 0 && char_state != NULL) {
                                use_ov = (char_state->action_mode != 0) ? 1 : 0;
                            }
                        }

                        if (has_char_blend != 0 && use_ov != 0) {
                            u32 ov_packed = (u32)interp_pose_a.words[bone_i + 3];
                            Vec3f ov_euler;

                            ov_euler.x = (f32)((ov_packed >> 22) * 4U);
                            ov_euler.y = (f32)((ov_packed >> 10) & 0xFFE);
                            ov_euler.z = (f32)((ov_packed << 1) & 0xFFE);
                            sAnimFixedEulerToQuatFn(&ov_euler, qout);
                        } else {
                            sAnimQuatLerpFn(gAnim_AdvanceActorPose_Value, qb, qa, qout);
                        }

                        if (mount_state != NULL && gAi_ApplyCollisionStep_State == 0x19 &&
                            (bone_i == 3 || bone_i == 6)) {
                            Vec3f mount_euler;

                            mount_euler.x = 0.0f;
                            mount_euler.y = 0.0f;
                            mount_euler.z = mount_state->yaw - 1024.0f;
                            Quat_FromFixedEuler(&mount_euler, &mount_quat);
                            Quat_Multiply(qout, &mount_quat, &mounted_quat);
                            *qout = mounted_quat;
                        }
                        if (is_visible_world == 0) {
                            Quat_ToMatrix3x3(qout, bone_mtx);
                        }
                    }

                    if (is_visible_world == 0) {
                        local_pos = bone->offset;
                        if (bone_i == 0) {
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
                            if (has_extra_bones != 0 && bone_i == 0xE) {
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
                        anim->bone_starts[bone_i] = world_bone_pos;
                        anim->bone_ends[bone_i].x = world_bone_pos.x + local_pos.x;
                        anim->bone_ends[bone_i].y = world_bone_pos.y + local_pos.y;
                        anim->bone_ends[bone_i].z = world_bone_pos.z + local_pos.z;
                    }
                }
            }
        } else {
            for (bone_i = 0; bones[bone_i].bone_idx >= 0; bone_i++) {
                SkeletonBone *bone = &bones[bone_i];
                Mtx3x3Pos *bone_mtx = &bone_matrices[bone->bone_idx];
                void *raw_va = &pose_a_words[bone_i * 3];
                void *raw_vout = &pose_out_words[bone_i * 3];
                Vec3f *va = raw_va;
                Vec3f *vout = raw_vout;
                s32 word_idx = (angle_word_offset + bone_i) - 2;

                *vout = *va;
                pose_out_words[word_idx] = pose_a_words[word_idx];

                if (is_visible_world == 0) {
                    u32 packed = (u32)pose_a_words[word_idx];

                    bone_angles.x = (s16)((packed >> 22) * 4U);
                    bone_angles.y = (s16)((packed >> 10) & 0xFFE);
                    bone_angles.z = (s16)((packed << 1) & 0xFFE);
                    sAnimEulerToMatrixFn(&bone_angles, bone_mtx);

                    local_pos = *va;
                    if (bone_i == 0) {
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
                    }

                    world_bone_pos.x = bone_mtx->pos.x + actor->pos.x;
                    world_bone_pos.y = bone_mtx->pos.y + actor->pos.y;
                    world_bone_pos.z = bone_mtx->pos.z + actor->pos.z;
                    local_pos = bone->tip_offset;
                    Math_Matrix3x3TransformVec3InPlace(bone_mtx, &local_pos);
                    anim->bone_starts[bone_i] = world_bone_pos;
                    anim->bone_ends[bone_i].x = world_bone_pos.x + local_pos.x;
                    anim->bone_ends[bone_i].y = world_bone_pos.y + local_pos.y;
                    anim->bone_ends[bone_i].z = world_bone_pos.z + local_pos.z;
                }
            }
        }
    }

    (void)mounted_quat;
    (void)mount_quat;

    if (use_keyframe_positions == 0) {
        void *raw_root_a = channel->pose_a->words;
        void *raw_root_out = channel->pose_out->words;
        Vec3f *root_a = raw_root_a;
        Vec3f *root_out = raw_root_out;
        Vec3f cur_root = *root_a;

        if (keep_running != 0) {
            void *raw_root_b = channel->pose_b->words;
            Vec3f *root_b = raw_root_b;

            cur_root.x = ((cur_root.x - root_b->x) * gAnim_AdvanceActorPose_Value) + root_b->x;
            cur_root.y = ((cur_root.y - root_b->y) * gAnim_AdvanceActorPose_Value) + root_b->y;
            cur_root.z = ((cur_root.z - root_b->z) * gAnim_AdvanceActorPose_Value) + root_b->z;
        }

        if (channel->flags & ANIM_FLAG_ROOT_VEL_RESET) {
            channel->flags &= ~ANIM_FLAG_ROOT_VEL_RESET;
            channel->prev_root_pos = cur_root;
        }

        root_delta_local.x = cur_root.x - channel->prev_root_pos.x;
        root_delta_local.y = cur_root.y - channel->prev_root_pos.y;
        root_delta_local.z = cur_root.z - channel->prev_root_pos.z;

        channel->prev_root_pos = cur_root;
        channel->root_y_with_bias = cur_root.y + kConstFloat_Boot_E4D8;
        *root_out = cur_root;

        if (!(channel->flags & ANIM_FLAG_MOVE_X)) {
            root_delta_local.x = 0.0f;
        }
        if (!(channel->flags & ANIM_FLAG_MOVE_Y)) {
            root_delta_local.y = 0.0f;
        }
        if (!(channel->flags & ANIM_FLAG_MOVE_Z)) {
            root_delta_local.z = 0.0f;
        }

        Math_Matrix3x3TransformVec3(&root_mtx, &root_delta_local, &root_delta_world);
        actor->pos.x += root_delta_world.x * channel->root_move_scale_x;
        actor->pos.y += root_delta_world.y * channel->root_move_scale_y;
        actor->pos.z += root_delta_world.z * channel->root_move_scale_z;
    }
}

void Anim_ComputeClipDisplacement(void *actor_ptr, s32 clip_id, void *out_delta) {
    Actor *actor = actor_ptr;
    void *raw_branch_tbl = &gAnim_AdvanceActorPose_Block_3;
    AnimScriptPtrTable *branch_scripts = raw_branch_tbl;
    void *raw_scripts = &gAnim_StartActorClip_Block;
    AnimScriptPtrTable *scripts = raw_scripts;
    void *raw_sub_tbl = &gAnim_AdvanceActorPose_Block_6;
    AnimScriptPtrTable *sub_scripts = raw_sub_tbl;
    s16 *script_pc = scripts->scripts[Anim_FilterClipForCharacter(actor, clip_id)];
    s32 running = 1;

    while (running != 0) {
        s16 cmd = *script_pc++;
        AnimScriptOp op = (AnimScriptOp)(cmd & 0x1F);

        switch (op) {
            case ANIM_OP_BRANCH_TABLE_0:
            case ANIM_OP_BRANCH_TABLE_1:
            case ANIM_OP_BRANCH_TABLE_2:
            case ANIM_OP_BRANCH_TABLE_3: {
                s16 *target = branch_scripts->scripts[op];
                script_pc = target;
                *target = (s16)((*target & 0x1F) | (cmd & ~0x1F));
                break;
            }
            case ANIM_OP_SKIP_RELATIVE:
            case ANIM_OP_PLAY_UI_SFX:
            case ANIM_OP_PLAY_POS_SFX:
            case ANIM_OP_SET_MIN_FRAME:
            case ANIM_OP_SET_MAX_FRAME:
            case ANIM_OP_SET_PLAYBACK_RATE:
            case ANIM_OP_SET_BLEND_STEP:
            case ANIM_OP_SET_FRAME_SPEED:
            case ANIM_OP_SET_OVERRIDE_START:
            case ANIM_OP_DELAY_FRAMES:
            case ANIM_OP_SET_FLAGS:
            case ANIM_OP_CLEAR_FLAGS:
            case ANIM_OP_SET_EVENT_STREAM:
            case ANIM_OP_SET_KEYFRAME_TABLE:
                script_pc += 1;
                break;
            case ANIM_OP_RANDOM_BRANCH:
                script_pc += 2;
                break;
            case ANIM_OP_CROSSFADE_CLIP:
            case ANIM_OP_SNAP_CLIP:
            case ANIM_OP_CROSSFADE_CLIP_REVERSE:
                Anim_GetClipTranslationDelta((u16)cmd >> 5, out_delta);
                running = 0;
                break;
            case ANIM_OP_JUMP_CLIP:
                script_pc = scripts->scripts[Anim_FilterClipForCharacter(actor, *script_pc)];
                break;
            case ANIM_OP_JUMP_SUBROUTINE:
                script_pc = sub_scripts->scripts[*script_pc];
                break;
            case ANIM_OP_WAIT_KEYFRAME:
            case ANIM_OP_END_OR_QUEUE:
            case ANIM_OP_LOOP_OR_PAUSE:
            case ANIM_OP_PING_PONG:
            case ANIM_OP_STOP:
            case ANIM_OP_NOP:
            default:
                break;
        }
    }
}

void *Anim_MeasureClipBounds(s32 clip_id, s32 axis_mask, s32 clamp_end_frame) {
    Vec3f translation_delta;
    AnimPoseBuffer pose_curr;
    AnimPoseBuffer pose_prev;
    AnimClipHeader *hdr = Anim_LoadClipEntry((s16)clip_id);
    s32 seg_count = (s32)hdr->frame_count - ((clamp_end_frame != 0) ? 1 : 0);
    AnimClipBoundsTable *table = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged((u32)((seg_count + 3) * 4), ANIM_BOUNDS_ALLOC_TAG));

    if (table != NULL) {
        f32 total_dist = 0.0f;
        s32 i;

        for (i = 0; i < seg_count; i++) {
            s32 next_frame = i + 1;
            void *raw_curr = pose_curr.words;
            void *raw_prev = pose_prev.words;
            Vec3f *pos_curr = raw_curr;
            Vec3f *pos_prev = raw_prev;
            f32 dx = 0.0f;
            f32 dy = 0.0f;
            f32 dz = 0.0f;

            if (clamp_end_frame == 0 && i == (seg_count - 1)) {
                next_frame = 1;
            }
            Anim_DecodeClipFrame(&pose_curr.header, (u32)clip_id, (u16)next_frame, 0);
            Anim_DecodeClipFrame(&pose_prev.header, (u32)clip_id, (u16)(next_frame - 1), 0);

            if (axis_mask & 1) {
                dx = pos_curr->x - pos_prev->x;
            }
            if (axis_mask & 2) {
                dy = pos_curr->y - pos_prev->y;
            }
            if (axis_mask & 4) {
                dz = pos_curr->z - pos_prev->z;
            }

            total_dist += Math_SqrtfSafe((dx * dx) + (dy * dy) + (dz * dz));
            table->cumulative_dist[i] = total_dist;
        }

        table->total_distance = total_dist;
        table->segment_count = seg_count;
        Anim_GetClipTranslationDelta((u32)clip_id, &translation_delta);
        table->delta_y = translation_delta.y;
    }

    return table;
}
