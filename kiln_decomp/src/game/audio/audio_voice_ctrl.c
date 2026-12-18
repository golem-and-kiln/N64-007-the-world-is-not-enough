/* Modular unit audio/audio_voice_ctrl: AudioVoice_StealOrAllocate, AudioVoice_ClearAndReleaseSlot, AudioVoice_AllocStreamVoice and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

static void AudioVoice_ReturnToFreeList(AudioVoice *voice);

static void AudioVoice_ReturnToFreeList(AudioVoice *voice) {
    u8 voice_idx = (u8)voice->voice_handle_id;
    AudioVoiceSlotLink *free_links = Audio_GetFreeVoiceLinks();
    AudioVoiceSlotLink *link = &free_links[voice_idx];

    voice->seq_base = 0;
    voice->priority = 0U;
    if (link->active == 0U) {
        link->active = 1U;
        if (gAudioVoice_StealOrAllocate_Buffer_1[0] != 0xFFU) {
            link->next_idx = 0xFFU;
            link->prev_idx = gAudioVoice_StealOrAllocate_Buffer_4[0];
            free_links[gAudioVoice_StealOrAllocate_Buffer_4[0]].next_idx = voice_idx;
        } else {
            link->next_idx = 0xFFU;
            link->prev_idx = 0xFFU;
            gAudioVoice_StealOrAllocate_Buffer_1[0] = voice_idx;
        }
        gAudioVoice_StealOrAllocate_Buffer_4[0] = voice_idx;
        if (voice->is_sfx_or_midi != 0U) {
            gAudioVoice_StealOrAllocate_Buffer_2[0]--;
        } else {
            gAudioVoice_StealOrAllocate_Buffer_3[0]--;
        }
    }
    voice->voice_handle_id = -1;
}

u32 AudioVoice_StealOrAllocate(s32 priority, s32 bus_idx, s32 group_mask, s32 is_sfx) {
    AudioVoice *voices = Audio_GetVoices();
    AudioVoiceSlotLink *bus_links = Audio_GetBusLinks();
    u8 *bus_heads = Audio_GetBusHeadVoices();
    AudioBusPriorityLink *bus_prio = Audio_GetBusPriorityLinks();
    AudioVoiceSlotLink *free_links = Audio_GetFreeVoiceLinks();
    u8 limit;
    s32 under_limit;
    s32 cross_steal;
    s32 group_count;
    u8 victim = 0xFFU;
    u16 cur_bus;
    u8 sfx_flag = (u8)is_sfx;
    u8 prio_u8 = (u8)priority;
    u16 gmask_u16 = (u16)group_mask;

    if (gAudioEngine_Init_Buffer_3[0] != 0U) {
        return 0xFFFFFFFFU;
    }

    if (sfx_flag != 0U) {
        limit = gAudioEngine_Init_Buffer_2[0];
        under_limit = gAudioVoice_StealOrAllocate_Buffer_2[0] < limit;
    } else {
        limit = gAudioEngine_Init_Buffer_1[0];
        under_limit = gAudioVoice_StealOrAllocate_Buffer_3[0] < limit;
    }

    cross_steal = 0;
    if (under_limit == 0) {
        cross_steal = limit < gAudioVoice_TriggerNote_Buffer[0];
    }

    s32 group_full = 0;

    group_count = 0;
    if ((u32)(u8)bus_idx < (u32)limit) {
        cur_bus = gAudioBus_ReleaseVoiceSlot_State;
        while ((cur_bus != 0xFFFFU) && ((u32)prio_u8 >= (u32)cur_bus) && (victim == 0xFFU)) {
            u8 v_idx = bus_heads[cur_bus];

            while (v_idx != 0xFFU) {
                if (voices[v_idx].is_sub_note == 0U) {
                    if (voices[v_idx].group_mask == gmask_u16) {
                        group_count++;
                        if ((cross_steal == 0) || (voices[v_idx].is_sfx_or_midi == sfx_flag)) {
                            if ((voices[v_idx].flags & 2U) == 0U) {
                                if ((victim == 0xFFU) || (voices[v_idx].tempo_fixed < voices[victim].tempo_fixed)) {
                                    victim = v_idx;
                                }
                            }
                        }
                    }
                }
                v_idx = bus_links[v_idx].next_idx;
            }
            cur_bus = bus_prio[cur_bus].next_bus;
        }

        if (group_count < (s32)(u8)bus_idx) {
            while ((group_count < (s32)(u8)bus_idx) && (cur_bus != 0xFFFFU)) {
                u8 v_idx = bus_heads[cur_bus];

                while (v_idx != 0xFFU) {
                    if (voices[v_idx].is_sub_note == 0U) {
                        if (voices[v_idx].group_mask == gmask_u16) {
                            group_count++;
                        }
                    }
                    v_idx = bus_links[v_idx].next_idx;
                }
                cur_bus = bus_prio[cur_bus].next_bus;
            }
            if (group_count >= (s32)(u8)bus_idx) {
                group_full = 1;
            }
        } else {
            group_full = 1;
        }
    }

    if (group_full == 0) {
        victim = 0xFFU;
        if ((gAudioVoice_StealOrAllocate_Buffer_1[0] != 0xFFU) && (cross_steal == 0)) {
            victim = gAudioVoice_StealOrAllocate_Buffer_1[0];
        } else {
            cur_bus = gAudioBus_ReleaseVoiceSlot_State;
            if ((u32)prio_u8 < (u32)cur_bus) {
                return 0xFFFFFFFFU;
            }
            while ((cur_bus != 0xFFFFU) && ((u32)prio_u8 >= (u32)cur_bus) && (victim == 0xFFU)) {
                u8 v_idx = bus_heads[cur_bus];

                while (v_idx != 0xFFU) {
                    if (voices[v_idx].is_sub_note == 0U) {
                        if ((cross_steal == 0) || (voices[v_idx].is_sfx_or_midi == sfx_flag)) {
                            if ((voices[v_idx].flags & 2U) == 0U) {
                                if ((victim == 0xFFU) || (voices[v_idx].tempo_fixed < voices[victim].tempo_fixed)) {
                                    victim = v_idx;
                                }
                            }
                        }
                    }
                    v_idx = bus_links[v_idx].next_idx;
                }
                cur_bus = bus_prio[cur_bus].next_bus;
            }
            if (victim == 0xFFU) {
                return 0xFFFFFFFFU;
            }
        }

        if ((u32)prio_u8 < (u32)voices[victim].priority) {
            return 0xFFFFFFFFU;
        }
    }

    if (victim != 0xFFU) {
        if (free_links[victim].active == 1U) {
            AudioVoiceSlotLink *link = &free_links[victim];

            if (link->prev_idx != 0xFFU) {
                free_links[link->prev_idx].next_idx = link->next_idx;
            } else {
                gAudioVoice_StealOrAllocate_Buffer_1[0] = link->next_idx;
            }
            if (link->next_idx != 0xFFU) {
                free_links[link->next_idx].prev_idx = link->prev_idx;
            }
            if (victim == gAudioVoice_StealOrAllocate_Buffer_4[0]) {
                gAudioVoice_StealOrAllocate_Buffer_4[0] = link->prev_idx;
            }
            link->active = 0U;
        } else if (voices[victim].is_sfx_or_midi != 0U) {
            gAudioVoice_StealOrAllocate_Buffer_2[0]--;
        } else {
            gAudioVoice_StealOrAllocate_Buffer_3[0]--;
        }

        if (sfx_flag != 0U) {
            gAudioVoice_StealOrAllocate_Buffer_2[0]++;
        } else {
            gAudioVoice_StealOrAllocate_Buffer_3[0]++;
        }
        return (u32)victim;
    }

    return 0xFFFFFFFFU;
}

void AudioVoice_ClearAndReleaseSlot(void *voice) {
    AudioVoice *v = voice;

    AudioBus_ReleaseVoiceSlot(v);
    AudioVoice_ReturnToFreeList(v);
}

s32 AudioVoice_AllocStreamVoice(s32 priority) {
    u8 prio = (u8)priority;
    s32 voice_idx = (s32)AudioVoice_StealOrAllocate((s32)prio, 0xFF, 0xFFFF, 1);

    if (voice_idx != -1) {
        AudioVoice *voices = Audio_GetVoices();
        AudioVoice *v = &voices[voice_idx];

        v->is_sub_note = 1U;
        v->is_sfx_or_midi = 1U;
        AudioHandle_FreeVoice(v);
        v->voice_handle_id = voice_idx | (s32)0xFFFFFF00U;
        if ((TwineChannelTable_IsActive(voice_idx) & 0xFF) != 0) {
            AudioChannel_StopImmediate(voice_idx);
        }
        v->seq_base = 0;
        AudioBus_AcquireVoiceSlot(v, prio);
    }

    return voice_idx;
}

void AudioVoice_FreeStreamVoice(s32 voice_idx) {
    if (voice_idx != -1) {
        AudioVoice *voices = Audio_GetVoices();
        AudioVoice *v = &voices[voice_idx];

        if ((TwineChannelTable_IsActive(voice_idx) & 0xFF) != 0) {
            AudioChannel_StopImmediate(voice_idx);
        }
        v->voice_handle_id = voice_idx;
        AudioBus_ReleaseVoiceSlot(v);
        AudioVoice_ReturnToFreeList(v);
        v->is_sub_note = 0U;
    }
}

s32 AudioVoice_StopByHandleImmediate(u32 handle) {
    AudioVoice *voices = Audio_GetVoices();
    s32 status = -1;
    s32 voice_id;

    if (gAudioDriver_IsInitializedFlag[0] == 0U) {
        return -1;
    }

    voice_id = AudioHandle_ResolveVoiceIndex(handle);
    while (voice_id != -1) {
        s32 slot_idx = voice_id & 0xFF;
        AudioVoice *v = &voices[slot_idx];
        s32 next_id = v->next_child_voice;

        if (v->voice_handle_id == voice_id) {
            if (v->seq_base != 0) {
                AudioHandle_FreeVoice(v);
                v->tempo_fixed = 0U;
                v->flags &= ~3U;
                AudioBus_ReleaseVoiceSlot(v);
                AudioVoice_ReturnToFreeList(v);
            }
            AudioChannel_KeyOff(slot_idx);
            status = 0;
        }
        voice_id = next_id;
    }

    return status;
}

void AudioVoice_StopAllMatchingFlags(s32 flag_mask) {
    AudioVoice *voices = Audio_GetVoices();
    s32 total = (s32)gAudioVoice_TriggerNote_Buffer[0];
    s32 i;

    for (i = 0; i < total; i++) {
        AudioVoice *v = &voices[i];

        if (v->seq_base != 0) {
            if (((flag_mask & 0xFF) == 0) || (v->is_sfx_or_midi == 0U)) {
                AudioHandle_FreeVoice(v);
                v->tempo_fixed = 0U;
                v->flags &= ~3U;
                AudioBus_ReleaseVoiceSlot(v);
                AudioVoice_ReturnToFreeList(v);
            }
        }
        AudioChannel_KeyOff(i);
    }
}

s32 AudioVoice_FindGroupChannelAlias(void *voice) {
    AudioVoice *v = voice;
    s32 handle_id = v->voice_handle_id;

    if (handle_id != -1) {
        u8 ch = v->midi_channel;

        if (ch != 0xFFU) {
            u8 bank = v->midi_bank;
            u8 slot_u8 = (u8)handle_id;

            if (bank == 0xFFU) {
                if (slot_u8 == Audio_GetSingleChannelAliasTable()[slot_u8]) {
                    return 1;
                }
            } else {
                u8 mapped = (u8)Audio_GetGroupChannelAliasTable()[(bank * 0x10U) + ch];

                if (mapped == slot_u8) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

void AudioVoice_BindGroupChannelAlias(void *voice) {
    AudioVoice *v = voice;
    s32 handle_id = v->voice_handle_id;

    if (handle_id != -1) {
        u8 ch = v->midi_channel;

        if (ch != 0xFFU) {
            u8 bank = v->midi_bank;
            u8 slot_u8 = (u8)handle_id;

            if (bank == 0xFFU) {
                Audio_GetSingleChannelAliasTable()[slot_u8] = slot_u8;
            } else {
                Audio_GetGroupChannelAliasTable()[(bank * 0x10U) + ch] = (s8)slot_u8;
            }
        }
    }
}

void AudioVoice_UnbindGroupChannelAlias(void *voice) {
    AudioVoice *v = voice;
    s32 handle_id = v->voice_handle_id;

    if (handle_id != -1) {
        u8 ch = v->midi_channel;

        if (ch != 0xFFU) {
            u8 bank = v->midi_bank;
            u8 slot_u8 = (u8)handle_id;

            if (bank == 0xFFU) {
                u8 *single_tbl = Audio_GetSingleChannelAliasTable();

                if (single_tbl[slot_u8] == slot_u8) {
                    single_tbl[slot_u8] = 0xFFU;
                }
            } else {
                s8 *grp_tbl = Audio_GetGroupChannelAliasTable();

                if ((u8)grp_tbl[(bank * 0x10U) + ch] == slot_u8) {
                    grp_tbl[(bank * 0x10U) + ch] = (s8)0xFF;
                }
            }
        }
    }
}

void AudioVoice_ResetGroupChannelMap(void) {
    s8 *grp_tbl = Audio_GetGroupChannelAliasTable();
    u8 *single_tbl = Audio_GetSingleChannelAliasTable();
    u32 grp;
    u32 ch;

    for (grp = 0U; grp < 8U; grp++) {
        for (ch = 0U; ch < 0x10U; ch++) {
            grp_tbl[(grp * 0x10U) + ch] = (s8)0xFF;
        }
    }
    for (ch = 0U; ch < 0x20U; ch++) {
        single_tbl[ch] = 0xFFU;
    }
}

s32 AudioVoice_PlayInstrumentNote(u32 packed_note, u16 instr_id, s32 handle_id, u8 channel, u8 velocity, u8 pan, u8 reverb, u16 attack_ms, u16 decay_ms, u8 group_id, u8 flags) {
    u16 prog_id = (u16)(packed_note >> 16);
    u8 priority = (u8)(packed_note >> 8);
    u8 bus_limit = (u8)packed_note;
    s32 instr_ptr = AudioBank_LookupInstrument((s16)prog_id);

    if (instr_ptr != 0) {
        s32 sfx_flag = (handle_id & 0x80) >> 7;
        s32 voice_idx = (s32)AudioVoice_StealOrAllocate((s32)priority, (s32)bus_limit, (s32)instr_id, sfx_flag);

        if (voice_idx != -1) {
            AudioVoice *voices = Audio_GetVoices();
            AudioVoice *v = &voices[voice_idx];
            s32 note_val = handle_id;

            AudioHandle_FreeVoice(v);
            v->flags = (v->flags & 0x10U) | 2U;
            if ((TwineChannelTable_IsActive(voice_idx) & 0xFF) != 0) {
                v->flags |= 1U;
            }
            v->wait_until_tick = 0U;
            if ((handle_id & 0x80) != 0) {
                note_val = handle_id & 0x7F;
                v->is_sfx_or_midi = 1U;
                AudioMidi_ResetChannelControllers(voice_idx & 0xFF, 0xFF);
                v->init_channel = (u8)voice_idx;
                v->init_bank = 0xFFU;
            } else {
                v->is_sfx_or_midi = 0U;
                v->init_channel = pan;
                v->init_bank = reverb;
            }

            v->tempo_fixed = 0x75300000U;
            v->root_instr_id = (s16)prog_id;
            v->group_mask = instr_id;
            v->tempo_scale = 0x400U;
            v->seq_base = instr_ptr;
            v->seq_pc = instr_ptr + ((s32)attack_ms * 8);
            v->base_note = (s16)(note_val & 0xFF);
            v->current_note = v->base_note;
            v->fine_tune = 0;
            v->init_volume = channel;
            v->init_pan = velocity;
            v->next_child_voice = -1;
            v->prev_parent_voice = -1;
            v->saved_seq_base = 0;
            v->init_release_rate = (u8)decay_ms;
            v->init_flags = flags;
            v->voice_handle_id = (s32)(((u32)prog_id << 16) | ((u32)(note_val & 0xFF) << 8) | (u32)voice_idx);
            AudioBus_AcquireVoiceSlot(v, priority);
            if (group_id != 0U) {
                return (s32)AudioHandle_AllocHandle(v);
            }
            return v->voice_handle_id;
        }
    }

    return -1;
}
