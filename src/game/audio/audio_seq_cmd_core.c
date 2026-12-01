/* Modular unit audio/audio_seq_cmd_core: AudioSeqCmd_WaitTicks, AudioSeqCmd_WaitRandomTicks, AudioSeqCmd_PlaySubNote and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

static s32 AudioVoice_ReadLocalOrGlobalVar(AudioVoice *voice, u32 idx);

void AudioSeq_AddModSlot(AudioVoice *voice, s32 bank_idx, u32 flag_bit, AudioSeqCmd *cmd) {
    u8 param = (u8)(cmd->w1 & 0xFFU);
    AudioModBank *bank = &voice->mod_banks[bank_idx];
    u8 count;

    if (((voice->flags & flag_bit) == 0U) || (param == 0U)) {
        voice->flags |= flag_bit;
        bank->count = 0U;
    }

    count = bank->count;
    if (count < 4U) {
        u8 cc_id = (u8)((cmd->w0 >> 8) & 0xFFU);
        s16 raw_val = (s16)(cmd->w0 >> 16);

        bank->count = (u8)(count + 1U);
        bank->entries[count].ctrl_id = (u8)AudioMidi_RemapControllerId(cc_id);
        bank->entries[count].param = param;
        bank->entries[count].scale = (s16)(((s32)raw_val << 8) / 100);
    }
}

void AudioSeq_HandleCondInstrJump(AudioVoice *voice, u32 threshold, u32 actual, AudioSeqCmd *cmd) {
    if (actual >= threshold) {
        s32 instr_ptr = AudioBank_LookupInstrument((s16)(cmd->w0 >> 16));

        if (instr_ptr != 0) {
            voice->seq_base = instr_ptr;
            voice->seq_pc = instr_ptr + ((s32)(cmd->w1 & 0xFFFFU) * 8);
        }
    }
}

static s32 AudioVoice_ReadLocalOrGlobalVar(AudioVoice *voice, u32 idx) {
    u32 masked_idx = idx & 0x1FU;

    if (masked_idx < 0x10U) {
        return voice->local_vars[masked_idx];
    }
    return Audio_GetGroupVolumeTable()[masked_idx - 0x10U];
}

void AudioVoice_WriteLocalOrGlobalVar(AudioVoice *voice, u32 idx, s16 value) {
    u32 masked_idx = idx & 0x1FU;

    if (masked_idx < 0x10U) {
        voice->local_vars[masked_idx] = value;
    } else {
        Audio_GetGroupVolumeTable()[masked_idx - 0x10U] = value;
    }
}

s32 AudioSeqCmd_WaitTicks(void *voice, u32 *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = Audio_U32ToSeqCmd(cmd);
    u32 duration = (u32)(u16)(seq_cmd->w1 >> 16);
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u16 h0 = (u16)(seq_cmd->w0 >> 16);

    if (duration != 0U) {
        if ((b2 & 1U) != 0U) {
            if ((v->flags & 8U) != 0U) {
                return 0;
            }
            v->flags |= 4U;
        } else {
            v->flags &= ~4U;
        }

        if ((b0 & 1U) != 0U) {
            if (((v->flags & 0x20U) == 0U) && ((TwineChannelTable_IsActive((s32)(u8)v->voice_handle_id) & 0xFF) == 0)) {
                return 0;
            }
            v->flags |= 0x100000U;
        } else {
            v->flags &= ~0x100000U;
        }

        if ((h0 & 1U) != 0U) {
            duration = (u32)(AudioMath_NextRandom16() & 0xFFFF) % duration;
        }

        if (duration != 0xFFFFU) {
            u32 raw_mode = (seq_cmd->w1 >> 8) & 1U;

            if (raw_mode != 0U) {
                TwineBitStream_ShiftLeftByte(&duration);
                v->wait_until_tick = v->current_tick + duration;
            } else {
                u32 next_tick;

                AudioSeq_ScaleTicksByTempo(&duration, v);
                next_tick = v->prev_tick + duration;
                v->wait_until_tick = next_tick;
                if (v->current_tick >= next_tick) {
                    v->prev_tick = next_tick;
                    v->wait_until_tick = 0U;
                }
            }
        } else {
            v->wait_until_tick = 0xFFFFFFFFU;
        }
        return v->wait_until_tick != 0U;
    }

    return 0;
}

s32 AudioSeqCmd_WaitRandomTicks(void *voice, void *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    u16 h0 = (u16)(seq_cmd->w0 >> 16);
    u16 h2 = (u16)(seq_cmd->w1 >> 16);
    u16 h3 = (u16)seq_cmd->w1;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    s32 check_jump = 0;

    if (v->wait_random_counter == 0U) {
        if ((h0 & 1U) != 0U) {
            v->wait_random_counter = (u16)((u32)(AudioMath_NextRandom16() & 0xFFFF) % (u32)h2);
        } else {
            v->wait_random_counter = h2;
        }
        if (v->wait_random_counter != 0xFFFFU) {
            v->wait_random_counter++;
            v->wait_random_counter--;
            if (v->wait_random_counter == 0U) {
                check_jump = 1;
            }
        } else {
            check_jump = 1;
        }
    } else if (v->wait_random_counter != 0xFFFFU) {
        v->wait_random_counter--;
        if (v->wait_random_counter == 0U) {
            check_jump = 1;
        }
    } else {
        check_jump = 1;
    }

    if (check_jump != 0) {
        if (((b2 & 1U) != 0U) && ((v->flags & 0x40000008U) == 8U)) {
            v->wait_random_counter = 0U;
        } else if (((b0 & 1U) != 0U) && ((v->flags & 0x20U) == 0U) &&
                   ((TwineChannelTable_IsActive((s32)(u8)v->voice_handle_id) & 0xFF) == 0)) {
            v->wait_random_counter = 0U;
        } else {
            v->seq_pc = v->seq_base + ((s32)h3 * 8);
        }
    }

    return 0;
}

s32 AudioSeqCmd_PlaySubNote(void *voice, void *cmd) {
    AudioVoice *v = voice;
    AudioVoice *voices = Audio_GetVoices();
    AudioSeqCmd *seq_cmd = cmd;
    s32 note = (s32)v->base_note + (s32)(s8)(seq_cmd->w0 >> 16);
    u8 b4 = (u8)(seq_cmd->w1 >> 24);
    u8 b5 = (u8)(seq_cmd->w1 >> 16);
    u16 attack_ms = (u16)seq_cmd->w1;
    u32 packed_note;
    s32 child_handle;

    if (note < 0) {
        note = 0;
    } else if (note >= 0x80) {
        note = 0x7F;
    }
    if (v->is_sfx_or_midi != 0U) {
        note |= 0x80;
    }

    v->is_sub_note = 1U;
    packed_note = (seq_cmd->w0 & 0xFFFF0000U) | ((u32)b5 << 8) | (u32)b4;
    child_handle = AudioVoice_PlayInstrumentNote(
        packed_note,
        v->group_mask,
        note & 0xFF,
        v->init_volume,
        (u8)(v->pan_fixed >> 16),
        v->midi_channel,
        v->midi_bank,
        attack_ms,
        (u16)v->release_rate,
        0U,
        v->sub_note_flags);
    v->is_sub_note = 0U;

    if (child_handle != -1) {
        u8 child_idx = (u8)child_handle;

        voices[child_idx].prev_parent_voice = v->voice_handle_id;
        if (v->next_child_voice != -1) {
            voices[child_idx].next_child_voice = v->next_child_voice;
            voices[(u8)v->next_child_voice].prev_parent_voice = child_handle;
        }
        v->next_child_voice = child_handle;
        if (v->is_sfx_or_midi != 0U) {
            AudioMidi_CopyVoiceControllers(&voices[child_idx], v);
        }
    }

    return 0;
}

s32 AudioSeqCmd_SetNoteTranspose(void *voice, u32 *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = Audio_U32ToSeqCmd(cmd);
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    s8 delta = (s8)(seq_cmd->w0 >> 16);
    u16 base = (b0 == 0U) ? (u16)v->current_note : (u16)v->base_note;
    s16 next_note = (s16)(base + (u16)delta);

    if (next_note < 0) {
        next_note = 0;
    } else if ((u32)(u16)next_note >= 0x80U) {
        next_note = 0x7F;
    }
    v->current_note = next_note;
    v->fine_tune = (s8)(u16)(seq_cmd->w0 >> 16);

    if ((AudioVoice_FindGroupChannelAlias(v) & 0xFF) != 0) {
        AudioMidi_SetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank, (s8)v->current_note);
    }

    seq_cmd->w0 = 4U;
    return AudioSeqCmd_WaitTicks(v, cmd) & 0xFF;
}

s32 AudioSeqCmd_SetSample(void *voice, void *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    AudioSampleTemp *tmp = Audio_GetSampleTemp();
    s16 sample_id = (s16)((seq_cmd->w0 >> 8) & 0xFFFFU);

    if (AudioBank_LookupSample(sample_id, tmp) == 0) {
        u8 mode = (u8)(seq_cmd->w0 >> 24);
        u32 vol = (u32)(u16)(v->volume_fixed >> 16);
        u32 arg = seq_cmd->w1;

        switch ((AudioSampleMode)mode) {
        case AUDIO_SAMPLE_MODE_DIRECT:
            tmp->mapped_addr = (s32)arg;
            break;
        case AUDIO_SAMPLE_MODE_INV_VOL: {
            u32 inv = 0x7FU - vol;
            u32 prod = inv * arg;
            u32 q = prod / 127U;

            tmp->mapped_addr = (s32)((q + ((prod - q) >> 1)) >> 6);
            break;
        }
        case AUDIO_SAMPLE_MODE_VOL_SCALE: {
            u32 prod = vol * arg;
            u32 q = prod / 127U;

            tmp->mapped_addr = (s32)((q + ((prod - q) >> 1)) >> 6);
            break;
        }
        default:
            tmp->mapped_addr = 0;
            break;
        }

        if ((u32)tmp->mapped_addr >= (u32)tmp->sample_length) {
            tmp->mapped_addr = tmp->sample_length - 1;
        }
        AudioChannel_InitVoice((s32)(u8)v->voice_handle_id, tmp, ((v->flags & 0x200U) == 0U) ? 1 : 0);
        v->sample_base_and_key = (u32)tmp->base_and_key;
        v->flags |= 0x20U;
        v->sample_loop_info = tmp->loop_info;
    }

    return 0;
}

s32 AudioSeqCmd_StartLoop(void *voice, void *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u32 loop_ticks = (u32)(u16)(seq_cmd->w1 >> 16);

    if ((b0 & 3U) != 0U) {
        v->flags |= 0x8000U;
    } else {
        v->flags &= ~0x8000U;
    }

    if (((seq_cmd->w1 >> 8) & 1U) != 0U) {
        TwineBitStream_ShiftLeftByte(&loop_ticks);
    } else {
        AudioSeq_ScaleTicksByTempo(&loop_ticks, v);
    }

    if (loop_ticks == 0U) {
        v->flags &= ~0x4000U;
    } else {
        u8 b1_u8 = (u8)(seq_cmd->w0 >> 16);
        s8 b1_s8 = (s8)b1_u8;
        s8 b2_s8 = (s8)(seq_cmd->w0 >> 8);

        v->loop_duration = loop_ticks;
        v->flags |= 0x4000U;
        if (b2_s8 < 0) {
            v->loop_step = (b1_s8 >= 0) ? b1_s8 : (s8)(-b1_s8);
            v->loop_count = (s8)(-b2_s8);
            v->loop_counter = loop_ticks >> 1;
        } else {
            if (b1_s8 >= 0) {
                v->loop_step = b1_s8;
                v->loop_counter = 0U;
            } else if (b2_s8 != 0) {
                b2_s8--;
                v->loop_step = (s8)(0x64 - (s32)b1_u8);
                v->loop_counter = 0U;
            } else {
                v->loop_step = (s8)(-b1_s8);
                v->loop_counter = loop_ticks >> 1;
            }
            v->loop_count = b2_s8;
        }
    }

    return 0;
}

s32 AudioSeqCmd_PortamentoSlide(void *voice, u32 *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = Audio_U32ToSeqCmd(cmd);
    const u16 *ratio_tbl = Audio_GetSemitoneRatioTable();
    u32 packed_sample = v->sample_base_and_key;
    u32 cur_rate = packed_sample & 0xFFFFFFU;
    u32 target_rate = (seq_cmd->w0 >> 8) & 0xFFFFU;
    u8 base_key = (u8)(packed_sample >> 24);

    if (cur_rate != target_rate) {
        u32 octave = 0U;
        u32 next_oct = 1U;
        u32 ratio;
        u32 norm;
        s32 semi = 0xB;

        if (cur_rate < target_rate) {
            ratio = (target_rate << 12) / cur_rate;
            while ((next_oct < 0xBU) && (((ratio >> 12) >> next_oct) != 0U)) {
                octave = next_oct;
                next_oct = octave + 1U;
            }
            norm = ratio / (1U << octave);
            while (ratio_tbl[semi] >= norm) {
                semi--;
            }
            v->current_note = (s16)(base_key + (octave * 0xCU) + (u32)semi);
            v->fine_tune = (s8)(((norm - ratio_tbl[semi]) * 100U) /
                                ((u32)ratio_tbl[semi + 1] - (u32)ratio_tbl[semi]));
        } else {
            ratio = (cur_rate << 12) / target_rate;
            while ((next_oct < 0xBU) && (((ratio >> 12) >> next_oct) != 0U)) {
                octave = next_oct;
                next_oct = octave + 1U;
            }
            norm = ratio / (1U << octave);
            while (ratio_tbl[semi] >= norm) {
                semi--;
            }
            v->current_note = (s16)((s32)base_key - (s32)(octave * 0xCU) - semi);
            v->fine_tune = (s8)(-(s8)(((norm - ratio_tbl[semi]) * 100U) /
                                      ((u32)ratio_tbl[semi + 1] - (u32)ratio_tbl[semi])));
        }
    } else {
        v->current_note = (s16)base_key;
        v->fine_tune = 0;
    }

    v->flags |= 0x100U;
    return 0;
}

s32 AudioSeqCmd_ScaleVolume(void *voice, void *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b1 = (u8)(seq_cmd->w0 >> 16);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u8 b6 = (u8)(seq_cmd->w1 >> 8);
    u8 b7 = (u8)seq_cmd->w1;
    u32 base_vol = (b6 == 0U) ? v->volume_fixed : v->base_volume_fixed;
    u32 vol = ((base_vol * (u32)b2) >> 7) + ((u32)b1 << 16);
    u16 patch_id;

    if (vol > 0x7F0000U) {
        vol = 0x7F0000U;
    }

    patch_id = (u16)((u32)b0 | ((u32)b7 << 8));
    if (patch_id != 0U) {
        s32 curve_addr = AudioBank_LookupPatchEntry((s16)patch_id);

        if (curve_addr != 0) {
            u8 *curve = (OpaquePtr)(uintptr_t)(u32)(curve_addr);
            u32 idx = vol >> 16;

            if (idx < 0x7FU) {
                u8 c0 = curve[idx];

                vol = ((u32)c0 << 16) + ((u32)(curve[idx + 1U] - c0) * (vol & 0xFFFFU));
            } else {
                vol = (u32)curve[idx] << 16;
            }
        }
    }

    v->volume_fixed = vol;
    return 0;
}

s32 AudioSeqCmd_StartEnvelope(void *voice, void *cmd, s32 is_release) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b1 = (u8)(seq_cmd->w0 >> 16);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u8 b7 = (u8)seq_cmd->w1;
    u32 duration = (u32)(u16)(seq_cmd->w1 >> 16);
    s32 steps;
    u32 raw_target;
    u32 final_target;
    u16 patch_id;

    v->env_duration = (s32)duration;
    if (((seq_cmd->w1 >> 8) & 1U) != 0U) {
        TwineBitStream_ShiftLeftByte(&duration);
    } else {
        AudioSeq_ScaleTicksByTempo(&duration, v);
    }
    v->env_duration = (s32)duration;

    steps = (s32)AudioUtil_ShiftRightByte(duration);
    if (steps == 0) {
        steps = 1;
    }

    raw_target = ((v->volume_fixed * (u32)b2) >> 7) + ((u32)b1 << 16);
    if (raw_target > 0x7F0000U) {
        raw_target = 0x7F0000U;
    }

    final_target = raw_target;
    patch_id = (u16)((u32)b0 | ((u32)b7 << 8));
    if (patch_id != 0U) {
        s32 curve_addr = AudioBank_LookupPatchEntry((s16)patch_id);

        if (curve_addr != 0) {
            u8 *curve = (OpaquePtr)(uintptr_t)(u32)(curve_addr);
            u32 idx = raw_target >> 16;

            if (idx < 0x7FU) {
                u8 c0 = curve[idx];

                final_target = ((u32)c0 << 16) + ((u32)(curve[idx + 1U] - c0) * (raw_target & 0xFFFFU));
            } else {
                final_target = (u32)curve[idx] << 16;
            }
        }
    }

    v->env_target = final_target;
    v->volume_fixed = (u32)is_release;
    v->flags |= 0x20000U;
    v->env_step = (s32)(final_target - (u32)is_release) / steps;
    return 0;
}

s32 AudioSeqCmd_SetVolumeRandom(void *voice, u32 *cmd) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = Audio_U32ToSeqCmd(cmd);
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b1 = (u8)(seq_cmd->w0 >> 16);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u8 b6 = (u8)(seq_cmd->w1 >> 8);
    u8 b7 = (u8)seq_cmd->w1;
    u32 min_note;
    u32 max_note;
    u8 fine_val;
    u32 span;
    u32 picked_note;

    if (b6 == 0U) {
        min_note = b2;
        max_note = b0;
        if (max_note < min_note) {
            u32 tmp = min_note;

            min_note = max_note;
            max_note = tmp;
        }
    } else {
        s16 lo = (s16)(v->current_note - (s16)b2);
        s16 hi_n = (s16)(v->current_note + (s16)b0);

        if (lo < 0) {
            min_note = 0U;
        } else if (lo >= 0x80) {
            min_note = 0x7FU;
        } else {
            min_note = (u32)(u16)lo;
        }

        if (hi_n < 0) {
            max_note = 0U;
        } else if (hi_n >= 0x80) {
            max_note = 0x7FU;
        } else {
            max_note = (u32)(u16)hi_n;
        }
    }

    if (b7 != 0U) {
        u32 r = (u32)(AudioMath_NextRandom16() & 0xFFFF);

        fine_val = (u8)((r % 201U) - 100U);
    } else {
        fine_val = b1;
    }

    span = (max_note - min_note) + 1U;
    picked_note = min_note + ((u32)(AudioMath_NextRandom16() & 0xFFFF) % span);
    seq_cmd->w1 = 0U;
    seq_cmd->w0 = ((u32)fine_val << 16) | (picked_note << 8) | 0x19U;
    v->current_note = (s16)(picked_note & 0x7FU);
    v->fine_tune = (s8)(u16)(seq_cmd->w0 >> 16);

    if ((AudioVoice_FindGroupChannelAlias(v) & 0xFF) != 0) {
        AudioMidi_SetChannelProgram((s32)v->midi_channel, (s32)v->midi_bank, (s8)v->current_note);
    }

    seq_cmd->w0 = 4U;
    AudioSeqCmd_WaitTicks(v, cmd);
    return 0;
}

s32 AudioSeqCmd_SetControllerValue(void *voice, void *cmd, s32 voice_idx) {
    AudioVoice *v = voice;
    AudioSeqCmd *seq_cmd = cmd;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u8 cc_id = (u8)(seq_cmd->w0 >> 16);
    s16 lhs;
    s16 rhs;
    s32 result = 0;
    s16 clamped;

    if (b0 != 0U) {
        lhs = (s16)AudioMidi_GetVoiceController(v, (u8)seq_cmd->w1);
    } else {
        lhs = (s16)AudioVoice_ReadLocalOrGlobalVar(v, seq_cmd->w1);
    }

    if ((u8)voice_idx == (u8)AUDIO_CTRL_OP_ADD_IMM) {
        rhs = (s16)(seq_cmd->w1 >> 8);
    } else if (((seq_cmd->w1 >> 8) & 0xFFU) != 0U) {
        rhs = (s16)AudioMidi_GetVoiceController(v, (u8)(seq_cmd->w1 >> 16));
    } else {
        rhs = (s16)AudioVoice_ReadLocalOrGlobalVar(v, seq_cmd->w1 >> 16);
    }

    switch ((AudioCtrlOp)(u8)voice_idx) {
    case AUDIO_CTRL_OP_ADD:
    case AUDIO_CTRL_OP_ADD_IMM:
        result = (s32)lhs + (s32)rhs;
        break;
    case AUDIO_CTRL_OP_SUB:
        result = (s32)lhs - (s32)rhs;
        break;
    case AUDIO_CTRL_OP_MUL:
        result = (s32)lhs * (s32)rhs;
        break;
    case AUDIO_CTRL_OP_DIV:
        result = (rhs != 0) ? ((s32)lhs / (s32)rhs) : 0;
        break;
    default:
        break;
    }

    if (result < -0x8000) {
        clamped = -0x8000;
    } else if (result > 0x7FFF) {
        clamped = 0x7FFF;
    } else {
        clamped = (s16)result;
    }

    if (b2 != 0U) {
        AudioMidi_SetVoiceController(v, cc_id, clamped);
    } else {
        AudioVoice_WriteLocalOrGlobalVar(v, cc_id, clamped);
    }

    return 0;
}

s32 AudioSeqCmd_AdjustController(s32 voice_idx, void *cmd, s32 flags) {
    AudioVoice *v = Audio_S32ToVoice(voice_idx);
    AudioSeqCmd *seq_cmd = cmd;
    u8 b0 = (u8)(seq_cmd->w0 >> 24);
    u8 b2 = (u8)(seq_cmd->w0 >> 8);
    u8 cc_id = (u8)(seq_cmd->w0 >> 16);
    u8 negate = (u8)(seq_cmd->w1 >> 8);
    s16 lhs;
    s16 rhs;
    s32 matched = 0;

    if (b2 != 0U) {
        lhs = (s16)AudioMidi_GetVoiceController(v, cc_id);
    } else {
        lhs = (s16)AudioVoice_ReadLocalOrGlobalVar(v, cc_id);
    }

    if (b0 != 0U) {
        rhs = (s16)AudioMidi_GetVoiceController(v, (u8)seq_cmd->w1);
    } else {
        rhs = (s16)AudioVoice_ReadLocalOrGlobalVar(v, seq_cmd->w1);
    }

    switch ((AudioCtrlCmpOp)(u8)flags) {
    case AUDIO_CTRL_CMP_EQ:
        matched = ((lhs ^ rhs) == 0);
        break;
    case AUDIO_CTRL_CMP_LT:
        matched = (lhs < rhs);
        break;
    default:
        break;
    }

    if (negate != 0U) {
        matched = !matched;
    }

    if (matched != 0) {
        v->seq_pc = v->seq_base + ((s32)(seq_cmd->w1 >> 16) * 8);
    }

    return 0;
}
