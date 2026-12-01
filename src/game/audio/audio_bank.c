/* Modular unit audio/audio_bank: AudioBank_ResetLoadedStack, AudioBank_LoadPatchGroup, AudioBank_LoadSfxGroup and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

static AudioBankChunk *AudioBank_FindChunkById(void *bank_base, s32 table_offset, u16 target_id);

static AudioBankChunk *AudioBank_FindChunkById(void *bank_base, s32 table_offset, u16 target_id) {
    AudioBankChunk *chunk = Audio_BankChunkAt(bank_base, table_offset);

    while (chunk->next_offset != -1) {
        if (chunk->id == target_id) {
            return chunk;
        }
        chunk = Audio_BankChunkNext(chunk);
    }
    return NULL;
}

void AudioBank_ResetLoadedStack(void) {
    gAudioBank_MountSoundBank_Counter = 0;
}

void AudioBank_LoadPatchGroup(u16 *patch_ids, void *bank_header) {
    AudioBankHeader *hdr = bank_header;
    u16 *id_ptr = patch_ids;

    while (*id_ptr != 0xFFFFU) {
        AudioBankChunk *chunk = AudioBank_FindChunkById(bank_header, hdr->patch_offset, *id_ptr);

        if (chunk != NULL) {
            AudioBank_RegisterPatchEntry((s16)*id_ptr, (s32)(uintptr_t)(&chunk->header_pad_08));
        }
        id_ptr++;
    }
}

void AudioBank_LoadSfxGroup(u16 *sfx_ids, void *bank_header) {
    AudioBankHeader *hdr = bank_header;
    u16 *id_ptr = sfx_ids;

    while (*id_ptr != 0xFFFFU) {
        AudioBankChunk *chunk = AudioBank_FindChunkById(bank_header, hdr->sfx_offset, *id_ptr);

        if (chunk != NULL) {
            AudioBank_RegisterSfxEntry((s16)*id_ptr, (s32)(uintptr_t)(&chunk->header_pad_08));
        }
        id_ptr++;
    }
}

void AudioBank_LoadTrackGroup(u16 *track_ids, void *bank_header) {
    AudioBankHeader *hdr = bank_header;
    u16 *id_ptr = track_ids;

    while (*id_ptr != 0xFFFFU) {
        AudioBankChunk *chunk = AudioBank_FindChunkById(bank_header, hdr->track_offset, *id_ptr);

        if (chunk != NULL) {
            AudioBank_RegisterTrackEntry((s16)*id_ptr, (s32)(uintptr_t)(chunk->payload), chunk->sub_count);
        }
        id_ptr++;
    }
}

void AudioBank_LoadSampleGroup(u16 *sample_ids, s32 sample_data, void *sample_table) {
    if ((AudioBank_RegisterSampleTableAddr(sample_table, AudioMemory_PhysicalToVirtual(sample_data)) & 0xFF) != 0) {
        u16 *id_ptr = sample_ids;

        while (*id_ptr != 0xFFFFU) {
            AudioBank_RemapSampleEntry((s32)*id_ptr, sample_table);
            id_ptr++;
        }
    }
}

void AudioBank_LoadMapGroup(s32 map_group_id, u16 *map_header) {
    AudioBank_RegisterMapGroup((s16)(map_group_id & 0xFFFF), map_header + 2, (s16)*map_header);
}

void AudioBank_UnloadMapGroup(s32 map_group_id) {
    AudioBank_UnregisterMapGroup(map_group_id & 0xFFFF);
}

s32 AudioBank_MountSoundBank(s32 *bank_list, s32 bank_id, s32 sample_addr, void *sample_table, void *bank_info) {
    AudioSoundBankListEntry **stack = Audio_GetLoadedBankStack();
    AudioBankHeader *hdr = bank_info;
    AudioSoundBankListEntry *entry;

    if ((AudioDriver_IsInitializedFlag() == 0U) || (gAudioBank_MountSoundBank_Counter >= AUDIO_MAX_LOADED_BANKS)) {
        return 0;
    }

    entry = (AudioSoundBankListEntry *)bank_list;
    while (entry->next_offset != -1) {
        if (entry->bank_id == (u16)(bank_id & 0xFFFF)) {
            u16 *id_ptr;

            stack[gAudioBank_MountSoundBank_Counter] = entry;

            id_ptr = Audio_BankIdListAt(entry, entry->instr_id_list_offset)->ids;
            while (*id_ptr != 0xFFFFU) {
                AudioBankChunk *chunk = AudioBank_FindChunkById(bank_info, hdr->instr_offset, *id_ptr);

                if (chunk != NULL) {
                    AudioBank_RegisterInstrument((s16)*id_ptr, (s32)(uintptr_t)(&chunk->header_pad_08));
                }
                id_ptr++;
            }

            id_ptr = Audio_BankIdListAt(entry, entry->sample_id_list_offset)->ids;
            if ((AudioBank_RegisterSampleTableAddr(sample_table, AudioMemory_PhysicalToVirtual(sample_addr)) & 0xFF) != 0) {
                while (*id_ptr != 0xFFFFU) {
                    AudioBank_RemapSampleEntry((s32)*id_ptr, sample_table);
                    id_ptr++;
                }
            }

            id_ptr = Audio_BankIdListAt(entry, entry->patch_id_list_offset)->ids;
            while (*id_ptr != 0xFFFFU) {
                AudioBankChunk *chunk = AudioBank_FindChunkById(bank_info, hdr->patch_offset, *id_ptr);

                if (chunk != NULL) {
                    AudioBank_RegisterPatchEntry((s16)*id_ptr, (s32)(uintptr_t)(&chunk->header_pad_08));
                }
                id_ptr++;
            }

            id_ptr = Audio_BankIdListAt(entry, entry->sfx_id_list_offset)->ids;
            while (*id_ptr != 0xFFFFU) {
                AudioBankChunk *chunk = AudioBank_FindChunkById(bank_info, hdr->sfx_offset, *id_ptr);

                if (chunk != NULL) {
                    AudioBank_RegisterSfxEntry((s16)*id_ptr, (s32)(uintptr_t)(&chunk->header_pad_08));
                }
                id_ptr++;
            }

            id_ptr = Audio_BankIdListAt(entry, entry->track_id_list_offset)->ids;
            while (*id_ptr != 0xFFFFU) {
                AudioBankChunk *chunk = AudioBank_FindChunkById(bank_info, hdr->track_offset, *id_ptr);

                if (chunk != NULL) {
                    AudioBank_RegisterTrackEntry((s16)*id_ptr, (s32)(uintptr_t)(chunk->payload), chunk->sub_count);
                }
                id_ptr++;
            }

            if (entry->bank_type == 1U) {
                AudioBankIdList *map_list = Audio_BankIdListAt(entry, entry->map_or_instr_bank_offset);

                AudioBank_RegisterMapGroup((s16)(bank_id & 0xFFFF), &map_list->ids[2], (s16)map_list->ids[0]);
            }
            gAudioBank_MountSoundBank_Counter += 1;
            return 1;
        }
        entry = (AudioSoundBankListEntry *)Audio_ByteOffset(entry, entry->next_offset);
    }
    return 0;
}

s32 AudioBank_UnmountLastBank(void) {
    AudioSoundBankListEntry **stack = Audio_GetLoadedBankStack();

    if ((AudioDriver_IsInitializedFlag() != 0U) && (gAudioBank_MountSoundBank_Counter != 0)) {
        AudioSoundBankListEntry *entry;
        u16 *id_ptr;
        u16 *sample_start;
        u16 *sample_end;

        gAudioBank_MountSoundBank_Counter -= 1;
        entry = stack[gAudioBank_MountSoundBank_Counter];

        id_ptr = Audio_BankIdListAt(entry, entry->instr_id_list_offset)->ids;
        while (*id_ptr != 0xFFFFU) {
            AudioBank_UnregisterInstrument((s32)*id_ptr);
            id_ptr++;
        }

        sample_start = Audio_BankIdListAt(entry, entry->sample_id_list_offset)->ids;
        sample_end = sample_start;
        while (*sample_end != 0xFFFFU) {
            sample_end++;
        }
        while (sample_end > sample_start) {
            sample_end--;
            AudioBank_PurgeSampleTableById(*sample_end);
        }

        id_ptr = Audio_BankIdListAt(entry, entry->patch_id_list_offset)->ids;
        while (*id_ptr != 0xFFFFU) {
            AudioBank_UnregisterPatchEntry((s32)*id_ptr);
            id_ptr++;
        }

        id_ptr = Audio_BankIdListAt(entry, entry->sfx_id_list_offset)->ids;
        while (*id_ptr != 0xFFFFU) {
            AudioBank_UnregisterSfxEntry((s32)*id_ptr);
            id_ptr++;
        }

        id_ptr = Audio_BankIdListAt(entry, entry->track_id_list_offset)->ids;
        while (*id_ptr != 0xFFFFU) {
            AudioBank_UnregisterTrackEntry((s32)*id_ptr);
            id_ptr++;
        }

        if (entry->bank_type == 1U) {
            AudioBank_UnregisterMapGroup((s32)entry->bank_id);
        }
        return 1;
    }
    return 0;
}

s32 AudioBank_CheckReadyStub(void) {
    return 0;
}

s32 AudioBank_StartMusicWithCallback(u16 bank_id, u16 seq_id, s32 flags, s32 *out_handle, u8 bus_idx) {
    AudioSoundBankListEntry **stack = Audio_GetLoadedBankStack();
    s32 i;

    if (AudioDriver_IsInitializedFlag() != 0U) {
        for (i = 0; i < gAudioBank_MountSoundBank_Counter; i++) {
            AudioSoundBankListEntry *entry = stack[i];

            if (entry->bank_id == bank_id) {
                if (entry->bank_type == 0U) {
                    AudioSongCueEntry *song = (AudioSongCueEntry *)Audio_ByteOffset(entry, entry->song_cue_table_offset + 8);
                    void *drum_bank = Audio_ByteOffset(entry, entry->drum_bank_offset + 8);
                    void *instr_bank = Audio_ByteOffset(entry, entry->map_or_instr_bank_offset + 8);

                    while (song->song_id != 0xFFFFU) {
                        if (song->song_id == seq_id) {
                            s32 result;

                            if (bus_idx != 0U) {
                                result = AudioSeq_StartPlayer(instr_bank, drum_bank, song, (OpaquePtr)(uintptr_t)(u32)(flags), out_handle);
                            } else {
                                TwineEngineLock_Acquire();
                                result = AudioSeq_StartPlayer(instr_bank, drum_bank, song, (OpaquePtr)(uintptr_t)(u32)(flags), out_handle);
                                TwineEngineLock_Release();
                            }
                            return result;
                        }
                        song = Audio_SongCueNext(song);
                    }
                }
                return -1;
            }
        }
    }
    return -1;
}

s32 AudioBank_StartMusicTrack(u16 bank_id, u16 seq_id, s32 flags, s32 *out_handle) {
    AudioSoundBankListEntry **stack = Audio_GetLoadedBankStack();
    s32 i;

    if (AudioDriver_IsInitializedFlag() != 0U) {
        for (i = 0; i < gAudioBank_MountSoundBank_Counter; i++) {
            AudioSoundBankListEntry *entry = stack[i];

            if (entry->bank_id == bank_id) {
                if (entry->bank_type == 0U) {
                    AudioSongCueEntry *song = (AudioSongCueEntry *)Audio_ByteOffset(entry, entry->song_cue_table_offset + 8);
                    void *drum_bank = Audio_ByteOffset(entry, entry->drum_bank_offset + 8);
                    void *instr_bank = Audio_ByteOffset(entry, entry->map_or_instr_bank_offset + 8);

                    while (song->song_id != 0xFFFFU) {
                        if (song->song_id == seq_id) {
                            s32 result;

                            TwineEngineLock_Acquire();
                            result = AudioSeq_StartPlayer(instr_bank, drum_bank, song, (OpaquePtr)(uintptr_t)(u32)(flags), out_handle);
                            TwineEngineLock_Release();
                            return result;
                        }
                        song = Audio_SongCueNext(song);
                    }
                }
                return -1;
            }
        }
    }
    return -1;
}
