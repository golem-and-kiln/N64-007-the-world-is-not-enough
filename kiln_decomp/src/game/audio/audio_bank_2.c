/* Modular unit audio/audio_bank_2: AudioBank_RegisterSfxEntry, AudioBank_UnregisterSfxEntry, AudioBank_RegisterTrackEntry and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

static void *Audio_CompareFnAsPtr(AudioCompareFn fn);

static void *Audio_CompareFnAsPtr(AudioCompareFn fn) {
    union {
        AudioCompareFn fn_ptr;
        void *raw_ptr;
    } conv;

    conv.fn_ptr = fn;
    return conv.raw_ptr;
}

s32 AudioBank_RegisterSfxEntry(s16 sfx_id, s32 data_ptr) {
    AudioIdRefEntry *table = Audio_GetSfxTable();
    s32 count;
    s32 idx;
    u16 target_id = (u16)sfx_id;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterSfxEntry_State;
    idx = 0;
    if (count > 0) {
        while ((idx < count) && (table[idx].id < target_id)) {
            idx++;
        }
        if (idx < gAudioBank_RegisterSfxEntry_State) {
            if (table[idx].id == target_id) {
                table[idx].ref_count++;
                TwineEngineLock_Release();
                return 0;
            }
            if (gAudioBank_RegisterSfxEntry_State < AUDIO_MAX_SFX_ENTRIES) {
                s32 shift_idx;

                for (shift_idx = gAudioBank_RegisterSfxEntry_State - 1; shift_idx >= idx; shift_idx--) {
                    table[shift_idx + 1] = table[shift_idx];
                }
            } else {
                TwineEngineLock_Release();
                return 0;
            }
        }
    }

    if (gAudioBank_RegisterSfxEntry_State >= AUDIO_MAX_SFX_ENTRIES) {
        TwineEngineLock_Release();
        return 0;
    }

    gAudioBank_RegisterSfxEntry_State++;
    table[idx].id = target_id;
    table[idx].data_ptr = data_ptr;
    table[idx].ref_count = 1U;
    TwineEngineLock_Release();
    return 1;
}

s32 AudioBank_UnregisterSfxEntry(s32 sfx_id) {
    AudioIdRefEntry *table = Audio_GetSfxTable();
    u16 target_id = (u16)sfx_id;
    s32 count;
    s32 idx;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterSfxEntry_State;
    idx = 0;
    while ((idx < count) && (table[idx].id != target_id)) {
        idx++;
    }

    if (idx != count) {
        table[idx].ref_count--;
        if (table[idx].ref_count == 0U) {
            s32 shift_idx;

            for (shift_idx = idx + 1; shift_idx < gAudioBank_RegisterSfxEntry_State; shift_idx++) {
                table[shift_idx - 1] = table[shift_idx];
            }
            gAudioBank_RegisterSfxEntry_State--;
            TwineEngineLock_Release();
            return 1;
        }
    }

    TwineEngineLock_Release();
    return 0;
}

s32 AudioBank_RegisterTrackEntry(s16 track_id, s32 data_ptr, s16 flags) {
    AudioTrackRegEntry *table = Audio_GetTrackTable();
    u16 target_id = (u16)track_id;
    s32 count;
    s32 idx;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterTrackEntry_Counter;
    idx = 0;
    if (count > 0) {
        while ((idx < count) && (table[idx].id < target_id)) {
            idx++;
        }
        count = gAudioBank_RegisterTrackEntry_Counter;
        if (idx < count) {
            if (table[idx].id == target_id) {
                table[idx].ref_count++;
                TwineEngineLock_Release();
                return 0;
            }
            if (count < AUDIO_MAX_TRACK_ENTRIES) {
                s32 shift_idx;

                for (shift_idx = count - 1; shift_idx >= idx; shift_idx--) {
                    table[shift_idx + 1] = table[shift_idx];
                }
            } else {
                TwineEngineLock_Release();
                return 0;
            }
        }
    }

    if (gAudioBank_RegisterTrackEntry_Counter >= AUDIO_MAX_TRACK_ENTRIES) {
        TwineEngineLock_Release();
        return 0;
    }

    gAudioBank_RegisterTrackEntry_Counter++;
    table[idx].id = target_id;
    table[idx].data_ptr = data_ptr;
    table[idx].flags = (u16)flags;
    table[idx].ref_count = 1U;
    TwineEngineLock_Release();
    return 1;
}

s32 AudioBank_UnregisterTrackEntry(s32 track_id) {
    AudioTrackRegEntry *table = Audio_GetTrackTable();
    u16 target_id = (u16)track_id;
    s32 count;
    s32 idx;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterTrackEntry_Counter;
    idx = 0;
    while ((idx < count) && (table[idx].id != target_id)) {
        idx++;
    }

    if (idx != count) {
        table[idx].ref_count--;
        if (table[idx].ref_count == 0U) {
            s32 shift_idx;

            for (shift_idx = idx + 1; shift_idx < gAudioBank_RegisterTrackEntry_Counter; shift_idx++) {
                table[shift_idx - 1] = table[shift_idx];
            }
            gAudioBank_RegisterTrackEntry_Counter--;
            TwineEngineLock_Release();
            return 1;
        }
    }

    TwineEngineLock_Release();
    return 0;
}

s32 AudioBank_RegisterPatchEntry(s16 patch_id, s32 data_ptr) {
    AudioIdRefEntry *table = Audio_GetPatchTable();
    u16 target_id = (u16)patch_id;
    s32 count;
    s32 idx;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterPatchEntry_State;
    idx = 0;
    if (count > 0) {
        while ((idx < count) && (table[idx].id < target_id)) {
            idx++;
        }
        if (idx < gAudioBank_RegisterPatchEntry_State) {
            if (table[idx].id == target_id) {
                TwineEngineLock_Release();
                table[idx].ref_count++;
                return 0;
            }
            if (gAudioBank_RegisterPatchEntry_State < AUDIO_MAX_PATCH_ENTRIES) {
                s32 shift_idx;

                for (shift_idx = gAudioBank_RegisterPatchEntry_State - 1; shift_idx >= idx; shift_idx--) {
                    table[shift_idx + 1] = table[shift_idx];
                }
            } else {
                TwineEngineLock_Release();
                return 0;
            }
        }
    }

    if (gAudioBank_RegisterPatchEntry_State >= AUDIO_MAX_PATCH_ENTRIES) {
        TwineEngineLock_Release();
        return 0;
    }

    gAudioBank_RegisterPatchEntry_State++;
    table[idx].id = target_id;
    table[idx].data_ptr = data_ptr;
    table[idx].ref_count = 1U;
    TwineEngineLock_Release();
    return 1;
}

s32 AudioBank_UnregisterPatchEntry(s32 patch_id) {
    AudioIdRefEntry *table = Audio_GetPatchTable();
    u16 target_id = (u16)patch_id;
    s32 count;
    s32 idx;

    TwineEngineLock_Acquire();
    count = gAudioBank_RegisterPatchEntry_State;
    idx = 0;
    while ((idx < count) && (table[idx].id != target_id)) {
        idx++;
    }

    if (idx != count) {
        table[idx].ref_count--;
        if (table[idx].ref_count == 0U) {
            s32 shift_idx;

            for (shift_idx = idx + 1; shift_idx < gAudioBank_RegisterPatchEntry_State; shift_idx++) {
                table[shift_idx - 1] = table[shift_idx];
            }
            gAudioBank_RegisterPatchEntry_State--;
            TwineEngineLock_Release();
            return 1;
        }
    }

    TwineEngineLock_Release();
    return 0;
}

s32 AudioBank_RegisterSampleTable(u16 *table_ptr, s32 entry_count) {
    AudioSampleTableReg *tables = Audio_GetSampleTables();
    void *raw_entries = table_ptr;
    AudioSampleEntry *entries = raw_entries;
    s32 count = gAudioBank_RegisterSampleTable_State;
    s32 idx = 0;

    while ((idx < count) && (tables[idx].entries != entries)) {
        idx++;
    }

    if (idx == count) {
        u16 total_entries = 0U;
        u16 i;

        if (idx >= AUDIO_MAX_SAMPLE_TABLES) {
            return 0;
        }
        while (entries[total_entries].sample_id != 0xFFFFU) {
            total_entries++;
        }

        TwineEngineLock_Acquire();
        tables[gAudioBank_RegisterSampleTable_State].entries = entries;
        tables[gAudioBank_RegisterSampleTable_State].entry_count = (s32)total_entries;
        tables[gAudioBank_RegisterSampleTable_State].base_offset = entry_count;
        for (i = 0U; i < total_entries; i++) {
            entries[i].ref_count = 0U;
        }
        gAudioBank_RegisterSampleTable_State++;
        TwineEngineLock_Release();
        return 1;
    }

    return 1;
}

s32 AudioBank_UnregisterSampleTable(void *table_ptr) {
    AudioSampleTableReg *tables = Audio_GetSampleTables();
    AudioSampleEntry *entries = table_ptr;
    s32 count = gAudioBank_RegisterSampleTable_State;
    s32 idx = 0;

    while ((idx < count) && (tables[idx].entries != entries)) {
        idx++;
    }

    if (idx != count) {
        s32 shift_idx;

        TwineEngineLock_Acquire();
        for (shift_idx = idx + 1; shift_idx < gAudioBank_RegisterSampleTable_State; shift_idx++) {
            tables[shift_idx - 1] = tables[shift_idx];
        }
        gAudioBank_RegisterSampleTable_State--;
        TwineEngineLock_Release();
        return 1;
    }

    return 0;
}

s32 AudioBank_RemapSampleEntry(s32 sample_id, u16 *table_ptr) {
    AudioSampleTableReg *tables = Audio_GetSampleTables();
    void *raw_entries = table_ptr;
    AudioSampleEntry *entries = raw_entries;
    u16 target_id = (u16)sample_id;
    u32 count = (u32)gAudioBank_RegisterSampleTable_State;
    u32 table_idx = 0U;
    s32 entry_idx = 0;

    while ((table_idx < count) && (tables[table_idx].entries != entries)) {
        table_idx++;
    }

    while (entries[entry_idx].sample_id != 0xFFFFU) {
        if (entries[entry_idx].sample_id == target_id) {
            if (entries[entry_idx].ref_count == 0U) {
                entries[entry_idx].mapped_addr = entries[entry_idx].rom_offset + tables[table_idx].base_offset;
                AudioDriver_CallbackStubB();
            }
            entries[entry_idx].ref_count++;
        }
        entry_idx++;
    }

    return 1;
}

s32 AudioBank_PurgeSampleTable(void *table_ptr) {
    AudioSampleTableReg *tables = Audio_GetSampleTables();
    u16 target_id = (u16)(s32)(uintptr_t)(table_ptr);
    u32 table_idx = 0U;
    s32 matched = 0;

    while (table_idx < (u32)gAudioBank_RegisterSampleTable_State) {
        AudioSampleEntry *entries = tables[table_idx].entries;
        s32 any_active = 0;
        s32 entry_idx = 0;

        while (entries[entry_idx].sample_id != 0xFFFFU) {
            if (entries[entry_idx].sample_id == target_id) {
                entries[entry_idx].ref_count--;
                matched = 1;
                if (entries[entry_idx].ref_count == 0U) {
                    AudioDriver_CallbackStubC();
                    matched = 1;
                }
            }
            if (entries[entry_idx].ref_count != 0U) {
                any_active = 1;
            }
            entry_idx++;
        }

        if (matched != 0) {
            if (any_active != 0) {
                return 1;
            }
            {
                AudioSampleEntry *target_table = tables[table_idx].entries;
                s32 remove_idx = 0;

                while ((remove_idx < gAudioBank_RegisterSampleTable_State) && (tables[remove_idx].entries != target_table)) {
                    remove_idx++;
                }
                if (remove_idx != gAudioBank_RegisterSampleTable_State) {
                    s32 shift_idx;

                    TwineEngineLock_Acquire();
                    for (shift_idx = remove_idx + 1; shift_idx < gAudioBank_RegisterSampleTable_State; shift_idx++) {
                        tables[shift_idx - 1] = tables[shift_idx];
                    }
                    gAudioBank_RegisterSampleTable_State--;
                    TwineEngineLock_Release();
                    return 1;
                }
            }
            return 1;
        }
        table_idx++;
    }

    return 0;
}

s32 AudioBank_RegisterMapGroup(s16 group_id, void *entries, s16 entry_count) {
    AudioMapGroupReg *groups = Audio_GetMapGroups();
    VoiceAudioMapEntry *map_entries = entries;
    u16 target_id = (u16)group_id;
    s32 count = gAudioBank_RegisterMapGroup_State;
    s32 idx = 0;

    while ((idx < count) && ((u16)groups[idx].group_id != target_id)) {
        idx++;
    }

    if ((idx == count) && (idx < AUDIO_MAX_MAP_GROUPS)) {
        s32 i;

        TwineEngineLock_Acquire();
        groups[gAudioBank_RegisterMapGroup_State].group_id = group_id;
        groups[gAudioBank_RegisterMapGroup_State].entry_count = entry_count;
        groups[gAudioBank_RegisterMapGroup_State].entries = map_entries;
        for (i = 0; i < (s32)(u16)entry_count; i++) {
            map_entries[i].bus_state = 0x1F;
        }
        gAudioBank_RegisterMapGroup_State++;
        TwineEngineLock_Release();
        return 1;
    }

    return 0;
}

s32 AudioBank_UnregisterMapGroup(s32 group_id) {
    AudioMapGroupReg *groups = Audio_GetMapGroups();
    u16 target_id = (u16)group_id;
    s32 count = gAudioBank_RegisterMapGroup_State;
    s32 idx = 0;

    while ((idx < count) && ((u16)groups[idx].group_id != target_id)) {
        idx++;
    }

    if (idx != count) {
        s32 shift_idx;

        TwineEngineLock_Acquire();
        for (shift_idx = idx + 1; shift_idx < gAudioBank_RegisterMapGroup_State; shift_idx++) {
            groups[shift_idx - 1] = groups[shift_idx];
        }
        gAudioBank_RegisterMapGroup_State--;
        TwineEngineLock_Release();
        return 1;
    }

    return 0;
}

s32 AudioBank_RegisterInstrument(s16 instr_id, s32 data_ptr) {
    AudioInstrBucket *buckets = Audio_GetInstrBuckets();
    AudioIdRefEntry *table = Audio_GetInstrTable();
    u16 target_id = (u16)instr_id;
    u32 bucket_idx = (u32)target_id >> 6;
    u16 bucket_count;
    u16 start_idx;
    u16 insert_idx;
    s32 i;

    TwineEngineLock_Acquire();
    bucket_count = buckets[bucket_idx].count;
    if (bucket_count == 0U) {
        start_idx = (u16)gAudioBank_RegisterInstrument_Counter;
        buckets[bucket_idx].start_idx = start_idx;
        insert_idx = start_idx;
    } else {
        s32 offset = 0;

        start_idx = buckets[bucket_idx].start_idx;
        while ((offset < (s32)bucket_count) && (table[(u16)(start_idx + offset)].id < target_id)) {
            offset++;
        }
        insert_idx = (u16)(start_idx + offset);
        if (offset < (s32)buckets[bucket_idx].count) {
            if (table[insert_idx].id == target_id) {
                table[insert_idx].ref_count++;
                TwineEngineLock_Release();
                return 0;
            }
        }
    }

    if (gAudioBank_RegisterInstrument_Counter < AUDIO_MAX_INSTR_ENTRIES) {
        s32 shift_idx;

        for (i = 0; i < AUDIO_INSTR_BUCKET_COUNT; i++) {
            if ((s32)start_idx < (s32)buckets[i].start_idx) {
                buckets[i].start_idx++;
            }
        }
        for (shift_idx = gAudioBank_RegisterInstrument_Counter - 1; shift_idx >= (s32)insert_idx; shift_idx--) {
            table[shift_idx + 1] = table[shift_idx];
        }
        table[insert_idx].id = target_id;
        table[insert_idx].ref_count = 1U;
        table[insert_idx].data_ptr = data_ptr;
        buckets[bucket_idx].count++;
        gAudioBank_RegisterInstrument_Counter++;
        TwineEngineLock_Release();
        return 1;
    }

    TwineEngineLock_Release();
    return 0;
}

s32 AudioBank_UnregisterInstrument(s32 instr_id) {
    AudioInstrBucket *buckets = Audio_GetInstrBuckets();
    AudioIdRefEntry *table = Audio_GetInstrTable();
    u16 target_id = (u16)instr_id;
    u32 bucket_idx = (u32)target_id >> 6;
    u16 bucket_count;

    TwineEngineLock_Acquire();
    bucket_count = buckets[bucket_idx].count;
    if (bucket_count != 0U) {
        u16 start_idx = buckets[bucket_idx].start_idx;
        s32 offset = 0;

        while ((offset < (s32)bucket_count) && (table[(u16)(start_idx + offset)].id != target_id)) {
            offset++;
        }
        if (offset < (s32)buckets[bucket_idx].count) {
            s32 entry_idx = (s32)(u16)(start_idx + offset);

            table[entry_idx].ref_count--;
            if (table[entry_idx].ref_count == 0U) {
                s32 shift_idx;
                s32 i;

                for (shift_idx = entry_idx + 1; shift_idx < gAudioBank_RegisterInstrument_Counter; shift_idx++) {
                    table[shift_idx - 1] = table[shift_idx];
                }
                for (i = 0; i < AUDIO_INSTR_BUCKET_COUNT; i++) {
                    if ((s32)start_idx < (s32)buckets[i].start_idx) {
                        buckets[i].start_idx--;
                    }
                }
                buckets[bucket_idx].count--;
                gAudioBank_RegisterInstrument_Counter--;
            }
        }
    }

    TwineEngineLock_Release();
    return 0;
}

s32 AudioBank_LookupInstrument(s16 instr_id) {
    AudioInstrBucket *buckets = Audio_GetInstrBuckets();
    AudioIdRefEntry *table = Audio_GetInstrTable();
    AudioIdRefEntry *search_key = Audio_GetInstrSearchKey();
    u32 bucket_idx = (u32)(u16)instr_id >> 6;

    gAudioBank_LookupInstrument_State_2 = bucket_idx;
    if (buckets[bucket_idx].count != 0U) {
        u16 start_idx = buckets[bucket_idx].start_idx;
        AudioIdRefEntry *found;

        gAudio_InstrSearchKey = instr_id;
        gAudioBank_LookupInstrument_State_1 = (s32)start_idx;
        found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
            search_key,
            &table[start_idx],
            (s32)buckets[bucket_idx].count,
            (s32)sizeof(AudioIdRefEntry),
            Audio_CompareFnAsPtr(AudioBank_CompareInstrumentId)));
        gAudioBank_LookupInstrument_State_3 = (s32)(uintptr_t)(found);
        if (found == NULL) {
            return 0;
        }
        return found->data_ptr;
    }

    return 0;
}

s32 AudioBank_LookupSample(s16 sample_id, void *out_sample) {
    AudioSampleTableReg *tables = Audio_GetSampleTables();
    AudioSampleInfoOut *dst = out_sample;
    s32 i;

    gAudioBank_LookupSample_Block = sample_id;
    for (i = 0; i < gAudioBank_RegisterSampleTable_State; i++) {
        AudioSampleEntry *found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
            &gAudioBank_LookupSample_Block,
            tables[i].entries,
            (s32)(u16)tables[i].entry_count,
            (s32)sizeof(AudioSampleEntry),
            Audio_CompareFnAsPtr(AudioBank_CompareSampleId)));

        gAudioBank_LookupSample_State_1 = (s32)(uintptr_t)(found);
        if (found != NULL) {
            dst->base_ptr = found->base_ptr;
            dst->zero_field = 0;
            dst->mapped_addr = found->mapped_addr;
            dst->loop_info = found->loop_info;
            dst->rate_masked = (s32)(found->rate_and_flags & 0xFFFFFFU);
            gAudioBank_LookupSample_State_2 = (s32)(uintptr_t)(&found->base_ptr);
            dst->predictor_info = found->predictor_info;
            dst->codec_flags = (u8)(found->rate_and_flags >> 24);
            return 0;
        }
    }

    return -1;
}

s32 AudioBank_LookupPatchEntry(s16 patch_id) {
    AudioIdRefEntry *found;

    gAudio_PatchSearchKey = patch_id;
    found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
        Audio_GetPatchSearchKey(),
        Audio_GetPatchTable(),
        (s32)(u16)gAudioBank_RegisterPatchEntry_State,
        (s32)sizeof(AudioIdRefEntry),
        Audio_CompareFnAsPtr(AudioBank_ComparePatchOrSfxId)));
    gAudioBank_LookupPatchEntry_State = (s32)(uintptr_t)(found);
    if (found == NULL) {
        return 0;
    }
    return found->data_ptr;
}

s32 AudioBank_LookupSfxEntry(s16 sfx_id) {
    AudioIdRefEntry *found;

    gAudio_SfxSearchKey = sfx_id;
    found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
        Audio_GetSfxSearchKey(),
        Audio_GetSfxTable(),
        (s32)(u16)gAudioBank_RegisterSfxEntry_State,
        (s32)sizeof(AudioIdRefEntry),
        Audio_CompareFnAsPtr(AudioBank_ComparePatchOrSfxId)));
    gAudioBank_LookupSfxEntry_State = (s32)(uintptr_t)(found);
    if (found == NULL) {
        return 0;
    }
    return found->data_ptr;
}

s32 AudioBank_LookupTrackEntry(s16 track_id, u16 *out_flags) {
    AudioTrackRegEntry *found;

    gAudio_TrackSearchKey = track_id;
    found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
        Audio_GetTrackSearchKey(),
        Audio_GetTrackTable(),
        (s32)(u16)gAudioBank_RegisterTrackEntry_Counter,
        (s32)sizeof(AudioTrackRegEntry),
        Audio_CompareFnAsPtr(AudioBank_CompareTrackId)));
    gAudioBank_LookupTrackEntry_State = (s32)(uintptr_t)(found);
    if (found == NULL) {
        return 0;
    }
    *out_flags = found->flags;
    return found->data_ptr;
}

void *AudioBank_LookupMapEntry(s16 map_id) {
    AudioMapGroupReg *groups = Audio_GetMapGroups();
    s32 i;

    gAudioBank_LookupMapEntry_Block = map_id;
    for (i = 0; i < gAudioBank_RegisterMapGroup_State; i++) {
        void *found = (OpaquePtr)(uintptr_t)(u32)(AudioUtil_BinarySearch(
            &gAudioBank_LookupMapEntry_Block,
            groups[i].entries,
            (s32)(u16)groups[i].entry_count,
            (s32)sizeof(VoiceAudioMapEntry),
            Audio_CompareFnAsPtr(AudioBank_CompareMapId)));

        if (found != NULL) {
            return found;
        }
    }

    return NULL;
}

void AudioBank_ResetAllRegistries(void) {
    AudioInstrBucket *buckets = Audio_GetInstrBuckets();
    s32 i;

    gAudioBank_RegisterSampleTable_State = 0;
    gAudioBank_RegisterPatchEntry_State = 0;
    gAudioBank_RegisterSfxEntry_State = 0;
    gAudioBank_RegisterTrackEntry_Counter = 0;
    gAudioBank_RegisterMapGroup_State = 0;
    gAudioBank_RegisterInstrument_Counter = 0;
    for (i = 0; i < AUDIO_INSTR_BUCKET_COUNT; i++) {
        buckets[i].count = 0U;
        buckets[i].start_idx = 0U;
    }
    AudioDriver_CallbackStubA();
}

s32 AudioBank_CompareInstrumentId(u16 *entry_a, u16 *entry_b) {
    void *raw_a = entry_a;
    void *raw_b = entry_b;
    AudioIdRefEntry *a = raw_a;
    AudioIdRefEntry *b = raw_b;

    return (s32)a->id - (s32)b->id;
}

s32 AudioBank_CompareSampleId(u16 *entry_a, u16 *entry_b) {
    return (s32)(*entry_a) - (s32)(*entry_b);
}

s32 AudioBank_ComparePatchOrSfxId(u16 *entry_a, u16 *entry_b) {
    void *raw_a = entry_a;
    void *raw_b = entry_b;
    AudioIdRefEntry *a = raw_a;
    AudioIdRefEntry *b = raw_b;

    return (s32)a->id - (s32)b->id;
}

s32 AudioBank_CompareTrackId(u16 *entry_a, u16 *entry_b) {
    void *raw_a = entry_a;
    void *raw_b = entry_b;
    AudioTrackRegEntry *a = raw_a;
    AudioTrackRegEntry *b = raw_b;

    return (s32)a->id - (s32)b->id;
}

s32 AudioBank_CompareMapId(u16 *entry_a, u16 *entry_b) {
    return (s32)(*entry_a) - (s32)(*entry_b);
}
