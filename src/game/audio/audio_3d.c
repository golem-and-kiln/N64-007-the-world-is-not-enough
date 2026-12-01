/* Modular unit audio/audio_3d: Audio3D_ComputeListenerSpatialMix, Audio3D_ApplyEmitterMixToVoice, Audio3D_UpdateEmitterTransform and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void Audio3D_ComputeListenerSpatialMix(void *emitter, f32 *out_vol, f32 *out_pitch, f32 *out_pan, f32 *out_reverb, f32 *out_doppler) {
    Audio3DEmitter *e = emitter;
    Audio3DListener *listener = Audio_Get3DListenerHead();
    f32 sum_x = 0.0f;
    f32 sum_y = 0.0f;
    f32 sum_z = 0.0f;
    s32 count = 0;

    *out_vol = 0.0f;
    *out_pitch = 1.0f;
    while (listener != NULL) {
        f32 dx = e->pos.x - listener->pos.x;
        f32 dy = e->pos.y - listener->pos.y;
        f32 dz = e->pos.z - listener->pos.z;
        f32 dist = (f32)sqrtf((dx * dx) + (dy * dy) + (dz * dz));

        if (dist <= e->max_dist) {
            f32 t = dist / e->max_dist;
            f32 rolloff = e->rolloff;
            f32 atten = e->min_vol + ((e->max_vol - e->min_vol) * (1.0f - (((1.0f - rolloff) * t) + (rolloff * t * t))));

            *out_vol += listener->master_gain * atten;
            if ((e->flags & 0x80000U) == 0U) {
                if (((e->flags & 8U) != 0U) || ((listener->flags & 1U) != 0U)) {
                    f32 vx = listener->vel.x - e->vel.x;
                    f32 vy = listener->vel.y - e->vel.y;
                    f32 vz = listener->vel.z - e->vel.z;
                    f32 rel_speed = (f32)sqrtf((vx * vx) + (vy * vy) + (vz * vz));

                    if (rel_speed > 0.0f) {
                        f32 ndx = (e->pos.x + (e->vel.x * AUDIO_FRAME_DT_SEC)) - (listener->pos.x + (listener->vel.x * AUDIO_FRAME_DT_SEC));
                        f32 ndy = (e->pos.y + (e->vel.y * AUDIO_FRAME_DT_SEC)) - (listener->pos.y + (listener->vel.y * AUDIO_FRAME_DT_SEC));
                        f32 ndz = (e->pos.z + (e->vel.z * AUDIO_FRAME_DT_SEC)) - (listener->pos.z + (listener->vel.z * AUDIO_FRAME_DT_SEC));
                        f32 next_dist = (f32)sqrtf((ndx * ndx) + (ndy * ndy) + (ndz * ndz));
                        f32 denom = (next_dist < dist) ? (listener->doppler_speed - rel_speed) : (listener->doppler_speed + rel_speed);

                        *out_pitch = listener->doppler_speed / denom;
                    }
                }
                if (dist != 0.0f) {
                    Vec3f local_pos;
                    f64 z_contrib;

                    AudioMath_TransformPoint3x4(&listener->inv_mtx, &e->pos, &local_pos);
                    if (local_pos.z >= 0.0f) {
                        z_contrib = (local_pos.z < listener->front_scale) ? (f64)(local_pos.z / listener->front_scale) : 1.0;
                    } else {
                        z_contrib = (-listener->back_scale < local_pos.z) ? (f64)(local_pos.z / listener->back_scale) : -1.0;
                    }
                    sum_z = (f32)((f64)sum_z + z_contrib);
                    if (((f64)local_pos.x != 0.0) || ((f64)local_pos.y != 0.0) || (local_pos.z != 0.0f)) {
                        AudioMath_NormalizeVec3(&local_pos);
                    }
                    sum_x += local_pos.x;
                    sum_y += local_pos.y;
                }
            }
        }
        listener = listener->next;
        count++;
    }
    if (count != 0) {
        f32 inv_count = (f32)(u32)count;

        *out_pan = sum_x / inv_count;
        *out_reverb = sum_y / inv_count;
        *out_doppler = sum_z / inv_count;
    }
}

void Audio3D_ApplyEmitterMixToVoice(void *emitter, f32 volume, f32 pitch_scale, f32 pan, f32 reverb) {
    Audio3DEmitter *e = emitter;
    s32 voice_handle = e->voice_handle;
    f32 vol_f;
    u32 vol_u8;
    f32 pan_f;
    u32 pan_u8;
    f32 sur_f;
    u32 sur_u8;
    f32 pitch_f;
    u32 pitch_u16;

    vol_f = ((e->flags & 0x100000U) != 0U) ? (e->fade_in_gain * volume * 127.0f) : (volume * 127.0f);
    if (vol_f >= AUDIO_S32_OVERFLOW_F32) {
        vol_u8 = (u32)((s32)(vol_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U) & 0xFFU;
    } else {
        vol_u8 = (u32)(s32)vol_f & 0xFFU;
    }
    if (vol_u8 >= 0x80U) {
        vol_u8 = 0x7FU;
    }
    AudioVoice_SetVolume((u32)voice_handle, (s32)vol_u8);

    pan_f = (pitch_scale + 1.0f) * 64.0f;
    if (pan_f >= AUDIO_S32_OVERFLOW_F32) {
        pan_u8 = (u32)((s32)(pan_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U) & 0xFFU;
    } else {
        pan_u8 = (u32)(s32)pan_f & 0xFFU;
    }
    if (pan_u8 >= 0x80U) {
        pan_u8 = 0x7FU;
    }
    AudioVoice_SetPan((u32)voice_handle, (s32)pan_u8);

    sur_f = (1.0f - pan) * 64.0f;
    if (sur_f >= AUDIO_S32_OVERFLOW_F32) {
        sur_u8 = (u32)((s32)(sur_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U) & 0xFFU;
    } else {
        sur_u8 = (u32)(s32)sur_f & 0xFFU;
    }
    if (sur_u8 >= 0x80U) {
        sur_u8 = 0x7FU;
    }
    AudioVoice_SetSurroundPan((u32)voice_handle, (s32)sur_u8);

    pitch_f = reverb * 8192.0f;
    if (pitch_f >= AUDIO_S32_OVERFLOW_F32) {
        pitch_u16 = (u32)((s32)(pitch_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U);
    } else {
        pitch_u16 = (u32)(s32)pitch_f;
    }
    if (pitch_u16 >= 0x4000U) {
        pitch_u16 = 0x3FFFU;
    }
    AudioVoice_SetPitchScale((u32)voice_handle, (s32)(pitch_u16 & 0xFFFFU));
}

s32 Audio3D_UpdateEmitterTransform(void *emitter, void *pos, void *vel, s32 max_vol) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = emitter;
        Vec3f *p = pos;
        Vec3f *v = vel;
        f32 scaled_vol = (f32)(max_vol & 0xFF) * AUDIO_VOL_BYTE_INV_SCALE;

        TwineEngineLock_Acquire();
        e->pos = *p;
        e->vel = *v;
        e->max_vol = scaled_vol;
        if (scaled_vol < e->min_vol) {
            e->min_vol = scaled_vol;
        }
        TwineEngineLock_Release();
        return 1;
    }
    return 0;
}

s32 Audio3D_IsEmitterActive(void *emitter) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = emitter;

        return (s32)(e->flags & 1U);
    }
    return 0;
}

s32 Audio3D_StartEmitterOneShot(void *emitter, void *pos, void *vel, f32 min_dist, f32 max_dist, s32 sfx_id, u16 priority, u8 vol, u8 group_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = (emitter != NULL) ? emitter : Audio_Get3DScratchEmitter();
        Vec3f *p = pos;
        Vec3f *v = vel;

        TwineEngineLock_Acquire();
        e->flags = (u32)sfx_id;
        e->pos = *p;
        e->vel = *v;
        e->max_dist = min_dist;
        e->sfx_id = priority;
        e->rolloff = max_dist;
        e->group_priority_id = (s32)((u32)priority | 0x80000000U);
        e->max_vol = (f32)vol * AUDIO_VOL_BYTE_INV_SCALE;
        e->min_vol = (f32)group_id * AUDIO_VOL_BYTE_INV_SCALE;
        if (emitter == NULL) {
            f32 out_vol;
            f32 out_pitch;
            f32 out_pan;
            f32 out_reverb;
            f32 out_doppler;

            Audio3D_ComputeListenerSpatialMix(e, &out_vol, &out_pitch, &out_pan, &out_reverb, &out_doppler);
            if (out_vol != 0.0f) {
                s32 voice_handle = AudioApi_PlaySfxId((s32)e->sfx_id, 0x7F, 0x40);

                e->voice_handle = voice_handle;
                if (voice_handle != -1) {
                    Audio3D_ApplyEmitterMixToVoice(e, out_vol, out_pan, out_doppler, out_pitch);
                    TwineEngineLock_Release();
                    return e->voice_handle;
                }
            }
        } else {
            Audio3DEmitter *head = Audio_Get3DEmitterHead();

            e->next = head;
            if (head != NULL) {
                head->prev = e;
            }
            e->voice_handle = -1;
            e->prev = NULL;
            Audio_Set3DEmitterHead(e);
            e->wait_frames = 0U;
            e->flags |= 0x30000U;
        }
        TwineEngineLock_Release();
    }
    return -1;
}

s32 Audio3D_StartEmitterLoop(void *emitter, void *pos, void *vel, f32 min_dist, f32 max_dist, s32 sfx_id, u16 priority, u16 duration, u8 vol, u8 group_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = (emitter != NULL) ? emitter : Audio_Get3DScratchEmitter();
        Vec3f *p = pos;
        Vec3f *v = vel;

        TwineEngineLock_Acquire();
        e->flags = (u32)sfx_id;
        e->pos = *p;
        e->vel = *v;
        e->max_dist = min_dist;
        e->sfx_id = priority;
        e->rolloff = max_dist;
        e->group_priority_id = (s32)duration;
        e->max_vol = (f32)vol * AUDIO_VOL_BYTE_INV_SCALE;
        e->min_vol = (f32)group_id * AUDIO_VOL_BYTE_INV_SCALE;
        if (emitter == NULL) {
            f32 out_vol;
            f32 out_pitch;
            f32 out_pan;
            f32 out_reverb;
            f32 out_doppler;

            Audio3D_ComputeListenerSpatialMix(e, &out_vol, &out_pitch, &out_pan, &out_reverb, &out_doppler);
            if (out_vol != 0.0f) {
                s32 voice_handle = AudioApi_PlaySfxId((s32)e->sfx_id, 0x7F, 0x40);

                e->voice_handle = voice_handle;
                if (voice_handle != -1) {
                    Audio3D_ApplyEmitterMixToVoice(e, out_vol, out_pan, out_doppler, out_pitch);
                    TwineEngineLock_Release();
                    return e->voice_handle;
                }
            }
        } else {
            Audio3DEmitter *head = Audio_Get3DEmitterHead();

            e->next = head;
            if (head != NULL) {
                head->prev = e;
            }
            e->voice_handle = -1;
            e->prev = NULL;
            Audio_Set3DEmitterHead(e);
            e->wait_frames = 0U;
            e->flags |= 0x30000U;
        }
        TwineEngineLock_Release();
    }
    return -1;
}

s32 Audio3D_StopEmitter(void *emitter) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = emitter;
        s32 voice_handle;

        TwineEngineLock_Acquire();
        if (e->next != NULL) {
            e->next->prev = e->prev;
        }
        if (e->prev != NULL) {
            e->prev->next = e->next;
        } else {
            Audio_Set3DEmitterHead(e->next);
        }
        voice_handle = e->voice_handle;
        e->flags &= 0xFFFFU;
        if (voice_handle != -1) {
            AudioVoice_StopByHandle((u32)voice_handle);
        }
        TwineEngineLock_Release();
        return 1;
    }
    return 0;
}

s32 Audio3D_GetEmitterVoiceHandle(void *emitter) {
    s32 handle = -1;

    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DEmitter *e = emitter;

        TwineEngineLock_Acquire();
        if ((e->flags & 0x10000U) != 0U) {
            handle = e->voice_handle;
        }
        TwineEngineLock_Release();
    }
    return handle;
}

void Audio3D_StopAllEmitters(void) {
    Audio3DEmitter *cur = Audio_Get3DEmitterHead();

    while (cur != NULL) {
        Audio3DEmitter *next = cur->next;

        if (AudioDriver_IsInitializedFlag() != 0U) {
            s32 voice_handle;

            TwineEngineLock_Acquire();
            if (cur->next != NULL) {
                cur->next->prev = cur->prev;
            }
            if (cur->prev != NULL) {
                cur->prev->next = cur->next;
            } else {
                Audio_Set3DEmitterHead(cur->next);
            }
            voice_handle = cur->voice_handle;
            cur->flags &= 0xFFFFU;
            if (voice_handle != -1) {
                AudioVoice_StopByHandle((u32)voice_handle);
            }
            TwineEngineLock_Release();
        }
        cur = next;
    }
}

s32 Audio3D_AddListener(void *listener, void *pos, void *forward, void *up, void *vel, u8 flags) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DListener *l = listener;
        Vec3f *p = pos;
        Vec3f *fwd = forward;
        Vec3f *up_v = up;
        Vec3f *vel_v = vel;
        AudioMatrix3x4 mtx;

        TwineEngineLock_Acquire();
        l->pos = *p;
        l->vel = *fwd;
        l->up = *up_v;
        l->neg_forward.x = -vel_v->x;
        l->neg_forward.y = -vel_v->y;
        l->neg_forward.z = -vel_v->z;
        AudioMath_CrossProductVec3(&l->right, &l->neg_forward, &l->up);
        mtx.rot[0][0] = l->right.x;
        mtx.rot[1][0] = l->right.y;
        mtx.rot[2][0] = l->right.z;
        mtx.rot[0][1] = l->neg_forward.x;
        mtx.rot[1][1] = l->neg_forward.y;
        mtx.rot[2][1] = l->neg_forward.z;
        mtx.rot[0][2] = l->up.x;
        mtx.rot[1][2] = l->up.y;
        mtx.rot[2][2] = l->up.z;
        mtx.trans = l->pos;
        AudioMath_InvertRigidMatrix3x4(&l->inv_mtx, &mtx);
        l->master_gain = (f32)flags * AUDIO_VOL_BYTE_INV_SCALE;
        TwineEngineLock_Release();
        return 1;
    }
    return 0;
}

s32 Audio3D_AddListenerWithCone(void *listener, void *pos, void *forward, void *up, void *vel, f32 inner_angle, f32 outer_angle, f32 outer_gain, s32 cone_flags, u8 flags) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DListener *l = listener;
        Audio3DListener *head;
        Vec3f *p = pos;
        Vec3f *fwd = forward;
        Vec3f *up_v = up;
        Vec3f *vel_v = vel;
        AudioMatrix3x4 mtx;

        TwineEngineLock_Acquire();
        head = Audio_Get3DListenerHead();
        l->next = head;
        if (head != NULL) {
            head->prev = l;
        }
        l->prev = NULL;
        Audio_Set3DListenerHead(l);
        l->pos = *p;
        l->vel = *fwd;
        l->up = *up_v;
        l->neg_forward.x = -vel_v->x;
        l->neg_forward.y = -vel_v->y;
        l->neg_forward.z = -vel_v->z;
        l->front_scale = inner_angle;
        l->back_scale = outer_angle;
        l->doppler_speed = outer_gain;
        AudioMath_CrossProductVec3(&l->right, &l->neg_forward, &l->up);
        mtx.rot[0][0] = l->right.x;
        mtx.rot[1][0] = l->right.y;
        mtx.rot[2][0] = l->right.z;
        mtx.rot[0][1] = l->neg_forward.x;
        mtx.rot[1][1] = l->neg_forward.y;
        mtx.rot[2][1] = l->neg_forward.z;
        mtx.rot[0][2] = l->up.x;
        mtx.rot[1][2] = l->up.y;
        mtx.rot[2][2] = l->up.z;
        mtx.trans = l->pos;
        AudioMath_InvertRigidMatrix3x4(&l->inv_mtx, &mtx);
        l->flags = (u32)cone_flags;
        l->master_gain = (f32)flags * AUDIO_VOL_BYTE_INV_SCALE;
        TwineEngineLock_Release();
        return 1;
    }
    return 0;
}

s32 Audio3D_RemoveListener(void *listener) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio3DListener *l = listener;

        TwineEngineLock_Acquire();
        if (l->next != NULL) {
            l->next->prev = l->prev;
        }
        if (l->prev != NULL) {
            l->prev->next = l->next;
        } else {
            Audio_Set3DListenerHead(l->next);
        }
        TwineEngineLock_Release();
        return 1;
    }
    return 0;
}

void Audio3D_AddPendingStopVoice(void *emitter, f32 attenuation) {
    Audio3DEmitter *e = emitter;
    Audio3DGroup *groups = Audio_Get3DGroupTable();
    Audio3DPendingStop *pool = Audio_Get3DPendingPool();
    s32 grp_count = (s32)gAudio3D_AddPendingStopVoice_Buffer[0];
    s32 idx;
    Audio3DPendingStop *cur;
    Audio3DPendingStop *prev;
    Audio3DPendingStop *node;

    for (idx = 0; idx < grp_count; idx++) {
        if (e->group_priority_id == groups[idx].group_id) {
            break;
        }
    }
    if (idx == grp_count) {
        groups[idx].ranked_head = NULL;
        groups[idx].pending_stop_head = NULL;
        gAudio3D_AddPendingStopVoice_Buffer[0] = (u8)(grp_count + 1);
        groups[idx].group_id = e->group_priority_id;
    }
    cur = groups[idx].pending_stop_head;
    prev = NULL;
    while ((cur != NULL) && !(attenuation < cur->attenuation)) {
        prev = cur;
        cur = cur->next;
    }
    node = &pool[gAudio3D_UpdateAllEmitters_Buffer_2[0]];
    if (prev == NULL) {
        groups[idx].pending_stop_head = node;
    } else {
        prev->next = node;
    }
    node->next = cur;
    node->emitter = e;
    node->attenuation = attenuation;
    gAudio3D_UpdateAllEmitters_Buffer_2[0] += 1U;
}

s32 Audio3D_InsertRankedEmitter(void *emitter, f32 score, f32 vol, f32 pitch, f32 pan, f32 reverb) {
    Audio3DEmitter *e = emitter;
    Audio3DGroup *groups = Audio_Get3DGroupTable();
    Audio3DRankedEmitter *pool = Audio_Get3DRankedPool();
    s32 grp_count = (s32)gAudio3D_AddPendingStopVoice_Buffer[0];
    s32 idx;
    Audio3DRankedEmitter *node;

    for (idx = 0; idx < grp_count; idx++) {
        if (e->group_priority_id == groups[idx].group_id) {
            break;
        }
    }
    if (idx == grp_count) {
        if (idx == AUDIO_MAX_3D_GROUPS) {
            return 0;
        }
        groups[idx].ranked_head = NULL;
        groups[idx].pending_stop_head = NULL;
        gAudio3D_AddPendingStopVoice_Buffer[0] = (u8)(grp_count + 1);
        groups[idx].group_id = e->group_priority_id;
    }
    if (gAudio3D_UpdateAllEmitters_Buffer_1[0] == AUDIO_MAX_3D_RANKED) {
        return 0;
    }
    node = &pool[gAudio3D_UpdateAllEmitters_Buffer_1[0]];
    if (groups[idx].ranked_head != NULL) {
        Audio3DRankedEmitter *cur = groups[idx].ranked_head;

        while ((cur->next != NULL) && !(cur->vol < score)) {
            cur = cur->next;
        }
        node->next = cur->next;
        cur->next = node;
    } else {
        node->next = NULL;
        groups[idx].ranked_head = node;
    }
    node->emitter = e;
    node->pitch = reverb;
    node->pan = vol;
    node->reverb = pitch;
    node->doppler = pan;
    node->vol = score;
    gAudio3D_UpdateAllEmitters_Buffer_1[0] += 1U;
    return 1;
}

void Audio3D_FlushPendingEmitterMix(void) {
    Audio3DGroup *groups = Audio_Get3DGroupTable();
    s32 grp_count = (s32)gAudio3D_AddPendingStopVoice_Buffer[0];
    s32 i;

    for (i = 0; i < grp_count; i++) {
        Audio3DRankedEmitter *ranked = groups[i].ranked_head;

        while (ranked != NULL) {
            Audio3DPendingStop *pending = groups[i].pending_stop_head;
            s32 should_play = 1;

            if (pending != NULL) {
                f32 delta = ranked->vol - pending->attenuation;

                if (delta <= 0.08f) {
                    should_play = 0;
                } else if (delta <= 0.15f) {
                    ranked->emitter->wait_frames += 1U;
                    if (ranked->emitter->wait_frames < 0x14U) {
                        should_play = 0;
                    }
                } else {
                    ranked->emitter->wait_frames = 0U;
                }
            }
            if (should_play) {
                Audio3DEmitter *e = ranked->emitter;
                s32 voice_handle = AudioSfx_PlayMappedId((s32)e->sfx_id, 0x7F, 0x40);

                e->voice_handle = voice_handle;
                if (voice_handle == -1) {
                    if ((e->flags & 2U) == 0U) {
                        e->flags = (e->flags | 0x40000U) & ~0x20000U;
                    }
                } else {
                    e->fade_in_gain = 0.0f;
                    e->flags |= 0x100000U;
                    Audio3D_ApplyEmitterMixToVoice(e, ranked->vol, ranked->pan, ranked->doppler, ranked->pitch);
                    e->flags &= ~0x20000U;
                    if (groups[i].pending_stop_head != NULL) {
                        groups[i].pending_stop_head = groups[i].pending_stop_head->next;
                    }
                }
            }
            ranked = ranked->next;
        }
    }
}

void Audio3D_UpdateAllEmitters(void) {
    Audio3DEmitter *cur = Audio_Get3DEmitterHead();

    gAudio3D_AddPendingStopVoice_Buffer[0] = 0U;
    gAudio3D_UpdateAllEmitters_Buffer_1[0] = 0U;
    gAudio3D_UpdateAllEmitters_Buffer_2[0] = 0U;
    while (cur != NULL) {
        Audio3DEmitter *next = cur->next;

        if ((cur->flags & 0x40000U) != 0U) {
            s32 voice_handle;

            if (next != NULL) {
                next->prev = cur->prev;
            }
            if (cur->prev != NULL) {
                cur->prev->next = next;
            } else {
                Audio_Set3DEmitterHead(next);
            }
            voice_handle = cur->voice_handle;
            cur->flags &= 0xFFFFU;
            if (voice_handle != -1) {
                AudioVoice_StopByHandle((u32)voice_handle);
            }
        } else {
            f32 out_vol = 0.0f;
            f32 out_pitch = 1.0f;
            f32 out_pan = 0.0f;
            f32 out_reverb = 0.0f;
            f32 out_doppler = 0.0f;

            if ((cur->flags & 0x20001U) != 0U) {
                Audio3D_ComputeListenerSpatialMix(cur, &out_vol, &out_pitch, &out_pan, &out_reverb, &out_doppler);
            }
            if ((cur->flags & 0x80000U) == 0U) {
                s32 skip_active_check = 0;

                if ((cur->flags & 0x20000U) != 0U) {
                    if ((out_vol == 0.0f) && ((cur->flags & 4U) != 0U)) {
                        cur->flags = (cur->flags | 0x80000U) & ~0x20000U;
                        skip_active_check = 1;
                    } else if ((cur->flags & 1U) != 0U) {
                        if ((Audio3D_InsertRankedEmitter(cur, out_vol, out_pan, out_reverb, out_doppler, out_pitch) & 0xFF) != 0) {
                            skip_active_check = 1;
                        }
                    } else {
                        cur->voice_handle = AudioSfx_PlayMappedId((s32)cur->sfx_id, 0x7F, 0x40);
                        if (cur->voice_handle == -1) {
                            if ((cur->flags & 2U) == 0U) {
                                cur->flags = (cur->flags | 0x40000U) & ~0x20000U;
                                skip_active_check = 1;
                            }
                        } else {
                            skip_active_check = 1;
                        }
                    }
                } else {
                    cur->voice_handle = AudioApi_ValidateVoiceHandle(cur->voice_handle);
                    if (cur->voice_handle == -1) {
                        cur->flags |= ((cur->flags & 2U) != 0U) ? 0x20000U : 0x40000U;
                    }
                }
                if (!skip_active_check || (cur->voice_handle != -1)) {
                    if (cur->voice_handle != -1) {
                        if ((cur->flags & 1U) != 0U) {
                            Audio3D_AddPendingStopVoice(cur, out_vol);
                        }
                        if ((out_vol == 0.0f) && ((cur->flags & 4U) != 0U)) {
                            AudioVoice_StopByHandle((u32)cur->voice_handle);
                            cur->voice_handle = -1;
                            cur->flags |= ((cur->flags & 2U) != 0U) ? 0x80000U : 0x40000U;
                        } else {
                            Audio3D_ApplyEmitterMixToVoice(cur, out_vol, out_pan, out_doppler, out_pitch);
                        }
                    }
                    if ((cur->flags & 0x100000U) != 0U) {
                        cur->fade_in_gain += 0.3f;
                        if (cur->fade_in_gain >= 1.0f) {
                            cur->flags &= ~0x100000U;
                        }
                    }
                }
            } else if (out_vol != 0.0f) {
                cur->flags = (cur->flags & ~0x80000U) | 0x20000U;
            }
        }
        cur = next;
    }
    Audio3D_FlushPendingEmitterMix();
}

void Audio3D_ClearEmittersAndListeners(void) {
    Audio_Set3DEmitterHead(NULL);
    Audio_Set3DListenerHead(NULL);
}
