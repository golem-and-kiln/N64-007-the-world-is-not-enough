/* Modular unit boot/anim_system_ops: Anim_InitActorRig, Anim_FilterClipForCharacter, Anim_StartActorClip and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

s32 Anim_InitActorRig(void *actor_ptr, s32 character_id, s32 preset_id, s32 flags) {
    Actor *actor = actor_ptr;
    s32 result = 0;

    if (actor != NULL) {
        void *raw_char_descs = &gAnim_InitActorRig_Block_3;
        AnimCharDesc *char_descs = raw_char_descs;
        void *raw_skel_descs = &gAngle_Diff12Bit_Block_1;
        SkeletonDesc *skel_descs = raw_skel_descs;
        s16 skel_id = char_descs[character_id].skeleton_id;
        s16 bone_count = skel_descs[skel_id].bone_count;
        AnimActorState *anim = actor->anim;
        AnimChannelState *channel;

        if (anim == NULL) {
            s32 pose_words_count;
            s32 pose_bytes;
            s32 pose_aligned;
            s32 models_bytes;
            s32 bounds_bytes;
            s32 total_bytes;
            void *mem;
            void *cursor;
            u8 *cursor_bytes;

            if (preset_id == 1) {
                pose_words_count = bone_count + (bone_count * 4) + 5;
            } else {
                switch ((AnimStorageMode)preset_id) {
                    case ANIM_STORAGE_QUAT_FULL:
                        pose_words_count = (bone_count * 3) + bone_count + 2 + (bone_count * 4);
                        break;
                    case ANIM_STORAGE_PACKED_FULL:
                        pose_words_count = (bone_count * 3) + bone_count + 2;
                        break;
                    default:
                        pose_words_count = bone_count + 5;
                        break;
                }
            }

            pose_bytes = pose_words_count * 4;
            pose_aligned = (pose_bytes + 7) & ~7;
            models_bytes = bone_count * 4;
            bounds_bytes = bone_count * (s32)sizeof(Vec3f);
            total_bytes = (s32)sizeof(AnimActorState) + (pose_aligned * 2) + pose_bytes + models_bytes +
                          (bounds_bytes * 2);

            mem = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged((u32)total_bytes, ANIM_POSE_ALLOC_TAG));
            if (mem == NULL) {
                gAnim_InitSystem_Flag = 0;
                return 0;
            }

            memset(mem, 0, sizeof(AnimActorState));
            anim = mem;
            actor->anim = anim;
            cursor_bytes = mem;
            cursor_bytes += sizeof(AnimActorState);

            cursor = cursor_bytes;
            anim->channel.pose_a = cursor;
            cursor_bytes += pose_aligned;
            cursor = cursor_bytes;
            anim->channel.pose_b = cursor;
            cursor_bytes += pose_aligned;
            cursor = cursor_bytes;
            anim->channel.pose_out = cursor;
            cursor_bytes += pose_bytes;
            anim->channel.flags = preset_id;
            anim->channel.pose_byte_size = (s16)pose_bytes;
            cursor = cursor_bytes;
            anim->channel.bone_models = cursor;
            cursor_bytes += models_bytes;
            cursor = cursor_bytes;
            anim->bone_starts = cursor;
            cursor_bytes += bounds_bytes;
            cursor = cursor_bytes;
            anim->bone_ends = cursor;
        }

        channel = &anim->channel;
        channel->bone_count = (u8)bone_count;

        {
            s32 i;
            for (i = 0; i < bone_count; i++) {
                anim->bone_starts[i] = actor->pos;
                anim->bone_ends[i] = actor->pos;
            }
        }

        actor->bounding_radius = Math_SqrtfSafe(3.0f);
        channel->frame_speed = 0.0f;
        channel->current_clip_id = -1;
        channel->queued_clip_id = 0;
        channel->last_event_frame = -1;
        channel->override_start_frame = -1;
        channel->override_end_frame = -1;
        channel->sound_cooldown = 0;
        channel->keyframe_dist = 0.0f;
        channel->keyframe_table = NULL;
        channel->event_stream = NULL;
        channel->target_speed = 0.0f;
        channel->playback_rate = 1.0f;
        channel->blend_step = 0.125f;
        channel->frame_phase = 0.0f;
        channel->blend_factor = 0.0f;
        channel->blend_rate = 0.0f;
        channel->root_move_scale_x = 1.0f;
        channel->root_move_scale_y = 1.0f;
        channel->root_move_scale_z = 1.0f;
        channel->aim_yaw[0] = 0;
        channel->aim_yaw[1] = 0;
        channel->aim_pitch[0] = 0;
        channel->aim_pitch[1] = 0;
        channel->facing_pitch = 0;
        channel->facing_yaw = (s16)(s32)actor->rot.y;
        channel->flags = (channel->flags & ANIM_FLAG_STORAGE_MASK) | 0x8010;

        if (skel_descs[skel_id].has_positions == 0) {
            Anim_CrossfadePoseToFrame(actor, ANIM_DEFAULT_CLIP_ID, 0);
        } else {
            s32 word_count = channel->pose_byte_size >> 2;
            s32 *pose_words = channel->pose_a->words;
            s32 w;

            for (w = 0; w < word_count; w++) {
                pose_words[w - 2] = 0;
            }
        }

        Anim_CopyPoseWords(channel->pose_b, channel->pose_a, (u32)channel->pose_byte_size);
        Anim_CopyPoseWords(channel->pose_out, channel->pose_a, (u32)channel->pose_byte_size);

        {
            void *raw_pose_b = channel->pose_b->words;
            Vec3f *root_pos = raw_pose_b;

            channel->prev_root_pos.x = 0.0f;
            channel->prev_root_pos.y = 0.0f;
            channel->prev_root_pos.z = 0.0f;
            channel->character_id = (u8)character_id;
            channel->skeleton_id = (u8)skel_id;
            channel->root_y_with_bias = root_pos->y + kConstFloat_Boot_E4D8;
        }

        {
            WeaponRegistrySlot *reg_slot = Anim_FindWeaponRegistrySlot((u8)character_id);

            WeaponRegistry_TouchActiveSlot();
            if (reg_slot->flags & 0x40) {
                channel->flags |= ANIM_FLAG_FEMALE_RIG;
            }
        }

        {
            s16 base_part = *char_descs[character_id].body_part_type;
            SkeletonBone *bones = Anim_LoadSkeletonEntry(skel_id);

            if (AnimBank_IsSlotLoaded(base_part) != 0) {
                s32 head_swap_flag;
                s32 i = 0;

                while (bones[i].bone_idx >= 0) {
                    s32 resolved_clip = base_part;
                    s32 resolved_var = char_descs[character_id].default_variants[i];

                    Anim_ResolveCharacterClip(&resolved_clip, &resolved_var, (s8)i, actor);
                    if (resolved_clip != -1) {
                        channel->bone_models[i] =
                            (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry((s16)resolved_var, (s16)resolved_clip));
                    } else {
                        channel->bone_models[i] = NULL;
                    }
                    i++;
                }

                head_swap_flag = (gAnim_InitActorRig_Buffer[0] == 0) ? flags : 0;
                if (head_swap_flag != 0 && (u32)(base_part - 0x2B) < 0x5EU) {
                    void *raw_ptrs = &gAnim_InitActorRig_Block_1;
                    s16 **char_ptrs = raw_ptrs;
                    void *raw_swaps = &gAnim_InitActorRig_Block_2;
                    AnimHeadSwapEntry *swaps = raw_swaps;

                    while (*char_ptrs != NULL) {
                        s16 *cur_id = *char_ptrs;

                        char_ptrs++;
                        if (*cur_id == base_part) {
                            s32 variant_count = 1;
                            s32 pick = head_swap_flag;

                            swaps++;
                            while (swaps->bone_idx == 0xE) {
                                variant_count++;
                                swaps++;
                            }

                            if (head_swap_flag < 0) {
                                pick = (s32)TwineRandom_Range((u32)(variant_count + 1));
                            }

                            if (pick != 0) {
                                AnimHeadSwapEntry *chosen = swaps - pick;
                                s16 chosen_sub = chosen->variant_id;

                                channel->bone_models[0xE] =
                                    (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry(chosen->model_sub, base_part));
                                while (swaps->bone_idx >= 0) {
                                    if (swaps->variant_id == chosen_sub) {
                                        channel->bone_models[swaps->bone_idx] =
                                            (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry(swaps->model_sub, base_part));
                                    }
                                    swaps++;
                                }
                            }
                            break;
                        }
                        while (swaps->bone_idx >= 0) {
                            swaps++;
                        }
                        {
                            void *raw_after = swaps;
                            s16 *after_sentinel = raw_after;
                            after_sentinel++;
                            raw_after = after_sentinel;
                            swaps = raw_after;
                        }
                    }
                }
            } else {
                s32 i = 0;

                while (bones[i].bone_idx >= 0) {
                    channel->bone_models[i] = NULL;
                    i++;
                }
            }
            result = 1;
        }
    }

    gAnim_InitSystem_Flag = 0;
    return result;
}

s32 Anim_FilterClipForCharacter(void *actor_ptr, s32 clip_id) {
    Actor *actor = actor_ptr;
    s32 mapped_clip = clip_id;
    s32 allow_bank_remap = 1;

    if ((actor->anim->channel.flags & ANIM_FLAG_FEMALE_RIG) && gStageMenu_BootConfig == 0) {
        allow_bank_remap = 0;
        switch ((AnimFemaleRemapClipId)mapped_clip) {
            case ANIM_CLIP_IDLE_STAND:
            case ANIM_CLIP_RUN_FORWARD:
                mapped_clip = 0x2FA;
                break;
            case ANIM_CLIP_WALK_READY:
            case ANIM_CLIP_WALK_FORWARD:
                mapped_clip = 0x2FB;
                break;
            case ANIM_CLIP_PATROL_A:
            case ANIM_CLIP_PATROL_B:
            case ANIM_CLIP_ALERT_A:
            case ANIM_CLIP_ALERT_B:
            case ANIM_CLIP_ALERT_C:
            case ANIM_CLIP_ALERT_D:
            case ANIM_CLIP_GUARD_A:
            case ANIM_CLIP_GUARD_B:
            case ANIM_CLIP_COMBAT_ALT:
                mapped_clip = 0x2FC;
                break;
            case ANIM_CLIP_REACT_A:
                mapped_clip = 0x20B;
                break;
            case ANIM_CLIP_REACT_B:
                mapped_clip = 0x20C;
                break;
            case ANIM_CLIP_POSE_HOLD:
                mapped_clip = 0x302;
                break;
            case ANIM_CLIP_CUTSCENE_A:
                mapped_clip = 0x304;
                break;
            case ANIM_CLIP_CUTSCENE_B:
                mapped_clip = 0x305;
                break;
            case ANIM_CLIP_CUTSCENE_C:
                mapped_clip = 0x306;
                break;
            default:
                allow_bank_remap = 1;
                break;
        }
    }

    if (allow_bank_remap != 0) {
        AnimChannelState *channel = &actor->anim->channel;

        if (!(channel->flags & ANIM_FLAG_NO_BANK_REMAP)) {
            void *raw_models = &gAnim_AdvanceActorPose_Block_7;
            AnimProfileModelField *models = raw_models;
            u8 bank_idx = models[actor->anim->profile_id].anim_bank_idx;

            if ((u32)(mapped_clip - 1) < 0x14CU) {
                if (bank_idx == 5) {
                    bank_idx = 2;
                }
                mapped_clip = (mapped_clip - ((mapped_clip - 2) % 5)) + bank_idx;
            } else if ((u32)(mapped_clip - 0x14C) < 0x68U) {
                mapped_clip = (mapped_clip - ((mapped_clip - 0x14D) % 6)) + bank_idx;
            }
        }
    }

    return mapped_clip;
}

s32 Anim_StartActorClip(void *actor_ptr, s16 clip_id) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;
    void *raw_scripts = &gAnim_StartActorClip_Block;
    AnimScriptPtrTable *scripts = raw_scripts;

    channel->queued_clip_id = 0;
    if (channel->current_clip_id == clip_id) {
        return 0;
    }

    channel->current_clip_id = clip_id;
    channel->script_pc = scripts->scripts[Anim_FilterClipForCharacter(actor, clip_id)];
    channel->flags = (channel->flags & ~(ANIM_FLAG_REVERSE | ANIM_FLAG_PAUSED)) | ANIM_FLAG_FORCE_FIRST_TICK;
    channel->event_stream = NULL;
    channel->delay_counter = 0;
    channel->keyframe_table = NULL;
    return 1;
}

void Anim_ResetAndSetQueuedClip(void *actor_ptr, s16 clip_id, s16 queued_clip) {
    Actor *actor = actor_ptr;

    Anim_ForceStartActorClip(actor, clip_id);
    actor->anim->channel.queued_clip_id = queued_clip;
}

void Anim_StartClipWithQueue(void *actor_ptr, s16 clip_id, s16 queued_clip) {
    Actor *actor = actor_ptr;

    if (Anim_StartActorClip(actor, clip_id) != 0) {
        actor->anim->channel.queued_clip_id = queued_clip;
    }
}

s32 Anim_StartLoopingClip(void *actor_ptr, s16 clip_id) {
    Actor *actor = actor_ptr;

    if (Anim_StartActorClip(actor, clip_id) == 0) {
        return 0;
    }
    actor->anim->channel.flags |= ANIM_FLAG_REVERSE;
    return 1;
}

s32 TwineSessionRecord_ResetAndUpdate(void *session) {
    TwineSessionRecord *record = session;

    record->detail->reset_value = 0;
    return Anim_StartActorClip(session, 0);
}

void Anim_RestartLoopingClip(void *actor_ptr) {
    Actor *actor = actor_ptr;

    actor->anim->channel.current_clip_id = 0;
    Anim_StartLoopingClip(actor, 0);
}

s32 Anim_StartIndexedClip(void *actor_ptr, s32 table_idx, void *rot_vec_ptr) {
    Actor *actor = actor_ptr;
    Vec3f *rot_vec = rot_vec_ptr;
    void *raw_entries = &gAnim_StartIndexedClip_Block;
    AnimIndexedClipEntry *entries = raw_entries;
    void *raw_stage = (OpaquePtr)(uintptr_t)(u32)(gAi_WorldRootPtr);
    StageMetadata *stage = raw_stage;
    s32 stage_id = stage->stage_id;
    s32 i;

    for (i = 0; i < 0x1B; i++) {
        u16 key = entries[i].key;

        if ((key >> 9) == stage_id && ((key >> 1) & 0xFF) == table_idx) {
            u16 flag_bit = (u16)((entries[i].flags >> 13) & 1U);

            if (actor->model_flags & 0x20) {
                if (flag_bit == 0) {
                    return 0;
                }
            } else {
                if (flag_bit != 0) {
                    return 0;
                }
            }

            Anim_ForceStartActorClip(actor, entries[i].clip_id);
            actor->rot = *rot_vec;
            return 1;
        }
    }

    return 0;
}

void Anim_ReplayCurrentClip(void *actor_ptr) {
    Actor *actor = actor_ptr;
    s16 clip_id = actor->anim->channel.current_clip_id;

    if (clip_id != 0) {
        Anim_ForceStartActorClip(actor, clip_id);
    }
}

void Anim_SetActorPlaybackFlags(void *actor_ptr, s32 flags) {
    Actor *actor = actor_ptr;

    actor->anim->channel.on_end.raw = flags;
}

s32 Anim_IsActorClipPlaying(void *actor_ptr) {
    Actor *actor = actor_ptr;
    AnimChannelState *channel = &actor->anim->channel;

    if (channel->script_pc != NULL && !(channel->flags & ANIM_FLAG_PAUSED)) {
        channel->frame_speed = -channel->frame_speed;
        return 1;
    }
    return 0;
}
