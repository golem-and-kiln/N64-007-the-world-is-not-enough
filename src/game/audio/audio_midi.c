/* Modular unit audio/audio_midi: AudioMidi_CopyVoiceControllers, AudioMidi_SetController7Bit, AudioMidi_SetControllerValue and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

static AudioMidiChannelCC *AudioMidi_GetChannelBankPtr(u8 channel, u8 group_id);

void AudioMidi_CopyVoiceControllers(void *dst_voice, void *src_voice) {
    AudioMidi_CopyChannelController(AUDIO_MIDI_CC_VOLUME, dst_voice, src_voice);
    AudioMidi_CopyChannelController(AUDIO_MIDI_CC_PAN, dst_voice, src_voice);
    AudioMidi_CopyChannelController(AUDIO_MIDI_CC_REVERB, dst_voice, src_voice);
    AudioMidi_CopyChannelController(AUDIO_MIDI_CC_PITCH_BEND, dst_voice, src_voice);
    AudioMidi_CopyChannelController(AUDIO_MIDI_CC_PITCH_SCALE, dst_voice, src_voice);
}

static AudioMidiChannelCC *AudioMidi_GetChannelBankPtr(u8 channel, u8 group_id) {
    if (group_id != AUDIO_GROUP_DEFAULT) {
        return Audio_GetGroupMidiCC(group_id) + channel;
    }
    return Audio_GetDefaultMidiCC() + channel;
}

void AudioMidi_SetController7Bit(s32 cc_idx, s32 channel, s32 group_id, s32 value) {
    AudioMidiChannelCC *cc_bank = AudioMidi_GetChannelBankPtr((u8)(channel & 0xFF), (u8)(group_id & 0xFF));

    cc_bank->data[cc_idx & 0xFF] = (u8)(value & 0x7F);
}

void AudioMidi_SetControllerValue(s32 cc_idx, s32 channel, s32 group_id, s32 value) {
    u8 ch = (u8)(channel & 0xFF);
    u8 grp = (u8)(group_id & 0xFF);
    u32 cc = (u32)(cc_idx & 0xFF);
    u32 val_u16 = (u32)(value & 0xFFFF);
    AudioMidiChannelCC *cc_bank = AudioMidi_GetChannelBankPtr(ch, grp);

    if (cc < 0x40U) {
        u32 coarse_idx = cc & 0x1FU;
        cc_bank->data[coarse_idx] = (u8)((val_u16 >> 7) & 0x7FU);
        cc_bank->data[coarse_idx | 0x20U] = (u8)(value & 0x7F);
        return;
    }
    if ((((u32)(cc_idx + 0x80) & 0xFFU) < 2U) || (((u32)(cc_idx + 0x7C) & 0xFFU) < 2U)) {
        u32 base_idx = cc & 0xFEU;
        cc_bank->data[base_idx] = (u8)((val_u16 >> 7) & 0x7FU);
        cc_bank->data[base_idx | 1U] = (u8)(value & 0x7F);
        return;
    }
    cc_bank->data[cc] = (u8)((val_u16 >> 7) & 0x7FU);
}

void AudioMidi_ResetChannelControllers(s32 channel, s32 group_id) {
    u8 ch = (u8)(channel & 0xFF);
    u8 grp = (u8)(group_id & 0xFF);
    AudioMidiChannelCC *cc_bank = AudioMidi_GetChannelBankPtr(ch, grp);
    u32 i;

    for (i = 0U; i < (u32)sizeof(cc_bank->data); i++) {
        cc_bank->data[i] = 0U;
    }
    cc_bank->data[AUDIO_MIDI_CC_VOLUME] = 0x7FU;
    cc_bank->data[AUDIO_MIDI_CC_PAN] = 0x40U;
    cc_bank->data[AUDIO_MIDI_CC_PITCH_BEND] = 0x40U;
    cc_bank->data[AUDIO_MIDI_CC_PITCH_BEND_FINE] = 0U;
    cc_bank->data[AUDIO_MIDI_CC_SUSTAIN] = 0U;
    cc_bank->data[AUDIO_MIDI_CC_PORTAMENTO] = 0U;
    cc_bank->data[AUDIO_MIDI_CC_REVERB] = 0U;
    cc_bank->data[AUDIO_MIDI_CC_SURROUND_PAN] = 0U;
    cc_bank->data[AUDIO_MIDI_CC_PITCH_SCALE] = 0x40U;
    cc_bank->data[AUDIO_MIDI_CC_PITCH_SCALE_FINE] = 0U;
    AudioMidi_SetChannelProgram((s32)ch, (s32)grp, (s8)-1);
    AudioMidi_SetChannelBank((s32)ch, (s32)grp, 0);
}

s32 AudioMidi_GetController14Bit(u8 cc_idx, u8 channel, u8 group_id) {
    AudioMidiChannelCC *cc_bank = AudioMidi_GetChannelBankPtr(channel, group_id);
    u32 cc = (u32)cc_idx;

    if (cc < 0x40U) {
        u32 base_idx = cc & 0x1FU;
        return ((s32)cc_bank->data[base_idx] << 7) | (s32)cc_bank->data[base_idx + 0x20U];
    }
    if ((((u32)((cc_idx + 0x80U) & 0xFFU)) < 2U) || (((u32)((cc_idx + 0x7CU) & 0xFFU)) < 2U)) {
        u32 pair_idx = cc & 0xFEU;
        return ((s32)cc_bank->data[pair_idx] << 7) | (s32)cc_bank->data[pair_idx + 1U];
    }
    if (cc < 0x46U) {
        return (cc_bank->data[cc] >= 0x40U) ? 0x3FFF : 0;
    }
    if (((u32)((cc_idx - 0x60U) & 0xFFU)) < 6U) {
        return 0;
    }
    return (s32)cc_bank->data[cc] << 7;
}

void AudioMidi_CopyChannelController(s32 cc_idx, void *dst_voice, void *src_voice) {
    AudioVoiceState *dst_v = dst_voice;
    AudioVoiceState *src_v = src_voice;
    u8 dst_ch = (u8)(dst_v->voice_index & 0xFF);
    u8 src_ch = (u8)(src_v->voice_index & 0xFF);
    AudioMidiChannelCC *dst_bank = Audio_GetDefaultMidiCC() + dst_ch;
    AudioMidiChannelCC *src_bank = Audio_GetDefaultMidiCC() + src_ch;
    u32 cc = (u32)(cc_idx & 0xFF);

    if (cc < 0x40U) {
        u32 coarse_idx = cc & 0x1FU;
        dst_bank->data[coarse_idx] = src_bank->data[coarse_idx];
        dst_bank->data[coarse_idx + 0x20U] = src_bank->data[coarse_idx + 0x20U];
        return;
    }
    if ((((u32)(cc_idx + 0x80) & 0xFFU) < 2U) || (((u32)(cc_idx + 0x7C) & 0xFFU) < 2U)) {
        u32 pair_idx = cc & 0xFEU;
        dst_bank->data[pair_idx] = src_bank->data[pair_idx];
        dst_bank->data[pair_idx + 1U] = src_bank->data[pair_idx + 1U];
        return;
    }
    dst_bank->data[cc] = src_bank->data[cc];
}

void AudioMidi_SetChannelProgram(s32 channel, s32 group_id, s8 program) {
    s8 *table = Audio_GetChannelProgramTable((u8)(group_id & 0xFF));

    table[channel & 0xFF] = program;
}

u32 AudioMidi_GetChannelProgram(s32 channel, s32 group_id) {
    s8 *table = Audio_GetChannelProgramTable((u8)(group_id & 0xFF));

    return (u32)(u8)table[channel & 0xFF];
}

void AudioMidi_SetChannelBank(s32 channel, s32 group_id, s8 bank) {
    s8 *table = Audio_GetChannelBankTable((u8)(group_id & 0xFF));

    table[channel & 0xFF] = bank;
}

u32 AudioMidi_GetChannelBank(s32 channel, s32 group_id) {
    s8 *table = Audio_GetChannelBankTable((u8)(group_id & 0xFF));

    return (u32)(u8)table[channel & 0xFF];
}

void AudioMidi_InitVoiceModSlots(void *voice) {
    AudioVoiceState *v = voice;

    v->mod_slots[0].entries[0].cc_id = AUDIO_MIDI_CC_VOLUME;
    v->mod_slots[1].entries[0].cc_id = AUDIO_MIDI_CC_PAN;
    v->mod_slots[2].entries[0].cc_id = AUDIO_MIDI_CC_SURROUND_PAN;
    v->mod_slots[3].entries[0].cc_id = AUDIO_MIDI_CC_PITCH_BEND;
    v->mod_slots[6].entries[0].cc_id = AUDIO_MIDI_CC_SUSTAIN;
    v->mod_slots[7].entries[0].cc_id = AUDIO_MIDI_CC_PORTAMENTO;
    v->mod_slots[8].entries[0].cc_id = AUDIO_MIDI_CC_REVERB;

    v->mod_slots[0].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[0].entries[0].scale = 0x100;
    v->mod_slots[0].count = 1U;

    v->mod_slots[1].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[1].entries[0].scale = 0x100;
    v->mod_slots[1].count = 1U;

    v->mod_slots[2].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[2].entries[0].scale = 0x100;
    v->mod_slots[2].count = 1U;

    v->mod_slots[3].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[3].entries[0].scale = 0x100;
    v->mod_slots[3].count = 1U;

    v->mod_slots[5].entries[0].cc_id = AUDIO_MIDI_CC_MOD_WHEEL;
    v->mod_slots[5].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[5].entries[0].scale = 0x100;
    v->mod_slots[5].count = 1U;

    v->mod_slots[6].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[6].entries[0].scale = 0x100;
    v->mod_slots[6].count = 1U;

    v->mod_slots[7].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[7].entries[0].scale = 0x100;
    v->mod_slots[7].count = 1U;

    v->mod_slots[8].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[8].entries[0].scale = 0x100;
    v->mod_slots[8].count = 1U;

    v->mod_slots[4].entries[0].cc_id = AUDIO_MIDI_CC_PITCH_SCALE;
    v->mod_slots[4].entries[0].op = AUDIO_MOD_OP_SET;
    v->mod_slots[4].entries[0].scale = 0x100;
    v->mod_slots[4].count = 1U;
}

s32 AudioMidi_EvalModulationSlot(void *voice, void *slot) {
    AudioVoiceState *v = voice;
    AudioModSlot *mod_slot = slot;
    s32 bipolar_sum = 0;
    s32 result = 0;
    u32 idx;

    for (idx = 0U; idx < (u32)mod_slot->count; idx++) {
        AudioModEntry *entry = &mod_slot->entries[idx];
        u8 cc = entry->cc_id;

        if ((cc == AUDIO_MIDI_CC_PITCH_BEND) ||
            (cc == AUDIO_MIDI_CC_MOD_WHEEL) ||
            (cc == AUDIO_MIDI_CC_PAN) ||
            (cc == AUDIO_MIDI_CC_LFO_0) ||
            (cc == AUDIO_MIDI_CC_LFO_1) ||
            (cc == AUDIO_MIDI_CC_SURROUND_PAN) ||
            (cc == AUDIO_MIDI_CC_PITCH_SCALE)) {
            s32 raw_val;
            s32 scaled;
            s32 clamped;
            s32 next_bipolar;

            switch ((AudioMidiControllerId)cc) {
                case AUDIO_MIDI_CC_LFO_0:
                    raw_val = (s32)v->lfo[0].value * 2;
                    break;
                case AUDIO_MIDI_CC_LFO_1:
                    raw_val = (s32)v->lfo[1].value * 2;
                    break;
                default:
                    raw_val = (AudioMidi_GetController14Bit(cc, v->midi_channel, v->midi_group) & 0xFFFF) - 0x2000;
                    break;
            }
            scaled = (raw_val * entry->scale) >> 8;
            if (scaled < -0x2000) {
                clamped = -0x2000;
            } else if (scaled < 0x2000) {
                clamped = scaled;
            } else {
                clamped = 0x1FFF;
            }

            switch ((AudioModOp)entry->op) {
                case AUDIO_MOD_OP_SET:
                    bipolar_sum = clamped;
                    result = bipolar_sum + 0x2000;
                    break;
                case AUDIO_MOD_OP_ADD:
                    next_bipolar = result + (clamped - 0x2000);
                    if (next_bipolar < -0x2000) {
                        bipolar_sum = -0x2000;
                    } else if (next_bipolar < 0x2000) {
                        bipolar_sum = next_bipolar;
                    } else {
                        bipolar_sum = 0x1FFF;
                    }
                    result = bipolar_sum + 0x2000;
                    break;
                case AUDIO_MOD_OP_MUL:
                    next_bipolar = ((result - 0x2000) * clamped) >> 13;
                    if (next_bipolar < -0x2000) {
                        bipolar_sum = -0x2000;
                    } else if (next_bipolar < 0x2000) {
                        bipolar_sum = next_bipolar;
                    } else {
                        bipolar_sum = 0x1FFF;
                    }
                    result = bipolar_sum + 0x2000;
                    break;
                default:
                    result = bipolar_sum + 0x2000;
                    break;
            }
        } else {
            s32 scaled_u = ((AudioMidi_GetController14Bit(cc, v->midi_channel, v->midi_group) & 0xFFFF) * entry->scale) >> 8;
            u32 sum_u;

            if (scaled_u >= 0x4000) {
                scaled_u = 0x3FFF;
            }
            switch ((AudioModOp)entry->op) {
                case AUDIO_MOD_OP_SET:
                    result = scaled_u;
                    break;
                case AUDIO_MOD_OP_ADD:
                    sum_u = (u32)(result + scaled_u);
                    result = (sum_u < 0x4000U) ? (s32)sum_u : 0x3FFF;
                    break;
                case AUDIO_MOD_OP_MUL:
                    sum_u = (u32)(result * scaled_u) >> 14;
                    result = (sum_u < 0x4000U) ? (s32)sum_u : 0x3FFF;
                    break;
                default:
                    break;
            }
        }
    }
    return result & 0xFFFF;
}

s32 AudioMidi_GetModVolume(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[0]) & 0xFFFF;
}

s32 AudioMidi_GetModPan(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[1]) & 0xFFFF;
}

s32 AudioMidi_GetModSurroundPan(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[2]) & 0xFFFF;
}

s32 AudioMidi_GetModPitchBend(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[3]) & 0xFFFF;
}

s32 AudioMidi_GetModPitchScale(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[4]) & 0xFFFF;
}

s32 AudioMidi_GetModModWheel(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[5]) & 0xFFFF;
}

s32 AudioMidi_GetModSustain(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[6]) & 0xFFFF;
}

s32 AudioMidi_GetModPortamento(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[7]) & 0xFFFF;
}

s32 AudioMidi_GetModReverb(void *voice) {
    AudioVoiceState *v = voice;

    return AudioMidi_EvalModulationSlot(v, &v->mod_slots[8]) & 0xFFFF;
}

u32 AudioMidi_RemapControllerId(u8 cc_id) {
    u8 remapped = cc_id;

    switch ((AudioMidiControllerId)cc_id) {
        case AUDIO_MIDI_CC_PITCH_BEND:
            remapped = AUDIO_MIDI_CC_PITCH_BEND;
            break;
        case AUDIO_MIDI_CC_PITCH_BEND_FINE:
            remapped = AUDIO_MIDI_CC_PITCH_BEND_SENS;
            break;
        case AUDIO_MIDI_CC_PITCH_BEND_SENS:
            remapped = AUDIO_MIDI_CC_LFO_0;
            break;
        case AUDIO_MIDI_CC_SURROUND_PAN:
            remapped = AUDIO_MIDI_CC_LFO_1;
            break;
        case AUDIO_MIDI_CC_PITCH_SCALE:
            remapped = AUDIO_MIDI_CC_SURROUND_PAN;
            break;
        case AUDIO_MIDI_CC_PITCH_SCALE_FINE:
            remapped = AUDIO_MIDI_CC_PITCH_SCALE;
            break;
        default:
            break;
    }
    return (u32)remapped;
}

s32 AudioMidi_GetVoiceController(void *voice, u8 cc_id) {
    AudioVoiceState *v = voice;
    u8 remapped = (u8)AudioMidi_RemapControllerId(cc_id);

    if (remapped == AUDIO_MIDI_CC_LFO_0) {
        return (((s32)v->lfo[0].value * 2) + 0x2000) & 0xFFFF;
    }
    if (remapped == AUDIO_MIDI_CC_LFO_1) {
        return (((s32)v->lfo[1].value * 2) + 0x2000) & 0xFFFF;
    }
    if (v->midi_channel == AUDIO_GROUP_DEFAULT) {
        return 0;
    }
    return AudioMidi_GetController14Bit(cc_id, v->midi_channel, v->midi_group) & 0xFFFF;
}

void AudioMidi_SetVoiceController(void *voice, u8 cc_id, s16 value) {
    AudioVoiceState *v = voice;
    s32 clamped;
    u8 remapped;

    if (value < 0) {
        clamped = 0;
    } else if (value < 0x4000) {
        clamped = (s32)value;
    } else {
        clamped = 0x3FFF;
    }

    remapped = (u8)AudioMidi_RemapControllerId(cc_id);
    if ((remapped < AUDIO_MIDI_CC_LFO_0) || (remapped >= (AUDIO_MIDI_CC_LFO_1 + 1U))) {
        if (v->midi_channel != AUDIO_GROUP_DEFAULT) {
            AudioMidi_SetControllerValue((s32)cc_id, (s32)v->midi_channel, (s32)v->midi_group, clamped & 0xFFFF);
        }
    }
}
