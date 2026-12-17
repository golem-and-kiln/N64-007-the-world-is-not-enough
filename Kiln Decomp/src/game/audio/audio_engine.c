/* Modular unit audio/audio_engine: AudioEngine_TickVoices, AudioEngine_StepFrame, AudioEngine_InitStateTables and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioEngine_TickVoices(void) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    AudioBusState *buses = Audio_GetBusTable();
    u8 *track_vols = Audio_GetTrackVolumeTable();
    s32 voice_count = (s32)gAudioVoice_TriggerNote_Buffer[0];
    s32 idx;

    for (idx = 0; idx < voice_count; idx++) {
        AudioVoiceState *v = &voices[idx];
        s32 is_active = (v->active_or_cmd != 0);

        if (is_active) {
            AudioSeqCmd_ExecuteBytecode(v);
        } else {
            is_active = ((TwineChannelTable_IsActive(idx) & 0xFF) != 0);
        }

        if (is_active && (v->paused == 0U)) {
            s32 sub;
            s32 pitch_fixed;
            u32 bend_val;
            s32 vol_q16;
            s32 pan_q16;
            s32 sur_q16;
            s32 rev_q16;
            s32 master_bus_idx;
            u8 ch_id;

            for (sub = 0; sub < 2; sub++) {
                u32 period = v->lfo[sub].period;

                if (period != 0U) {
                    u32 phase = v->lfo[sub].phase + (u32)gAudioEngine_TickVoices_State;
                    u32 angle = ((phase % period) * 16U) / (period >> 8);

                    v->lfo[sub].phase = phase;
                    v->lfo[sub].value = (s16)AudioMath_LookupSin12Bit((s32)(angle & 0xFFFFU));
                }
            }

            if ((v->flags & 0x4000U) != 0U) {
                u32 vib_period = v->vib_lfo_period;
                u32 vib_phase = v->vib_lfo_phase + (u32)gAudioEngine_TickVoices_State;
                u32 vib_angle = ((vib_phase % vib_period) * 16U) / (vib_period >> 8);

                v->vib_lfo_phase = vib_phase;
                v->vib_lfo_val = AudioMath_LookupSin12Bit((s32)(vib_angle & 0xFFFFU));
            }

            for (sub = 0; sub < 2; sub++) {
                if (v->slide_period[sub] != 0U) {
                    v->slide_counter[sub] = (u8)(v->slide_counter[sub] - 1U);
                    if (v->slide_counter[sub] == 0U) {
                        v->slide_counter[sub] = v->slide_period[sub];
                        v->detune_slide[sub] = 0;
                    } else {
                        v->detune_slide[sub] += v->slide_step[sub];
                    }
                }
            }

            if ((v->midi_channel != AUDIO_GROUP_DEFAULT) && ((u32)(AudioMidi_GetModSustain(v) & 0xFFFF) >= 0x1F81U)) {
                v->flags |= 0x40000000U;
            } else {
                v->flags &= ~0x40000000U;
            }

            if ((v->flags & 0x1000U) == 0U) {
                if (v->midi_channel != AUDIO_GROUP_DEFAULT) {
                    if ((u32)(AudioMidi_GetModPortamento(v) & 0xFFFF) < 0x1F81U) {
                        v->flags &= ~0x800U;
                        AudioMidi_SetChannelBank((s32)v->midi_channel, (s32)v->midi_group, 0);
                    } else {
                        if ((v->flags & 0x800U) == 0U) {
                            if ((v->flags & 0x80000U) == 0U) {
                                if ((v->portamento_mode == 1U) && ((v->flags & 0x2000U) == 0U)) {
                                    v->portamento_timer = 0;
                                } else {
                                    v->portamento_timer = v->portamento_duration;
                                }
                                v->portamento_pitch = (u32)v->current_note << 16;
                            }
                            if (v->midi_channel != AUDIO_GROUP_DEFAULT) {
                                AudioMidi_SetChannelBank((s32)v->midi_channel, (s32)v->midi_group, 1);
                            }
                        }
                        v->flags |= 0x800U;
                    }
                }
                v->flags |= 0x2000U;
            }

            if ((v->flags & 0x20U) != 0U) {
                v->flags = (v->flags & ~0x20U) | 0x10U;
                AudioChannel_ResetEnvelope(idx);
            }

            if (((v->flags & 0x80U) != 0U) && ((v->flags & 0x40000000U) == 0U)) {
                v->flags &= ~0x90U;
                AudioChannel_ClearLoopFlag(idx);
            }

            if (v->pan_ramp_timer != 0) {
                v->pan_ramp_timer -= (s32)v->pan_ramp_rate * gAudioEngine_TickVoices_State;
                if (v->pan_ramp_timer < 0) {
                    v->pan_ramp_timer = 0;
                }
            }

            if ((v->flags & 0x10000U) != 0U) {
                s32 new_pan = v->pan_target - (((s32)((u32)v->pan_timer >> 8)) * v->pan_step);

                if (new_pan < 0) {
                    new_pan = 0;
                } else if ((u32)new_pan > 0x7F0000U) {
                    new_pan = 0x7F0000;
                }
                v->pan_cur = new_pan;
                v->pan_timer -= gAudioEngine_TickVoices_State;
                if (v->pan_timer == 0) {
                    v->flags &= ~0x10000U;
                    v->pan_cur = v->pan_target;
                }
            }

            pitch_fixed = ((s32)v->base_note << 16) + (((s32)v->transpose_cents << 16) / 100);
            if ((v->flags & 0x40010U) != 0U) {
                if (v->midi_channel != AUDIO_GROUP_DEFAULT) {
                    bend_val = (u32)(AudioMidi_GetModPitchBend(v) & 0xFFFF);
                    v->pitch_bend_val = (u16)bend_val;
                    if (bend_val != 0x2000U) {
                        s32 bend_delta = (s32)bend_val - 0x2000;
                        u8 range = (bend_delta < 0) ? v->bend_range_down : v->bend_range_up;

                        pitch_fixed += (s32)range * bend_delta * 8;
                    }
                }
            } else {
                bend_val = v->pitch_bend_val;
                if (bend_val != 0x2000U) {
                    s32 bend_delta = (s32)bend_val - 0x2000;
                    u8 range = (bend_delta < 0) ? v->bend_range_down : v->bend_range_up;

                    pitch_fixed += (s32)range * bend_delta * 8;
                }
            }

            if ((v->flags & 0x4000U) != 0U) {
                s32 vib_depth_fixed = ((s32)v->vib_depth << 8) + (((s32)v->vib_cents << 8) / 100);
                s32 vib_mod;

                if (((v->flags & 0x8000U) != 0U) && (v->midi_channel != AUDIO_GROUP_DEFAULT)) {
                    vib_mod = (s32)(v->vib_lfo_val * (s32)((u32)(AudioMidi_GetModModWheel(v) & 0xFFFF) >> 7)) >> 7;
                } else {
                    vib_mod = v->vib_lfo_val;
                }
                pitch_fixed += (vib_depth_fixed * vib_mod) >> 4;
            }

            {
                u32 target_pitch = (u32)pitch_fixed;

                if ((v->flags & 0x800U) != 0U) {
                    s32 rem_ticks = (s32)((u32)(v->portamento_duration - v->portamento_timer) >> 8);

                    if (rem_ticks > 0) {
                        u32 cur_port = v->portamento_pitch;
                        u32 next_port = cur_port + (u32)((s32)((s32)(target_pitch - cur_port) >> 8) * gAudioEngine_TickVoices_State / rem_ticks);

                        v->portamento_pitch = next_port;
                        if (((cur_port < target_pitch) && (next_port < target_pitch)) || ((target_pitch < cur_port) && (target_pitch < next_port))) {
                            target_pitch = next_port;
                            v->portamento_timer += gAudioEngine_TickVoices_State;
                        } else {
                            v->portamento_timer = v->portamento_duration;
                        }
                    }
                }

                {
                    u32 frac_cents = target_pitch & 0xFFFFU;
                    u32 base_pitch = (u32)AudioMath_ComputeNotePitch((s32)((target_pitch >> 16) & 0xFFU), v->sample_rate_packed) << 16;
                    u32 final_pitch;
                    u32 out_ratio;

                    if (frac_cents != 0U) {
                        u32 root_ratio = base_pitch >> 16;

                        base_pitch += (((u32)AudioMath_StepSemitonePitch((s32)root_ratio) & 0xFFFFU) - root_ratio) * frac_cents;
                    }
                    final_pitch = base_pitch + (u32)(v->detune_slide[0] + v->detune_slide[1]);
                    if (v->midi_channel != AUDIO_GROUP_DEFAULT) {
                        out_ratio = ((final_pitch >> 16) * (u32)(AudioMidi_GetModPitchScale(v) & 0xFFFF)) >> 13;
                    } else {
                        out_ratio = final_pitch >> 16;
                    }
                    AudioChannel_SetPitchRatio(idx, (s16)(out_ratio & 0xFFFFU));
                }
            }

            if ((v->flags & 0x20000U) != 0U) {
                s32 new_vol = v->vol_target - (((s32)((u32)v->vol_ramp_timer >> 8)) * v->vol_step);

                if (new_vol < 0) {
                    new_vol = 0;
                } else if ((u32)new_vol > 0x7F0000U) {
                    new_vol = 0x7F0000;
                }
                v->vol_cur = new_vol;
                v->vol_ramp_timer -= gAudioEngine_TickVoices_State;
                if (v->vol_ramp_timer <= 0) {
                    v->flags &= ~0x20000U;
                    v->vol_cur = v->vol_target;
                }
            }

            pan_q16 = v->pan_cur;
            ch_id = v->midi_channel;
            master_bus_idx = (v->is_seq_voice != 0U) ? AUDIO_MUSIC_MASTER_BUS : AUDIO_SFX_MASTER_BUS;
            vol_q16 = (((((v->vol_cur >> 7) * buses[v->bus_idx].cur_pan) >> 7) * buses[v->bus_idx].cur_vol) >> 7) * buses[master_bus_idx].cur_vol;
            if (v->track_vol_idx != AUDIO_GROUP_DEFAULT) {
                vol_q16 = (vol_q16 >> 7) * (s32)track_vols[v->track_vol_idx];
            }

            if (gAudioEngine_TickVoices_Buffer[0] == 0U) {
                sur_q16 = 0;
                if (ch_id != AUDIO_GROUP_DEFAULT) {
                    vol_q16 = (vol_q16 >> 7) * (s32)((u32)(AudioMidi_GetModVolume(v) & 0xFFFF) >> 7);
                    if (pan_q16 != 0x800000) {
                        s32 mod_pan = pan_q16 + (((s32)((u32)(AudioMidi_GetModPan(v) & 0xFFFF) >> 7) - 0x40) << 16);

                        if (mod_pan < 0) {
                            mod_pan = 0;
                        } else if (mod_pan > 0x7F0000) {
                            mod_pan = 0x7F0000;
                        }
                        pan_q16 = mod_pan;
                    }
                    sur_q16 = (AudioMidi_GetModSurroundPan(v) & 0xFFFF) << 9;
                    if (sur_q16 > 0x7F0000) {
                        sur_q16 = 0x7F0000;
                    }
                }
            } else {
                pan_q16 = 0x400000;
                if (ch_id != AUDIO_GROUP_DEFAULT) {
                    vol_q16 = (vol_q16 >> 7) * (s32)((u32)(AudioMidi_GetModVolume(v) & 0xFFFF) >> 7);
                }
                sur_q16 = 0;
            }

            rev_q16 = 0;
            if (ch_id != AUDIO_GROUP_DEFAULT) {
                s32 rev_scaled = ((s32)((u32)(AudioMidi_GetModReverb(v) & 0xFFFF) >> 7) * vol_q16) >> 7;

                if (rev_scaled > 0x7F0000) {
                    rev_scaled = 0x7F0000;
                }
                rev_q16 = (rev_scaled >> 7) * (s32)v->reverb_mix;
                if (rev_q16 > 0x7F0000) {
                    rev_q16 = 0x7F0000;
                }
                rev_q16 += (s32)v->reverb_base << 16;
                if (rev_q16 > 0x7F0000) {
                    rev_q16 = 0x7F0000;
                }
            }

            v->note_time_remaining = (u16)(vol_q16 >> 8);
            AudioChannel_SetStereoGain(idx, (u32)vol_q16, (u32)pan_q16, (u32)sur_q16, (u32)rev_q16);
        }
    }

    for (idx = 0; idx < AUDIO_MAX_BUSES; idx++) {
        AudioBusState *bus = &buses[idx];

        if (bus->vol_timer != 0) {
            s32 next_vol = bus->target_vol - ((bus->vol_timer >> 8) * bus->vol_step);

            if (next_vol < 0) {
                next_vol = 0;
            }
            bus->cur_vol = next_vol;
            bus->vol_timer -= gAudioEngine_TickVoices_State;
            if (bus->vol_timer <= 0) {
                u8 action = bus->vol_fade_action;

                bus->vol_timer = 0;
                bus->cur_vol = bus->target_vol;
                switch ((AudioBusFadeAction)action) {
                    case AUDIO_FADE_ACTION_RELEASE_STOP:
                        AudioSeq_ReleaseAndStopPlayer(bus->stop_seq_id);
                        break;
                    case AUDIO_FADE_ACTION_STOP:
                        AudioSeq_StopPlayer(bus->stop_seq_id);
                        break;
                    case AUDIO_FADE_ACTION_ZERO_TEMPO:
                        AudioSeq_SetTempoScale(bus->stop_seq_id, 0, 0);
                        break;
                    default:
                        break;
                }
            }
        }

        if (bus->pan_timer != 0) {
            s32 next_pan = bus->target_pan - ((bus->pan_timer >> 8) * bus->pan_step);

            if (next_pan < 0) {
                next_pan = 0;
            }
            bus->cur_pan = next_pan;
            bus->pan_timer -= gAudioEngine_TickVoices_State;
            if (bus->pan_timer <= 0) {
                bus->pan_timer = 0;
                bus->cur_pan = bus->target_pan;
            }
        }
    }

    AudioDriver_CallbackStubD();
}

void AudioEngine_StepFrame(void) {
    if (gAudioEngine_StepFrame_Ptr != 0) {
        gAudioEngine_TickVoices_State = ((gAudioEngine_StepFrame_Ptr * 0x7D00) / gAudioEngine_StepFrame_State) * 8;
        AudioEngine_TickVoices();
    }
}

void AudioEngine_InitStateTables(s32 tick_rate) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    AudioBusState *buses = Audio_GetBusTable();
    s16 *voice_group_slot = &gAudioEngine_InitStateTables_Block;
    s32 i;

    gAudioEngine_InitStateTables_State_2 = 0x2800;
    gAudioEngine_StepFrame_State = tick_rate;
    gAudioEngine_InitStateTables_State_1 = 0x1800;
    gAudioEngine_TickVoices_Buffer[0] = 0U;
    for (i = 0; i < AUDIO_MAX_VOICES; i++) {
        AudioVoiceState *v = &voices[i];

        v->voice_index = -1;
        v->active_or_cmd = 0;
        v->flags = 0U;
        v->pan_ramp_timer = 0;
        v->pan_ramp_mode = 0U;
        v->env_cur = 0;
        v->midi_channel = AUDIO_GROUP_DEFAULT;
        v->vol_cur = 0;
        v->paused = 0U;
        v->bus_idx = AUDIO_SEQ_BUS_BASE;
        v->pan_cur = 0x3F0000;
        v->pan_timer = 0;
        v->pan_target = 0;
        v->detune_slide[0] = 0;
        v->detune_slide[1] = 0;
        v->slide_period[0] = 0U;
        v->slide_period[1] = 0U;
        v->lfo[0].period = 0U;
        v->lfo[0].value = 0;
        v->lfo[1].period = 0U;
        v->lfo[1].value = 0;
        v->vol_ramp_timer = 0x64;
        v->vol_ramp_mode = 0U;
    }

    for (i = 0; i < AUDIO_MAX_BUSES; i++) {
        AudioBusState *b = &buses[i];

        b->cur_vol = 0;
        b->target_vol = 0;
        b->vol_timer = 0;
        b->state = AUDIO_BUS_STATE_INACTIVE;
        b->cur_pan = 0x7F0000;
    }

    buses[AUDIO_BUS_INVALID].state = AUDIO_BUS_STATE_PLAYING_B;
    for (i = AUDIO_MAX_SEQ_PLAYERS - 1; i >= 0; i--) {
        buses[AUDIO_SEQ_BUS_BASE + i].state = AUDIO_BUS_STATE_PLAYING_A;
    }

    buses[AUDIO_SFX_MASTER_BUS].cur_vol = 0x7F0000;
    buses[AUDIO_MUSIC_MASTER_BUS].cur_vol = 0x7F0000;
    AudioHandle_InitPool();
    AudioBus_ResetVoiceSlots();
    for (i = 0xF; i >= 0; i--) {
        *voice_group_slot = 0;
        voice_group_slot--;
    }
    AudioVoice_ResetGroupChannelMap();
}

void AudioEngine_ShutdownCallbackStub(void) {
}

s32 AudioEngine_Init(s32 sample_rate, u8 max_voices, s8 sfx_voices, s8 seq_voices, u16 flags, s32 heap_ptr) {
    s32 rate_local = sample_rate;
    s32 err;

    AudioDriver_SetInitializedFlag(0U);
    if (max_voices < 0x21U) {
        gAudioVoice_TriggerNote_Buffer[0] = max_voices;
    } else {
        gAudioVoice_TriggerNote_Buffer[0] = 0x20U;
    }
    gAudioEngine_Init_Buffer_2[0] = (u8)seq_voices;
    gAudioEngine_Init_Buffer_1[0] = (u8)sfx_voices;
    err = AudioDriver_StartThread(&rate_local, (s32)gAudioVoice_TriggerNote_Buffer[0], (s32)flags, (u32)heap_ptr);
    if (err == 0) {
        AudioBank_ResetLoadedStack();
        AudioBank_ResetAllRegistries();
        AudioSeq_ResetPlayerPool();
        gAudioEngine_Init_Buffer_3[0] = 0U;
        AudioEngine_InitStateTables(rate_local);
        AudioStream_ResetTable();
        Audio3D_ClearEmittersAndListeners();
        AudioDriver_SetInitializedFlag(1U);
    }
    return err;
}

s32 AudioEngine_InitEmbedded(s32 sample_rate, u8 max_voices, s8 sfx_voices, s8 seq_voices, u16 flags, s32 heap_ptr) {
    s32 rate_local = sample_rate;
    s32 err;

    AudioDriver_SetInitializedFlag(0U);
    if (max_voices < 0x21U) {
        gAudioVoice_TriggerNote_Buffer[0] = max_voices;
    } else {
        gAudioVoice_TriggerNote_Buffer[0] = 0x20U;
    }
    gAudioEngine_Init_Buffer_2[0] = (u8)seq_voices;
    gAudioEngine_Init_Buffer_1[0] = (u8)sfx_voices;
    err = AudioDriver_InitEmbedded(&rate_local, (s32)gAudioVoice_TriggerNote_Buffer[0], (s32)flags, (u32)heap_ptr);
    if (err == 0) {
        AudioBank_ResetLoadedStack();
        AudioBank_ResetAllRegistries();
        AudioSeq_ResetPlayerPool();
        gAudioEngine_Init_Buffer_3[0] = 0U;
        AudioEngine_InitStateTables(rate_local);
        AudioStream_ResetTable();
        Audio3D_ClearEmittersAndListeners();
        AudioDriver_SetInitializedFlag(1U);
    }
    return err;
}

void AudioEngine_ShutdownSync(void) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        AudioDriver_ShutdownSync();
        AudioEngine_ShutdownCallbackStub();
        AudioDriver_SetInitializedFlag(0U);
    }
}

void AudioEngine_ShutdownAsync(void) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        AudioDriver_ShutdownAsync();
        AudioEngine_ShutdownCallbackStub();
        AudioDriver_SetInitializedFlag(0U);
    }
}

u32 AudioEngine_IsInitialized(void) {
    return (u32)AudioDriver_IsInitializedFlag();
}

void AudioEngine_PollIdleStub(void) {
}

s32 AudioEngine_GetDriverStatePtr(void) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        return (s32)(uintptr_t)(Audio_GetDriverState());
    }
    return 0;
}
