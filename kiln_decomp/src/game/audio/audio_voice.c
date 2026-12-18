/* Modular unit audio/audio_voice: AudioVoice_UpdateEnvelopeTarget, AudioVoice_TriggerNote, AudioVoice_PlayNoteChecked and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioVoice_UpdateEnvelopeTarget(void *voice) {
    AudioVoiceState *v = voice;
    u32 flags = v->flags;

    if ((flags & 0x80000U) == 0U) {
        if ((v->portamento_mode == 1U) && ((flags & 0x2000U) == 0U)) {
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

s32 AudioVoice_TriggerNote(s32 note, u8 channel, u8 group_id) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    AudioVoiceState *last_voice = NULL;
    s32 head_handle = -1;
    s32 prev_idx = 0;
    u32 idx;
    u32 count = gAudioVoice_TriggerNote_Buffer[0];

    if (count != 0U) {
        s16 note_s16 = (s16)(note & 0xFF);

        for (idx = 0U; idx < count; idx++) {
            AudioVoiceState *v = &voices[idx];

            if ((v->voice_index != -1) && (v->midi_channel == channel) && (v->midi_group == group_id)) {
                u32 flags = v->flags;

                if (((flags & 0x10U) != 0U) && ((flags & 0x40000008U) != 8U) && ((TwineChannelTable_IsActive((s32)idx) & 0xFF) != 0)) {
                    u8 root = v->pad_4D;
                    u16 old_base = v->base_note;
                    s32 cents_fixed = (s32)v->transpose_cents << 16;
                    s32 cents_adj = (cents_fixed / 100);

                    last_voice = v;
                    v->trigger_note = note_s16;
                    v->transpose_cents = 0;
                    v->env_cur = 0;
                    v->current_note = (u8)(old_base & 0xFFU);
                    v->base_note = (u16)((s32)note_s16 + ((s32)(old_base & 0xFFU) - (s32)root));
                    v->flags = flags | 0x80800U;
                    v->portamento_pitch = (u32)(((s32)old_base << 16) + cents_adj);
                    AudioHandle_FreeVoice(v);
                    if (head_handle == -1) {
                        v->next_voice = -1;
                        v->prev_voice = -1;
                        head_handle = (s32)AudioHandle_AllocHandle(v);
                    } else {
                        voices[prev_idx & 0xFF].next_voice = v->voice_index;
                        v->prev_voice = prev_idx;
                    }
                    prev_idx = v->voice_index;
                }
            }
        }
    }
    if ((head_handle != -1) && (last_voice != NULL)) {
        AudioVoice_BindGroupChannelAlias(last_voice);
        AudioMidi_SetChannelProgram((s32)last_voice->midi_channel, (s32)last_voice->midi_group, (s8)(last_voice->base_note & 0xFFU));
    }
    return head_handle;
}

s32 AudioVoice_PlayNoteChecked(s32 note, s32 channel, s32 group_id) {
    u8 ch = (u8)(channel & 0xFF);
    u8 grp = (u8)(group_id & 0xFF);
    s32 handle;

    if ((ch == 0xFFU) || ((AudioMidi_GetChannelBank((s32)ch, (s32)grp) & 0xFFU) == 0U)) {
        return -1;
    }
    handle = AudioVoice_TriggerNote(note & 0x7F, ch, grp);
    return handle;
}

s32 AudioVoice_PlayTrackNote(u32 packed_note, u16 seq_id, u8 channel, s32 pitch_offset, u8 pan, u8 reverb, u8 flags, u16 attack_ms, u16 decay_ms, u8 group_id) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    u16 entry_count = 0U;
    AudioTrackEntry *entries = AudioBank_GetTrackEntries((s16)(packed_note >> 16), &entry_count);
    s32 head_handle = -1;
    s32 prev_idx = -1;

    if ((entries != NULL) && ((s32)entry_count > 0)) {
        u32 key = (u32)channel & 0x7FU;
        s32 i;

        for (i = 0; i < (s32)entry_count; i++) {
            AudioTrackEntry *entry = &entries[i];

            if ((entry->instr_id != 0xFFFFU) && (key >= entry->key_min) && (key <= entry->key_max)) {
                s32 note_clamped = (s32)key + (s32)entry->transpose;
                s32 trig_handle;

                if (note_clamped < 0) {
                    note_clamped = 0;
                } else if (note_clamped > 0x7F) {
                    note_clamped = 0x7F;
                }
                if ((reverb == 0xFFU) || ((AudioMidi_GetChannelBank((s32)reverb, (s32)flags) & 0xFFU) == 0U)) {
                    trig_handle = -1;
                } else {
                    trig_handle = AudioVoice_TriggerNote(note_clamped & 0x7F, reverb, flags);
                }
                if (trig_handle == -1) {
                    s32 pan_clamped = 0x80;
                    s32 fine_clamped;
                    u32 sub_packed;

                    if ((entry->pan & 0x80U) == 0U) {
                        pan_clamped = (s32)pan + ((s32)entry->pan - 0x40);
                        if (pan_clamped < 0) {
                            pan_clamped = 0;
                        } else if (pan_clamped > 0x7F) {
                            pan_clamped = 0x7F;
                        }
                    }
                    fine_clamped = (s32)((packed_note >> 8) & 0xFFU) + (s32)entry->fine_tune;
                    if (fine_clamped < 0) {
                        fine_clamped = 0;
                    } else if (fine_clamped > 0xFF) {
                        fine_clamped = 0xFF;
                    }
                    sub_packed = (packed_note & 0xFFU) | ((u32)fine_clamped << 8) | ((u32)entry->instr_id << 16);
                    if ((entry->instr_id & 0xC000U) == 0U) {
                        u8 vel = (u8)((((pitch_offset & 0xFF) * (s32)entry->vel_scale) / 127) & 0xFF);
                        u8 note_arg = (u8)((note_clamped | ((s32)channel & 0x80)) & 0xFF);
                        s32 new_idx = AudioVoice_PlayInstrumentNote(
                            sub_packed, seq_id, (s32)note_arg, vel, (u8)(pan_clamped & 0xFF),
                            reverb, flags, attack_ms, decay_ms, 0U, group_id);

                        if (head_handle == -1) {
                            prev_idx = new_idx;
                            if (prev_idx != -1) {
                                head_handle = (s32)AudioHandle_AllocHandle(&voices[prev_idx & 0xFF]);
                            }
                        } else if (new_idx != -1) {
                            voices[prev_idx & 0xFF].next_voice = new_idx;
                            voices[new_idx & 0xFF].prev_voice = prev_idx;
                            prev_idx = new_idx;
                        }
                    }
                }
            }
        }
    }
    return head_handle;
}

s32 AudioVoice_StartSfx(u32 packed_sfx, s32 handle_id, u8 channel, s32 pitch_offset, u8 pan, u8 reverb, u16 attack_ms, u16 decay_ms, u8 group_id, s16 transpose) {
    u32 sfx_id = packed_sfx >> 16;
    s32 fine_tune = (s32)((packed_sfx >> 8) & 0xFFU) + (s32)transpose;
    u32 adjusted_sfx;
    u32 kind;

    if (fine_tune < 0) {
        fine_tune = 0;
    } else if (fine_tune > 0xFF) {
        fine_tune = 0xFF;
    }
    adjusted_sfx = (packed_sfx & 0xFFFF00FFU) | ((u32)fine_tune << 8);
    kind = sfx_id & 0xC000U;
    if (kind == 0x4000U) {
        AudioSfxEntry *entries = AudioBank_GetSfxEntries((s16)sfx_id);
        s32 key = handle_id & 0x7F;

        if (entries != NULL) {
            AudioSfxEntry *entry = &entries[key];
            s32 pan_val = pitch_offset;
            s32 note_val;
            s32 fine_val;
            u32 sub_packed;

            if (entry->instr_id == 0xFFFFU) {
                return -1;
            }
            if ((entry->pan & 0x80U) != 0U) {
                pan_val = 0x80;
            } else {
                pan_val = ((s32)entries[handle_id & 0xFF].pan - 0x40) + (pan_val & 0xFF);
                if (pan_val < 0) {
                    pan_val = 0;
                } else if (pan_val >= 0x80) {
                    pan_val = 0x7F;
                }
            }
            note_val = (handle_id & 0x7F) + (s32)entry->transpose;
            if (note_val < 0) {
                note_val = 0;
            } else if (note_val > 0x7F) {
                note_val = 0x7F;
            }
            fine_val = fine_tune + (s32)entry->fine_tune;
            if (fine_val < 0) {
                fine_val = 0;
            } else if (fine_val > 0xFF) {
                fine_val = 0xFF;
            }
            sub_packed = (adjusted_sfx & 0xFFU) | ((u32)fine_val << 8) | ((u32)entry->instr_id << 16);
            if ((entry->instr_id & 0xC000U) == 0U) {
                if ((pan != 0xFFU) && ((AudioMidi_GetChannelBank((s32)pan, (s32)reverb) & 0xFFU) != 0U)) {
                    s32 trig = AudioVoice_TriggerNote(note_val & 0x7F, pan, reverb);

                    if (trig != -1) {
                        return trig;
                    }
                }
                return AudioVoice_PlayInstrumentNote(
                    sub_packed, (u16)sfx_id, (note_val | (handle_id & 0x80)) & 0xFF, channel,
                    (u8)(pan_val & 0xFF), pan, reverb, attack_ms, decay_ms, 1U, group_id);
            }
            return AudioVoice_PlayTrackNote(
                sub_packed, (u16)sfx_id, (u8)((note_val | (handle_id & 0x80)) & 0xFF), (s32)channel,
                (u8)(pan_val & 0xFF), pan, reverb, attack_ms, decay_ms, group_id);
        }
        return -1;
    }
    if (kind > 0x4000U) {
        if (kind == 0x8000U) {
            return AudioVoice_PlayTrackNote(
                adjusted_sfx, (u16)(adjusted_sfx >> 16), (u8)(handle_id & 0xFF), (s32)channel,
                (u8)(pitch_offset & 0xFF), pan, reverb, attack_ms, decay_ms, group_id);
        }
        return -1;
    }
    if (kind != 0U) {
        return -1;
    }
    if ((pan != 0xFFU) && ((AudioMidi_GetChannelBank((s32)pan, (s32)reverb) & 0xFFU) != 0U)) {
        s32 trig = AudioVoice_TriggerNote(handle_id & 0x7F, pan, reverb);

        if (trig != -1) {
            return trig;
        }
    }
    return AudioVoice_PlayInstrumentNote(
        adjusted_sfx, (u16)(adjusted_sfx >> 16), handle_id & 0xFF, channel,
        (u8)(pitch_offset & 0xFF), pan, reverb, attack_ms, decay_ms, 1U, group_id);
}

s32 AudioVoice_SetPan(u32 voice_handle, s32 pan) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);
    s32 result = -1;

    while (voice_idx != -1) {
        AudioVoiceState *v = &voices[voice_idx & 0xFF];

        if (v->voice_index != voice_idx) {
            return result;
        }
        {
            u8 grp = ((v->flags & 2U) != 0U) ? v->alias_group : v->midi_group;

            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PAN, voice_idx & 0xFF, (s32)grp, pan & 0xFF);
        }
        voice_idx = v->next_voice;
        result = 0;
    }
    return result;
}

s32 AudioVoice_SetSurroundPan(u32 voice_handle, s32 surround_pan) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);
    s32 result = -1;

    while (voice_idx != -1) {
        AudioVoiceState *v = &voices[voice_idx & 0xFF];

        if (v->voice_index != voice_idx) {
            return result;
        }
        {
            u8 grp = ((v->flags & 2U) != 0U) ? v->alias_group : v->midi_group;

            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_SURROUND_PAN, voice_idx & 0xFF, (s32)grp, surround_pan & 0xFF);
        }
        voice_idx = v->next_voice;
        result = 0;
    }
    return result;
}

s32 AudioVoice_SetPitchScale(u32 voice_handle, s32 pitch_scale) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);
    s32 result = -1;

    if (voice_idx != -1) {
        u32 msb = ((u32)(pitch_scale & 0xFFFF)) >> 7;

        while (voice_idx != -1) {
            AudioVoiceState *v = &voices[voice_idx & 0xFF];
            u8 ch = (u8)(voice_idx & 0xFF);
            u8 grp;

            if (v->voice_index != voice_idx) {
                return result;
            }
            grp = ((v->flags & 2U) != 0U) ? v->alias_group : v->midi_group;
            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_SCALE, (s32)ch, (s32)grp, (s32)(msb & 0xFFU));
            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_SCALE_FINE, (s32)ch, (s32)grp, pitch_scale & 0x7F);
            voice_idx = v->next_voice;
            result = 0;
        }
    }
    return result;
}

s32 AudioVoice_SetPitchBend(u32 voice_handle, s32 pitch_bend) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);
    s32 result = -1;

    if (voice_idx != -1) {
        u32 msb = ((u32)(pitch_bend & 0xFFFF)) >> 7;

        while (voice_idx != -1) {
            AudioVoiceState *v = &voices[voice_idx & 0xFF];
            u8 ch = (u8)(voice_idx & 0xFF);
            u8 grp;

            if (v->voice_index != voice_idx) {
                return result;
            }
            grp = ((v->flags & 2U) != 0U) ? v->alias_group : v->midi_group;
            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_BEND, (s32)ch, (s32)grp, (s32)(msb & 0xFFU));
            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_BEND_FINE, (s32)ch, (s32)grp, pitch_bend & 0x7F);
            voice_idx = v->next_voice;
            result = 0;
        }
    }
    return result;
}

s32 AudioVoice_SetVolume(u32 voice_handle, s32 volume) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);
    s32 result = -1;

    while (voice_idx != -1) {
        AudioVoiceState *v = &voices[voice_idx & 0xFF];

        if (v->voice_index != voice_idx) {
            return result;
        }
        {
            u8 grp = ((v->flags & 2U) != 0U) ? v->alias_group : v->midi_group;

            AudioMidi_SetController7Bit(AUDIO_MIDI_CC_VOLUME, voice_idx & 0xFF, (s32)grp, volume & 0xFF);
        }
        voice_idx = v->next_voice;
        result = 0;
    }
    return result;
}

s32 AudioVoice_StopByHandle(u32 voice_handle) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 result = -1;

    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);

        while (voice_idx != -1) {
            AudioVoiceState *v = &voices[voice_idx & 0xFF];

            if (v->voice_index == voice_idx) {
                result = 0;
                v->flags |= 8U;
            }
            voice_idx = v->next_voice;
        }
    }
    return result;
}

u32 AudioVoice_GetRemainingNoteTime(u32 voice_handle) {
    AudioVoiceState *voices = Audio_GetVoiceTable();
    s32 voice_idx = AudioHandle_ResolveVoiceIndex(voice_handle);

    if (voice_idx != -1) {
        AudioVoiceState *v = &voices[voice_idx & 0xFF];

        if ((v->voice_index == voice_idx) && ((v->flags & 2U) == 0U)) {
            return v->note_time_remaining;
        }
    }
    return 0U;
}
