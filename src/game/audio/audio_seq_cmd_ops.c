/* Modular unit audio/audio_seq_cmd_ops: AudioSeqCmd_ExecuteBytecode. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

void AudioSeqCmd_ExecuteBytecode(void *voice) {
    AudioVoice *v = voice;
    AudioVoice *voices = Audio_GetVoices();
    AudioSeqCmd *cur_cmd = Audio_GetCurrentSeqCmd();
    s32 i;

    if ((v->flags & 3U) != 0U) {
        if ((v->flags & 1U) != 0U) {
            v->flags &= ~1U;
            AudioChannel_StopImmediate((s32)(u8)v->voice_handle_id);
        }
        if ((v->flags & 0x40U) != 0U) {
            v->flags = 0U;
            AudioVoice_ClearAndReleaseSlot(v);
            return;
        }
        AudioMidi_InitVoiceModSlots(v);
        v->midi_channel = v->init_channel;
        v->midi_bank = v->init_bank;
        v->volume_fixed = (u32)v->init_volume << 16;
        v->base_volume_fixed = v->volume_fixed;
        v->release_rate = v->init_release_rate;
        v->pan_fixed = (s32)((u32)v->init_pan << 16);
        v->channel_program = (u8)AudioMidi_GetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank);
        if (v->channel_program == 0xFFU) {
            v->channel_program = (u8)v->base_note;
        }
        AudioMidi_SetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank, (s8)v->base_note);
        AudioVoice_BindGroupChannelAlias(v);
        v->gate_time = 100U;
        v->mod_delay_a = 2U;
        v->mod_delay_b = 2U;
        v->env_attack_scale = 0x80U;
        v->env_accum = 0U;
        v->env_mode = 0U;
        v->env_decay_scale = 0U;
        v->wait_random_counter = 0U;
        v->pitch_mod_depth = 0U;
        v->vol_mod_depth = 0U;
        v->mod_depth_or_bend = 0;
        v->mod_rate_or_scale = 0;
        v->sub_timers[0].timer_dur = 0U;
        v->sub_timers[0].timer_flag = 0;
        v->sub_timers[1].timer_dur = 0U;
        v->sub_timers[1].timer_flag = 0;
        v->branch_seq_base = 0;
        v->branch_seq_pc = 0;
        v->sample_base_and_key = 0x4000AC44U;
        v->pitch_bend_center = 0x2000U;
        v->tail_clear_flags = 0U;
        v->flags &= 8U;
        v->sub_note_flags = v->init_flags;
        for (i = 0; i < 0x10; i++) {
            v->local_vars[i] = 0;
        }
        v->prev_tick = 0U;
        v->current_tick = 0U;
    }

    if ((v->branch_seq_pc != 0) && ((v->flags & 0x40000000U) == 0U) && ((v->flags & 8U) != 0U)) {
        v->seq_pc = v->branch_seq_pc;
        v->wait_until_tick = 0U;
        v->seq_base = v->branch_seq_base;
        v->branch_seq_pc = 0;
        v->branch_seq_base = 0;
    }

    if (v->wait_until_tick == 0U) {
        u8 op_count = 1U;
        u8 stop_loop = 0U;

        gAudioSeqCmd_ExecuteBytecode_State = 1U;
        do {
            AudioSeqCmd *pc_cmd = (OpaquePtr)(uintptr_t)(u32)(v->seq_pc);
            u32 w0 = pc_cmd->w0;
            u32 w1 = pc_cmd->w1;
            u8 b1 = (u8)(w0 >> 16);
            u8 b2 = (u8)(w0 >> 8);
            u16 h0 = (u16)(w0 >> 16);
            u16 h3 = (u16)w1;
            u32 opcode = w0 & 0x7FU;

            cur_cmd->w0 = w0;
            cur_cmd->w1 = w1;
            v->seq_pc += 8;
            stop_loop = 0U;

            switch ((AudioSeqOpcode)opcode) {
            case AUDIO_SEQ_OP_RETURN:
                if ((b2 != 0U) && (v->saved_seq_base != 0)) {
                    v->seq_base = v->saved_seq_base;
                    v->seq_pc = v->saved_seq_pc;
                    break;
                }
                /* fallthrough */
            case AUDIO_SEQ_OP_STOP:
                AudioHandle_FreeVoice(v);
                AudioVoice_ClearAndReleaseSlot(v);
                stop_loop = 1U;
                break;

            case AUDIO_SEQ_OP_JUMP_NOTE_GE:
                AudioSeq_HandleCondInstrJump(v, (u32)b2, (u32)(u16)v->current_note, cur_cmd);
                break;

            case AUDIO_SEQ_OP_JUMP_VOL_GE:
                AudioSeq_HandleCondInstrJump(v, (u32)b2, (u32)(u16)(v->volume_fixed >> 16), cur_cmd);
                break;

            case AUDIO_SEQ_OP_WAIT_TICKS:
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_WAIT_RANDOM:
                stop_loop = (u8)AudioSeqCmd_WaitRandomTicks(v, cur_cmd);
                break;

            case AUDIO_SEQ_OP_CALL_SUB: {
                s32 sub_base = AudioBank_LookupInstrument((s16)h0);

                if (sub_base != 0) {
                    v->saved_seq_base = v->seq_base;
                    v->saved_seq_pc = v->seq_pc;
                    v->seq_base = sub_base;
                    v->seq_pc = sub_base + ((s32)h3 * 8);
                } else {
                    AudioHandle_FreeVoice(v);
                    AudioVoice_ClearAndReleaseSlot(v);
                    stop_loop = 1U;
                }
                break;
            }

            case AUDIO_SEQ_OP_WAIT_RAW_TICKS:
                cur_cmd->w1 = (w1 & ~0xFF00U) | 0x100U;
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_PLAY_SUB_NOTE:
                stop_loop = (u8)AudioSeqCmd_PlaySubNote(v, cur_cmd);
                break;

            case AUDIO_SEQ_OP_MARK_MATCHING: {
                u32 match_key = ((u32)((u16)v->base_note + (u16)b2) << 8) | ((u32)h0 << 16);
                u32 total_v = (u32)gAudioVoice_TriggerNote_Buffer[0];
                u32 v_idx;

                for (v_idx = 0U; v_idx < total_v; v_idx++) {
                    s32 cur_handle = voices[v_idx].voice_handle_id;

                    if (((u32)cur_handle == (match_key | v_idx)) && (cur_handle != -1)) {
                        u8 slot = (u8)cur_handle;

                        if (voices[slot].voice_handle_id == cur_handle) {
                            voices[slot].flags |= 8U;
                        }
                    }
                }
                break;
            }

            case AUDIO_SEQ_OP_JUMP_MOD_GE:
                if (v->midi_channel != 0xFFU) {
                    u32 mod_val = ((u32)AudioMidi_GetModModWheel(v) >> 7) & 0xFFU;

                    AudioSeq_HandleCondInstrJump(v, (u32)b2, mod_val, cur_cmd);
                }
                break;

            case AUDIO_SEQ_OP_SET_PAN: {
                s32 pan_delta = (s32)(s8)(w0 >> 8);
                s32 pan_base = ((s32)(u16)v->current_note - (s32)b1) * pan_delta;
                s32 pan_val = (pan_base >> 7) + (s32)((w0 >> 24) << 16);

                if (pan_val < 0) {
                    pan_val = 0;
                } else if (pan_val > 0x7F0000) {
                    pan_val = 0x7F0000;
                }
                v->pan_fixed = pan_val;
                break;
            }

            case AUDIO_SEQ_OP_SET_LOOP_RANGE: {
                s32 patch_addr = AudioBank_LookupPatchEntry((s16)((w0 >> 8) & 0xFFFFU));

                if (patch_addr != 0) {
                    u16 *src_loop = (OpaquePtr)(uintptr_t)(u32)(patch_addr);
                    u16 swapped_loop[4];
                    s32 k;

                    for (k = 0; k < 4; k++) {
                        u16 raw_h = src_loop[k];

                        swapped_loop[k] = (u16)((raw_h >> 8) | (raw_h << 8));
                    }
                    AudioChannel_SetLoopRange((s32)(u8)v->voice_handle_id, swapped_loop);
                    v->flags |= 0x200U;
                }
                break;
            }

            case AUDIO_SEQ_OP_SCALE_VOLUME:
                stop_loop = (u8)AudioSeqCmd_ScaleVolume(v, cur_cmd);
                break;

            case AUDIO_SEQ_OP_SET_PAN_SLIDE: {
                u32 dur = (u32)h0;
                s32 pan_val = (s32)((u32)b2 << 16);
                s32 pan_target = (s32)((s32)(s8)w1 << 16);

                v->flags |= 0x10000U;
                v->lfo_speed = dur;
                TwineBitStream_ShiftLeftByte(&v->lfo_speed);
                v->pan_fixed = pan_val;
                v->lfo_phase = pan_val + pan_target;
                v->pan_step = (v->lfo_speed != 0U) ? (s32)((u32)pan_target / dur) : pan_target;
                break;
            }

            case AUDIO_SEQ_OP_START_ENV_VOL:
                stop_loop = (u8)AudioSeqCmd_StartEnvelope(v, cur_cmd, (s32)v->volume_fixed);
                break;

            case AUDIO_SEQ_OP_SET_SAMPLE:
                stop_loop = (u8)AudioSeqCmd_SetSample(v, cur_cmd);
                break;

            case AUDIO_SEQ_OP_TRIGGER_RELEASE:
                AudioChannel_TriggerRelease((s32)(u8)v->voice_handle_id, 1);
                break;

            case AUDIO_SEQ_OP_SET_HOLD_FLAG:
                v->flags |= 0x80U;
                break;

            case AUDIO_SEQ_OP_JUMP_RAND_GE: {
                u32 rnd = (u32)AudioMath_NextRandom16() & 0xFFU;

                AudioSeq_HandleCondInstrJump(v, (u32)b2, rnd, cur_cmd);
                break;
            }

            case AUDIO_SEQ_OP_START_ENV_ZERO:
                stop_loop = (u8)AudioSeqCmd_StartEnvelope(v, cur_cmd, 0);
                break;

            case AUDIO_SEQ_OP_SET_VOL_RAND:
                stop_loop = (u8)AudioSeqCmd_SetVolumeRandom(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_SET_TRANSPOSE:
                stop_loop = (u8)AudioSeqCmd_SetNoteTranspose(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_SET_NOTE_ABS:
                v->current_note = (s16)(b2 & 0x7FU);
                v->fine_tune = (s8)h0;
                if ((AudioVoice_FindGroupChannelAlias(v) & 0xFF) != 0) {
                    AudioMidi_SetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank, (s8)v->current_note);
                }
                cur_cmd->w0 = 4U;
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_SET_NOTE_REL: {
                s16 shifted = (s16)((s32)v->channel_program + (s32)(s8)(w0 >> 8));

                if (shifted < 0) {
                    shifted = 0;
                } else if ((u16)shifted >= 0x80U) {
                    shifted = 0x7F;
                }
                v->current_note = shifted;
                v->fine_tune = (s8)h0;
                if (v->midi_channel != 0xFFU) {
                    AudioMidi_SetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank, (s8)v->current_note);
                }
                cur_cmd->w0 = 4U;
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;
            }

            case AUDIO_SEQ_OP_SET_ENV_OR_BANK: {
                u32 dur = (u32)(w1 >> 16);

                v->env_mode = (u8)h0;
                if (((w1 >> 8) & 1U) != 0U) {
                    TwineBitStream_ShiftLeftByte(&dur);
                } else {
                    AudioSeq_ScaleTicksByTempo(&dur, v);
                }
                v->gate_time = dur;
                if (b2 == 0U) {
                    v->flags = (v->flags & ~0x800U) | 0x1000U;
                    if (v->midi_channel != 0xFFU) {
                        AudioMidi_SetChannelBank((s32)v->midi_channel, (s32)v->midi_bank, 0);
                    }
                } else if (b2 == 1U) {
                    if ((v->flags & 0x800U) == 0U) {
                        AudioVoice_UpdateEnvelopeTarget(v);
                    }
                    v->flags |= 0x1800U;
                }
                break;
            }

            case AUDIO_SEQ_OP_START_LOOP:
                stop_loop = (u8)AudioSeqCmd_StartLoop(v, cur_cmd);
                break;

            case AUDIO_SEQ_OP_SET_PITCH_LFO: {
                s16 rate = (s16)h0;
                s32 abs_rate = (rate >= 0) ? (s32)rate : -(s32)rate;
                s32 fixed_rate = AudioMath_ConvertSampleRateFixed(abs_rate);

                v->mod_depth_or_bend = 0;
                v->pitch_mod_depth = b2;
                v->lfo_param_a = b2;
                v->pitch_lfo_depth = ((rate >= 0) ? fixed_rate : -fixed_rate) << 16;
                cur_cmd->w0 = 0U;
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;
            }

            case AUDIO_SEQ_OP_SET_VOL_LFO: {
                s16 rate = (s16)h0;
                s32 abs_rate = (rate >= 0) ? (s32)rate : -(s32)rate;
                s32 fixed_rate = AudioMath_ConvertSampleRateFixed(abs_rate);

                v->mod_rate_or_scale = 0;
                v->vol_mod_depth = b2;
                v->lfo_param_b = b2;
                v->vol_lfo_depth = ((rate >= 0) ? fixed_rate : -fixed_rate) << 16;
                cur_cmd->w0 = 0U;
                stop_loop = (u8)AudioSeqCmd_WaitTicks(v, &cur_cmd->w0);
                break;
            }

            case AUDIO_SEQ_OP_PORTAMENTO:
                stop_loop = (u8)AudioSeqCmd_PortamentoSlide(v, &cur_cmd->w0);
                break;

            case AUDIO_SEQ_OP_SET_BRANCH: {
                s32 br_base = AudioBank_LookupInstrument((s16)h0);

                if (br_base != 0) {
                    v->branch_seq_base = br_base;
                    v->branch_seq_pc = br_base + ((s32)h3 * 8);
                }
                break;
            }

            case AUDIO_SEQ_OP_CLEAR_BRANCH:
                v->branch_seq_base = 0;
                v->branch_seq_pc = 0;
                break;

            case AUDIO_SEQ_OP_ADD_TEMPO: {
                s32 cur_t = (s32)(v->tempo_fixed >> 15);
                s32 next_t = cur_t + (s32)(s16)h0;

                if (next_t < 0) {
                    v->tempo_fixed = 0U;
                } else if (cur_t < next_t) {
                    v->tempo_fixed = 0x7FFF8000U;
                } else {
                    v->tempo_fixed = (u32)next_t << 15;
                }
                break;
            }

            case AUDIO_SEQ_OP_SET_TEMPO:
                v->tempo_fixed = (u32)h0 << 15;
                break;

            case AUDIO_SEQ_OP_SET_GROUP_VOL:
                Audio_GetGroupVolumeTable()[b2] = (s16)b1;
                break;

            case AUDIO_SEQ_OP_SET_MOD_DELAY:
                v->mod_delay_a = (u8)h0;
                v->mod_delay_b = b2;
                break;

            case AUDIO_SEQ_OP_SET_ENV_SCALE:
                v->env_attack_scale = b2;
                v->env_decay_scale = (u8)h0;
                break;

            case AUDIO_SEQ_OP_SET_FLAG_40000:
                v->flags |= 0x40000U;
                break;

            case AUDIO_SEQ_OP_SET_BUS_ABS:
                AudioBus_AcquireVoiceSlot(v, b2);
                break;

            case AUDIO_SEQ_OP_SET_BUS_REL: {
                s16 bus_val = (s16)((s32)v->priority + (s32)(s16)h0);

                if (bus_val < 0) {
                    bus_val = 0;
                } else if (bus_val >= 0x100) {
                    bus_val = 0xFF;
                }
                AudioBus_AcquireVoiceSlot(v, (u8)bus_val);
                break;
            }

            case AUDIO_SEQ_OP_SET_TEMPO_SCALE:
                v->tempo_scale = (w1 != 0U) ? (u16)((v->tempo_fixed >> 8) / w1) : 0U;
                break;

            case AUDIO_SEQ_OP_SCALE_TEMPO: {
                u32 scaled = (((u32)(u16)(v->volume_fixed >> 16) * (u32)h3) >> 7) + (u32)h0;

                v->tempo_fixed = (scaled > 0xEA60U) ? 0x75300000U : (scaled << 15);
                break;
            }

            case AUDIO_SEQ_OP_MOD_SLOT_0:
                AudioSeq_AddModSlot(v, 0, 0x200000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_1:
                AudioSeq_AddModSlot(v, 1, 0x400000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_2:
                AudioSeq_AddModSlot(v, 2, 0x10000000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_3:
                AudioSeq_AddModSlot(v, 3, 0x800000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_4:
                AudioSeq_AddModSlot(v, 4, 0x20000000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_5:
                AudioSeq_AddModSlot(v, 5, 0x1000000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_6:
                AudioSeq_AddModSlot(v, 6, 0x8000000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_7:
                AudioSeq_AddModSlot(v, 7, 0x4000000U, cur_cmd);
                break;
            case AUDIO_SEQ_OP_MOD_SLOT_8:
                AudioSeq_AddModSlot(v, 8, 0x2000000U, cur_cmd);
                break;

            case AUDIO_SEQ_OP_SET_SUB_TIMER: {
                u32 dur = w0 >> 16;

                if (v->sub_timers[b2].timer_dur != 0U) {
                    v->sub_timers[b2].timer_val = 0U;
                }
                TwineBitStream_ShiftLeftByte(&dur);
                v->sub_timers[b2].timer_dur = dur;
                break;
            }

            case AUDIO_SEQ_OP_CTRL_ADD:
            case AUDIO_SEQ_OP_CTRL_SUB:
            case AUDIO_SEQ_OP_CTRL_MUL:
            case AUDIO_SEQ_OP_CTRL_DIV:
            case AUDIO_SEQ_OP_CTRL_ADD_IMM:
                stop_loop = (u8)AudioSeqCmd_SetControllerValue(v, cur_cmd, (s32)(opcode - (u32)AUDIO_SEQ_OP_CTRL_ADD));
                break;

            case AUDIO_SEQ_OP_CTRL_SET: {
                s16 val = (s16)w1;

                if (b2 != 0U) {
                    AudioMidi_SetVoiceController(v, (u8)(w0 >> 16), val);
                } else {
                    AudioVoice_WriteLocalOrGlobalVar(v, w0 >> 16, val);
                }
                break;
            }

            case AUDIO_SEQ_OP_CTRL_CMP_EQ:
            case AUDIO_SEQ_OP_CTRL_CMP_LT:
                stop_loop = (u8)AudioSeqCmd_AdjustController((s32)(uintptr_t)(v), cur_cmd, (s32)(opcode - (u32)AUDIO_SEQ_OP_CTRL_CMP_EQ));
                break;

            default:
                break;
            }

            if (stop_loop != 0U) {
                break;
            }
            op_count++;
            gAudioSeqCmd_ExecuteBytecode_State = op_count;
        } while (op_count < AUDIO_SEQ_MAX_OPS_PER_TICK);

        v->current_tick += (u32)gAudioEngine_TickVoices_State;
        return;
    }

    v->current_tick += (u32)gAudioEngine_TickVoices_State;
    if (((v->flags & 4U) != 0U) && ((v->flags & 0x40000000U) == 0U) && ((v->flags & 8U) != 0U)) {
        v->flags &= ~4U;
        v->wait_until_tick = 0U;
        v->prev_tick = v->current_tick;
    }
    if ((v->flags & 0x100000U) != 0U) {
        if ((TwineChannelTable_IsActive((s32)(u8)v->voice_handle_id) & 0xFF) == 0) {
            v->flags &= ~0x100000U;
            v->wait_until_tick = 0U;
            v->prev_tick = v->current_tick;
        }
    }
    if ((v->wait_until_tick != 0xFFFFFFFFU) && (v->current_tick >= v->wait_until_tick)) {
        v->prev_tick = v->wait_until_tick;
        v->wait_until_tick = 0U;
    }
}
