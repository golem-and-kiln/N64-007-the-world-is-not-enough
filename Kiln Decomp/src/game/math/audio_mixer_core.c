/* Modular unit math/audio_mixer_core: AudioMixer_Init, AudioMixer_SetupSynthBuffer, AudioMixer_AllocChannelPool and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void AudioMixer_Init(void) {
    void **ai_bufs = MathUtil_GetAiBuffers();
    TwineMesgQueue *ai_mq = MathUtil_GetAiMesgQueue();
    u16 buf_count;
    s32 idx;
    s32 done = 0;

    buf_count = (u16)(((MathUtil_IsPalMode() != 0U) ? 0x18U : 0U) | 0x10U);
    if (gAudioMixer_Init_State_1 < 0x5623U) {
        buf_count = (u16)(buf_count >> 1);
    }
    gAudioMixer_Init_State_2 = buf_count;

    ai_bufs[0] = MathUtil_GetAudioAllocFn()((s32)buf_count * 0x300, 0x80);
    for (idx = 1; idx < (s32)gAudioMixer_Init_State_2; idx++) {
        ai_bufs[idx] = MathUtil_ByteOffsetVoidPtr(ai_bufs[idx - 1], 0x300U);
    }

    bzero(ai_bufs[0], (size_t)gAudioMixer_Init_State_2 * 0x300U);
    osWritebackDCache(ai_bufs[0], (s32)gAudioMixer_Init_State_2 * 0x300);
    MathUtil_SetAiBufIndex(0U);
    osAiSetNextBuffer(ai_bufs[0], 0x300U);

    do {
        void *msg = NULL;

        osRecvMesg(ai_mq, &msg, 1);
        if (MathUtil_GetAudioInitAbortFlag() == 0U) {
            switch ((TwineAudioMsgCode)MathUtil_ReadMsgByte(msg)) {
            case TWINE_AUDIO_MSG_QUIT:
                done = 1;
                break;
            case TWINE_AUDIO_MSG_NEXT_BUF:
                {
                    u8 next_idx = (u8)((s32)(MathUtil_GetAiBufIndex() + 1U) % (s32)gAudioMixer_Init_State_2);

                    MathUtil_SetAiBufIndex(next_idx);
                    osAiSetNextBuffer(ai_bufs[next_idx], 0x300U);
                }
                break;
            default:
                break;
            }
        }
    } while ((done & 0xFF) == 0);
}

void AudioMixer_SetupSynthBuffer(void *config) {
    TwineSynthSetupInput *in = config;
    void *synth_work = MathUtil_GetSynthWorkBuffer();

    if (synth_work != NULL) {
        s32 samples = ((((s32)in->duration_ms * (s32)gAudioMixer_Init_State_1) / 1000) / 192) * 0xC0 + 0xC0;
        TwineSynthConfig *cfg = MathUtil_GetAudioAllocFn()(0x48, 0);
        s32 byte_len = samples * 2;
        u32 idx;

        cfg->buffer_ptr = synth_work;
        bzero(synth_work, (size_t)byte_len);
        osWritebackDCache(cfg->buffer_ptr, byte_len);
        cfg->buffer_samples = samples;
        cfg->output_gain = (s16)((u16)in->output_gain << 8);
        cfg->tap_count = (s16)in->tap_count;

        for (idx = 0U; idx < (u32)in->tap_count; idx++) {
            cfg->tap_offsets[idx] = (s32)((((gAudioMixer_Init_State_1 * (u32)in->tap_delays_ms[idx]) / 1000U) + 3U) & 0xFFFCU);
            cfg->tap_gains[idx] = (s16)((u16)in->tap_gains[idx] << 8);
        }

        if (in->has_filter_coefs == 1U) {
            for (idx = 0U; idx < 4U; idx++) {
                cfg->filter_coefs[idx] = in->filter_coefs[idx];
            }
        } else {
            for (idx = 0U; idx < 4U; idx++) {
                cfg->filter_coefs[idx] = 0U;
            }
            cfg->filter_coefs[3] = 0x7FFFU;
        }

        osWritebackDCache(cfg, 0x48);
        TwineEngineLock_Acquire();
        gAudioMixer_MixAllVoices_Ptr = 0;
        MathUtil_SetSynthConfig(cfg);
        TwineEngineLock_Release();
    }
}

void AudioMixer_AllocChannelPool(u16 channel_count, s32 flags) {
    TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();
    TwineMixerVoice *voices;
    u16 idx;
    f32 frame_rate_scale;
    void *aux_buf;

    gAudioMixer_MixAllVoices_State_1 = channel_count;
    voices = alloc_fn((s32)channel_count * (s32)sizeof(TwineMixerVoice), 0);
    MathUtil_SetMixerVoices(voices);
    MathUtil_SetActiveFrameBank(0U);

    for (idx = 0U; idx < gAudioMixer_MixAllVoices_State_1; idx++) {
        voices[idx].state = 0U;
        voices[idx].bus_dirty_flag = 0U;
        voices[idx].bus_id = 0xFFU;
    }

    if (MathUtil_IsPalMode() == 0U) {
        frame_rate_scale = (f32)(u32)flags * 0.000125f;
    } else {
        frame_rate_scale = (f32)(u32)flags * 0.00025f;
    }

    gAudioMixer_MixAllVoices_State_2 = (u16)((u32)frame_rate_scale + 1U);
    MathUtil_SetFrameBankPtr(0U, alloc_fn((s32)gAudioMixer_MixAllVoices_State_2 * (s32)sizeof(TwineMixerFrame), 0));
    MathUtil_SetFrameBankPtr(1U, alloc_fn((s32)gAudioMixer_MixAllVoices_State_2 * (s32)sizeof(TwineMixerFrame), 0));
    MathUtil_ResetFrameBankCounts();

    aux_buf = alloc_fn(0x298, 0);
    MathUtil_SetAuxBusBuffer(aux_buf);
    bzero(aux_buf, 0x298U);
    osWritebackDCache(aux_buf, 0x298);
}

void AudioMixer_AllocVoiceBuffers(u16 voice_count, s32 rate_param, s32 flags) {
    TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();
    f32 rate_factor;
    u32 scaled_count;
    s32 cache_count;
    f32 dma_budget_f;
    u32 dma_budget;
    u16 *adpcm_counts = MathUtil_GetAdpcmDmaCountsTable();

    if (MathUtil_IsPalMode() == 0U) {
        rate_factor = (f32)(u32)rate_param * 0.000125f;
    } else {
        rate_factor = (f32)(u32)rate_param * 0.00025f;
    }

    scaled_count = ((u32)rate_factor) & 0xFFFFU;
    cache_count = (s32)voice_count * (s32)(scaled_count + 1U);
    MathUtil_SetSampleCacheCount(cache_count);

    gAudioMixer_AllocVoiceBuffers_State = 0x310;
    dma_budget_f = (f32)(u32)(cache_count * 0x310) * 0.9f;
    dma_budget = (u32)dma_budget_f;
    gAudioMixer_AllocVoiceBuffers_State = (s32)((((dma_budget >> 6) * 0x28U) + 0xFU) & 0xFFF0U);

    MathUtil_SetDmaRequestArray(alloc_fn(cache_count * (s32)sizeof(TwineDmaRequest), 0));
    osCreateMesgQueue(MathUtil_GetAdpcmDmaMesgQueue(), MathUtil_GetAdpcmDmaMesgBuf(), 1);
    MathUtil_SetAdpcmDmaPending(0U);
    AudioMixer_InitSampleCache(cache_count);
    AudioMixer_InitAdpcmDmaBuffers((s32)(((u32)adpcm_counts[flags & 0xFF] * (u32)voice_count) & 0xFFFFU));
}

void AudioMixer_FlushPendingDma(void) {
    if (MathUtil_GetSpTaskActive() != 0U) {
        MathUtil_GetSpTaskWaitFn()();
        osYieldThread();
        MathUtil_SetSpTaskActive(0U);
    }
}

void AudioMixer_StopVoice(u8 *voice, s32 flags, u8 *state) {
    TwineMixerVoice *v = MathUtil_U8ToMixerVoice(voice);
    s32 advance_env = 0;

    if ((v->loop_enabled == 0U) && (v->env_phase != TWINE_ENV_PHASE_RELEASE)) {
        v->env_phase = TWINE_ENV_PHASE_RELEASE;
        v->env_target = 0.0f;
        v->env_elapsed = 0;
        v->env_start = v->env_current;
        v->env_duration = v->release_duration;
        advance_env = 1;
    } else if ((u16)v->env_elapsed >= v->env_duration) {
        switch ((TwineVoiceEnvPhase)v->env_phase) {
        case TWINE_ENV_PHASE_RELEASE:
            *state = 0U;
            v->env_current = 0.0f;
            return;
        case TWINE_ENV_PHASE_ATTACK:
            v->env_phase = TWINE_ENV_PHASE_DECAY;
            v->env_elapsed = 0;
            v->env_start = 1.0f;
            v->env_target = v->sustain_level;
            v->env_duration = v->decay_duration;
            advance_env = 1;
            break;
        case TWINE_ENV_PHASE_DECAY:
            v->env_phase = TWINE_ENV_PHASE_SUSTAIN;
            v->env_start = v->sustain_level;
            v->env_target = v->sustain_level;
            v->env_current = v->sustain_level;
            return;
        default:
            return;
        }
    } else {
        advance_env = 1;
    }

    if (advance_env != 0) {
        f32 t = (v->env_duration != 0U)
            ? ((f32)(u32)v->env_elapsed / ((f32)v->env_duration * 65536.0f))
            : 1.0f;

        v->env_elapsed += (s32)((((u32)(flags & 0xFFFF) * 0x7D00U) / gAudioMixer_Init_State_1) << 11);
        v->env_current = ((v->env_target - v->env_start) * t) + v->env_start;
    }
}

void AudioMixer_AdvanceVoiceEnvelope(u8 *voice, s32 frame_samples) {
    TwineMixerVoice *v = MathUtil_U8ToMixerVoice(voice);
    s32 count = frame_samples & 0xFFFF;
    u32 loop_len = v->loop_length;
    f64 step = (f64)(v->pitch_ratio * (f32)count) * 0.000244140625;

    if ((loop_len != 0U) && ((v->loop_enabled != 0U) || (v->release_loop_flag == 0U))) {
        f64 loop_end = (f64)(v->loop_start + loop_len);

        if ((f64)AudioMath_FloorDouble(v->sample_pos) <= loop_end) {
            f64 next_pos = v->sample_pos + step;

            if (!(next_pos < loop_end)) {
                f64 overflow = step - (loop_end - v->sample_pos);
                f64 loop_len_f = (f64)loop_len;
                f64 wraps = (f64)AudioMath_FloorDouble(overflow / loop_len_f);

                v->sample_pos = (f64)v->loop_start + (overflow - (wraps * loop_len_f));
                return;
            }
            v->sample_pos = next_pos;
            return;
        }
    }

    {
        f64 next_pos = v->sample_pos + step;
        f64 total_f = (f64)v->total_samples;

        if (total_f <= next_pos) {
            v->sample_pos = (f64)(v->total_samples - 1U);
            return;
        }
        v->sample_pos = next_pos;
    }
}

void AudioMixer_InitSampleCache(s32 cache_entries) {
    TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();
    s32 data_bytes = cache_entries << 8;
    TwineSampleCacheEntry *entries = alloc_fn(cache_entries * (s32)sizeof(TwineSampleCacheEntry), 0);
    u8 *data_buf = alloc_fn(data_bytes, 0);
    s32 idx;

    MathUtil_SetSampleCachePool(entries);
    MathUtil_SetSampleCacheData(data_buf);
    osInvalDCache(data_buf, data_bytes);

    MathUtil_SetSampleCacheActive(NULL);
    MathUtil_SetSampleCacheFree(entries);
    entries[0].buf_ptr = MathUtil_U8ByteOffsetAsU32Ptr(data_buf, 0U);
    entries[0].prev = NULL;

    for (idx = 1; idx < cache_entries; idx++) {
        entries[idx].buf_ptr = MathUtil_U8ByteOffsetAsU32Ptr(data_buf, (u32)idx * 0x100U);
        entries[idx].prev = &entries[idx - 1];
        entries[idx - 1].next = &entries[idx];
    }

    gAudioMixer_InitSampleCache_State = 0;
    entries[cache_entries - 1].next = NULL;
}

void *AudioMixer_GetSampleDmaAddr(u32 *sample_desc) {
    TwineSampleCacheEntry *active = MathUtil_GetSampleCacheActive();
    TwineSampleCacheEntry *entry = active;
    TwineSampleCacheEntry *free_head;
    TwineDmaRequest *dma_cur;
    TwineDmaRequest *dma_end;

    while (entry != NULL) {
        if (entry->sample_key == sample_desc) {
            entry->ttl = 2U;
            return entry->buf_ptr;
        }
        entry = entry->next;
    }

    free_head = MathUtil_GetSampleCacheFree();
    if (free_head != NULL) {
        TwineSampleCacheEntry *next_free = free_head->next;

        entry = free_head;
        MathUtil_SetSampleCacheFree(next_free);
        if (next_free != NULL) {
            next_free->prev = NULL;
        }
        if (active != NULL) {
            active->prev = entry;
        }
        MathUtil_SetSampleCacheActive(entry);
        entry->next = active;
    } else {
        entry = active;
        while ((entry != NULL) && (entry->ttl != 0U)) {
            entry = entry->next;
        }
    }

    entry->ttl = 2U;
    entry->sample_key = sample_desc;

    dma_cur = MathUtil_GetDmaRequestCursor();
    dma_end = &dma_cur[1];
    MathUtil_SetDmaRequestCursor(dma_end);
    gMath_DmaRequestCursors_2 = (s32)(uintptr_t)(Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)(gMath_DmaRequestCursors_2), dma_end));

    {
        TwineDmaRequest *req = &MathUtil_GetDmaRequestArray()[gMath_DmaRequestCursors_1];

        req->rom_addr = (u32)(uintptr_t)(sample_desc);
        req->size = 0x100U;
        req->ram_addr = (u32)(uintptr_t)(entry->buf_ptr);
        gMath_DmaRequestCursors_1++;
    }
    return entry->buf_ptr;
}

void AudioMixer_InitAdpcmDmaBuffers(s32 buffer_count) {
    TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();
    s32 count = buffer_count & 0xFFFF;
    s32 data_bytes = count * 0x600;
    u8 *data_buf = alloc_fn(data_bytes, 0);
    TwineAdpcmDmaEntry *entries;
    s32 idx;

    MathUtil_SetAdpcmDmaData(data_buf);
    osInvalDCache(data_buf, data_bytes);

    entries = alloc_fn(count * (s32)sizeof(TwineAdpcmDmaEntry), 0);
    MathUtil_SetAdpcmDmaPool(entries);
    MathUtil_SetAdpcmDmaTail(NULL);
    MathUtil_SetAdpcmDmaHead(NULL);
    MathUtil_SetAdpcmDmaFree(entries);

    entries[0].prev = NULL;
    entries[0].ram_buf = MathUtil_U8ByteOffsetAsU32Ptr(data_buf, 0U);

    for (idx = 1; idx < count; idx++) {
        entries[idx].ram_buf = MathUtil_U8ByteOffsetAsU32Ptr(data_buf, (u32)idx * 0x600U);
        entries[idx - 1].next = &entries[idx];
        entries[idx].prev = &entries[idx - 1];
    }

    entries[count - 1].next = NULL;
}

void AudioMixer_FetchAdpcmFrames(void *state, u32 frame_offset, u16 frame_count, u32 *rom_addr) {
    TwineAdpcmFetchState *out = state;
    void *seg_addrs[2];
    s32 seg_sizes[2];
    u32 seg_offsets[2];
    u16 seg_count = 0U;
    u32 cur_off = frame_offset;
    u16 remaining = frame_count;
    TwineAdpcmDmaEntry *entry = MathUtil_GetAdpcmDmaHead();
    u32 req_end = cur_off + remaining;
    u32 window_min = cur_off - 0x600U;

    while (entry != NULL) {
        TwineAdpcmDmaEntry *prev_entry = entry->prev;

        if ((entry->rom_key == rom_addr) && (entry->rom_offset < req_end) && (window_min < entry->rom_offset)) {
            u32 entry_end = entry->rom_offset + entry->cached_bytes;

            if (entry->cached_bytes != 0x600U) {
                u32 need_end = cur_off + remaining;

                if (entry_end < need_end) {
                    u32 grow_bytes;
                    TwineDmaRequest *dma_cur;
                    TwineDmaRequest *dma_end;
                    TwineDmaRequest *req;

                    if (need_end >= (entry->rom_offset + 0x600U)) {
                        grow_bytes = 0x600U - entry->cached_bytes;
                    } else {
                        grow_bytes = ((need_end - entry_end) + 0xFFU) & ~0xFFU;
                    }

                    dma_cur = MathUtil_GetDmaRequestCursor();
                    dma_end = &dma_cur[1];
                    MathUtil_SetDmaRequestCursor(dma_end);
                    gMath_DmaRequestCursors_2 = (s32)(uintptr_t)(Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)(gMath_DmaRequestCursors_2), dma_end));

                    req = &MathUtil_GetDmaRequestArray()[gMath_DmaRequestCursors_1];
                    req->rom_addr = entry->rom_offset + entry->cached_bytes;
                    req->size = grow_bytes;
                    req->ram_addr = (u32)(uintptr_t)(entry->ram_buf) + entry->cached_bytes;
                    gMath_DmaRequestCursors_1++;
                    entry->cached_bytes += grow_bytes;
                }
            }

            if (entry != MathUtil_GetAdpcmDmaHead()) {
                TwineAdpcmDmaEntry *head = MathUtil_GetAdpcmDmaHead();

                if (entry->next != NULL) {
                    entry->next->prev = entry->prev;
                }
                if (entry->prev != NULL) {
                    entry->prev->next = entry->next;
                } else {
                    MathUtil_SetAdpcmDmaTail(entry->next);
                }
                MathUtil_SetAdpcmDmaHead(entry);
                head->next = entry;
                entry->prev = head;
                entry->next = NULL;
            }

            if (cur_off < entry->rom_offset) {
                s32 overlap = (s32)remaining - (s32)(entry->rom_offset - cur_off);

                seg_addrs[seg_count] = entry->ram_buf;
                seg_offsets[seg_count] = entry->rom_offset;
                seg_sizes[seg_count] = overlap;
                seg_count++;
                remaining = (u16)(remaining - (u16)overlap);
            } else if ((entry->rom_offset + entry->cached_bytes) < (cur_off + remaining)) {
                s32 avail = (s32)((entry->rom_offset + entry->cached_bytes) - cur_off);

                seg_offsets[seg_count] = cur_off;
                seg_addrs[seg_count] = MathUtil_ByteOffsetVoidPtr(entry->ram_buf, cur_off - entry->rom_offset);
                seg_sizes[seg_count] = avail;
                seg_count++;
                remaining = (u16)(remaining - (u16)avail);
                cur_off = entry->rom_offset + entry->cached_bytes;
            } else {
                seg_sizes[seg_count] = (s32)remaining;
                seg_offsets[seg_count] = cur_off;
                seg_addrs[seg_count] = MathUtil_ByteOffsetVoidPtr(entry->ram_buf, cur_off - entry->rom_offset);
                seg_count++;
                remaining = 0U;
                break;
            }
        }
        entry = prev_entry;
    }

    if (remaining != 0U) {
        u32 align_off = (cur_off - (u32)(uintptr_t)(rom_addr)) % 1536U;

        do {
            TwineAdpcmDmaEntry *free_blk = MathUtil_GetAdpcmDmaFree();
            TwineAdpcmDmaEntry *new_entry;
            u32 span_bytes;
            TwineDmaRequest *dma_cur;
            TwineDmaRequest *dma_end;
            TwineDmaRequest *req;

            if (free_blk != NULL) {
                TwineAdpcmDmaEntry *next_free = free_blk->next;
                TwineAdpcmDmaEntry *head = MathUtil_GetAdpcmDmaHead();

                MathUtil_SetAdpcmDmaFree(next_free);
                if (next_free != NULL) {
                    next_free->prev = NULL;
                }
                if (head != NULL) {
                    free_blk->next = NULL;
                    free_blk->prev = head;
                    head->next = free_blk;
                } else {
                    TwineAdpcmDmaEntry *tail = MathUtil_GetAdpcmDmaTail();

                    free_blk->next = tail;
                    if (tail != NULL) {
                        tail->prev = free_blk;
                    }
                    MathUtil_SetAdpcmDmaTail(free_blk);
                }
                MathUtil_SetAdpcmDmaHead(free_blk);
                new_entry = free_blk;
            } else {
                TwineAdpcmDmaEntry *tail = MathUtil_GetAdpcmDmaTail();
                TwineAdpcmDmaEntry *head = MathUtil_GetAdpcmDmaHead();

                tail->next->prev = NULL;
                new_entry = tail;
                MathUtil_SetAdpcmDmaHead(new_entry);
                head->next = new_entry;
                new_entry->prev = head;
                MathUtil_SetAdpcmDmaTail(tail->next);
                new_entry->next = NULL;
            }

            span_bytes = (u32)remaining + align_off;
            new_entry->rom_offset = cur_off - align_off;
            new_entry->rom_key = rom_addr;

            if (span_bytes >= 0x601U) {
                new_entry->cached_bytes = 0x600U;
                dma_cur = MathUtil_GetDmaRequestCursor();
                dma_end = &dma_cur[1];
                MathUtil_SetDmaRequestCursor(dma_end);
                gMath_DmaRequestCursors_2 = (s32)(uintptr_t)(Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)(gMath_DmaRequestCursors_2), dma_end));

                req = &MathUtil_GetDmaRequestArray()[gMath_DmaRequestCursors_1];
                req->rom_addr = new_entry->rom_offset;
                req->size = 0x600U;
                req->ram_addr = (u32)(uintptr_t)(new_entry->ram_buf);
                gMath_DmaRequestCursors_1++;

                remaining = (u16)(remaining - 0x600U + align_off);
                seg_addrs[seg_count] = MathUtil_ByteOffsetVoidPtr(new_entry->ram_buf, align_off);
                cur_off = (cur_off - align_off) + 0x600U;
                seg_sizes[seg_count] = (s32)(0x600U - align_off);
                seg_offsets[seg_count] = new_entry->rom_offset + align_off;
                seg_count++;
            } else {
                new_entry->cached_bytes = (span_bytes + 0xFFU) & ~0xFFU;
                dma_cur = MathUtil_GetDmaRequestCursor();
                dma_end = &dma_cur[1];
                MathUtil_SetDmaRequestCursor(dma_end);
                gMath_DmaRequestCursors_2 = (s32)(uintptr_t)(Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)(gMath_DmaRequestCursors_2), dma_end));

                req = &MathUtil_GetDmaRequestArray()[gMath_DmaRequestCursors_1];
                req->rom_addr = new_entry->rom_offset;
                req->size = new_entry->cached_bytes;
                req->ram_addr = (u32)(uintptr_t)(new_entry->ram_buf);
                gMath_DmaRequestCursors_1++;

                seg_addrs[seg_count] = MathUtil_ByteOffsetVoidPtr(new_entry->ram_buf, align_off);
                seg_sizes[seg_count] = (s32)remaining;
                seg_offsets[seg_count] = new_entry->rom_offset + align_off;
                seg_count++;
                remaining = 0U;
            }
            align_off = 0U;
        } while (remaining != 0U);
    }

    if (seg_count == 1U) {
        out->ptr0 = seg_addrs[0];
        out->size1 = 0;
        out->size0 = (s16)seg_sizes[0];
    } else if (seg_offsets[0] < seg_offsets[1]) {
        out->ptr0 = seg_addrs[0];
        out->ptr1 = seg_addrs[1];
        out->size0 = (s16)seg_sizes[0];
        out->size1 = (s16)seg_sizes[1];
    } else {
        out->ptr0 = seg_addrs[1];
        out->ptr1 = seg_addrs[0];
        out->size0 = (s16)seg_sizes[1];
        out->size1 = (s16)seg_sizes[0];
    }
}

void AudioMixer_SynthesizeVoice(u8 *voice, u16 sample_count, s8 bus_id) {
    TwineMixerVoice *v = MathUtil_U8ToMixerVoice(voice);
    TwineMixerFrame *cur_frame = MathUtil_GetCurMixerFrame();
    u16 *cmd_count_ptr = MathUtil_GetCurFrameCmdCountPtr();
    u16 cmd_idx = *cmd_count_ptr;
    TwineMixerSynthCmd *cmd = &cur_frame->cmds[cmd_idx];
    TwineMixerSynthCmd *next_cursor = MathUtil_GetCmdAllocCursor() + 1;
    u32 sample_cursor;
    u32 main_start;
    u32 loop_part_start = 0U;
    u32 main_len;
    u32 loop_len = 0U;
    u32 padded_main;
    u32 padded_loop = 0U;
    s16 lead_samples = 0;
    s32 loop_mode;
    u8 stop_state = 2U;
    u32 out_stride;
    u32 loop_end;
    u8 main_align = 0U;
    u8 loop_align = 0U;
    s16 phase_fixed;
    f64 frac_pos;

    (void)sample_count;
    MathUtil_SetCmdAllocCursor(next_cursor);
    gMath_SynthCmdAlignedBase = (s32)(uintptr_t)(Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)(gMath_SynthCmdAlignedBase), next_cursor));

    out_stride = ((u32)((v->pitch_ratio * 192.0f) + 4095.0f)) >> 12;
    sample_cursor = (u32)AudioMath_FloorDouble(v->sample_pos);
    loop_end = v->loop_start + v->loop_length;

    if ((v->loop_length != 0U) &&
        ((v->loop_enabled != 0U) || (v->release_loop_flag == 0U)) &&
        (sample_cursor <= loop_end)) {
        if (loop_end < (sample_cursor + out_stride + 6U)) {
            u32 avail = loop_end - sample_cursor;

            if (v->loop_start >= sample_cursor) {
                main_start = sample_cursor;
                main_len = (v->loop_start - sample_cursor) + v->loop_length;
                loop_mode = (s32)(v->loop_start - sample_cursor);
            } else {
                u32 need_after = (out_stride + 6U) - avail;

                if ((v->loop_length < need_after) || (need_after < (sample_cursor - v->loop_start))) {
                    main_start = v->loop_start;
                    lead_samples = (s16)(sample_cursor - v->loop_start);
                    loop_mode = 0;
                    main_len = v->loop_length;
                } else {
                    main_start = sample_cursor;
                    main_len = avail;
                    loop_mode = 0;
                    loop_len = need_after - 6U;
                    loop_part_start = v->loop_start;
                }
            }
        } else {
            loop_mode = -1;
            main_start = sample_cursor;
            main_len = out_stride;
        }
    } else if ((sample_cursor + out_stride + 6U) >= v->total_samples) {
        main_start = sample_cursor;
        loop_mode = -2;
        stop_state = 0U;
        main_len = (v->total_samples - sample_cursor) + 0x20U;
    } else {
        loop_mode = -1;
        main_start = sample_cursor;
        main_len = out_stride;
    }

    padded_main = main_len + 6U;
    if (loop_len != 0U) {
        padded_loop = loop_len + 6U;
    }

    if ((v->rom_streaming & 1U) != 0U) {
        if (v->codec_type == TWINE_AUDIO_CODEC_ADPCM) {
            u8 main_mod;

            if (loop_len != 0U) {
                u8 loop_mod = (u8)(loop_part_start & 0x3FU);
                u8 loop_sub = loop_mod & 0x1FU;
                u16 fetch_bytes = (u16)((((((padded_loop + loop_sub + 0x1FU) >> 5) + (loop_mod >> 5) + 1U) >> 1) * 0x28U));

                AudioMixer_FetchAdpcmFrames(
                    &cmd->loop_part,
                    (u32)(uintptr_t)(MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, ((loop_part_start >> 6) * 0x28U) + 0x100U)),
                    fetch_bytes,
                    MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, 0x100U)
                );
                cmd->loop_align = loop_mod;
                loop_align = loop_sub;
                cmd->adpcm_loop_frames = (u8)((padded_loop + loop_sub + 0x1FU) >> 5);
            } else {
                cmd->loop_part.ptr0 = NULL;
                cmd->adpcm_loop_frames = 0U;
            }

            main_mod = (u8)(main_start & 0x3FU);
            {
                u16 fetch_bytes = (u16)((((((padded_main + (main_mod & 0x1FU) + 0x1FU) >> 5) + (main_mod >> 5) + 1U) >> 1) * 0x28U));

                AudioMixer_FetchAdpcmFrames(
                    &cmd->main_part,
                    (u32)(uintptr_t)(MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, ((main_start >> 6) * 0x28U) + 0x100U)),
                    fetch_bytes,
                    MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, 0x100U)
                );
            }
            cmd->tail.adpcm_book_ptr = AudioMixer_GetSampleDmaAddr(v->sample_data_ptr);
            cmd->main_align = main_mod;
            main_align = main_mod & 0x1FU;
            cmd->adpcm_main_frames = (u8)((padded_main + main_align + 0x1FU) >> 5);
        } else if (v->codec_type == TWINE_AUDIO_CODEC_PCM16) {
            if (loop_len != 0U) {
                loop_align = (u8)(loop_part_start & 3U);
                AudioMixer_FetchAdpcmFrames(
                    &cmd->loop_part,
                    (u32)(uintptr_t)(MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, (loop_part_start & 0xFFFCU) * 2U)),
                    (u16)(((loop_align + padded_loop + 3U) & 0xFFFCU) * 2U),
                    v->sample_data_ptr
                );
                cmd->loop_align = loop_align;
                cmd->tail.pcm.loop_samples = (s16)padded_loop;
            } else {
                cmd->loop_part.ptr0 = NULL;
                cmd->tail.pcm.loop_samples = 0;
            }
            main_align = (u8)(main_start & 3U);
            AudioMixer_FetchAdpcmFrames(
                &cmd->main_part,
                (u32)(uintptr_t)(MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, (main_start & 0xFFFCU) * 2U)),
                (u16)(((main_align + padded_main + 3U) & 0xFFFCU) * 2U),
                v->sample_data_ptr
            );
            cmd->adpcm_main_frames = 0U;
            cmd->main_align = main_align;
            cmd->tail.pcm.main_samples = (s16)padded_main;
        }
    } else if (v->codec_type == TWINE_AUDIO_CODEC_ADPCM) {
        u8 main_mod = (u8)(main_start & 0x3FU);

        if (loop_len == 0U) {
            cmd->loop_part.ptr0 = NULL;
            cmd->adpcm_loop_frames = 0U;
        } else {
            u8 loop_mod = (u8)(loop_part_start & 0x3FU);
            u8 loop_sub = loop_mod & 0x1FU;

            cmd->loop_part.ptr0 = MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, ((loop_part_start >> 6) * 0x28U) + 0x100U);
            cmd->loop_part.size1 = 0;
            cmd->loop_align = loop_mod;
            cmd->loop_part.size0 = (s16)(((((padded_loop + loop_sub + 0x1FU) >> 5) + (loop_mod >> 5) + 1U) >> 1) * 0x28U);
            loop_align = loop_sub;
            cmd->adpcm_loop_frames = (u8)((padded_loop + loop_sub + 0x1FU) >> 5);
        }

        cmd->main_part.ptr0 = MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, ((main_start >> 6) * 0x28U) + 0x100U);
        cmd->main_part.size1 = 0;
        cmd->main_part.size0 = (s16)(((((padded_main + (main_mod & 0x1FU) + 0x1FU) >> 5) + (main_mod >> 5) + 1U) >> 1) * 0x28U);
        cmd->tail.adpcm_book_ptr = v->sample_data_ptr;
        cmd->main_align = main_mod;
        main_align = main_mod & 0x1FU;
        cmd->adpcm_main_frames = (u8)((padded_main + main_align + 0x1FU) >> 5);
    } else if (v->codec_type == TWINE_AUDIO_CODEC_PCM16) {
        if (loop_len == 0U) {
            cmd->loop_part.ptr0 = NULL;
            cmd->tail.pcm.loop_samples = 0;
        } else {
            loop_align = (u8)(loop_part_start & 3U);
            cmd->loop_part.ptr0 = MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, (loop_part_start & 0xFFFCU) * 2U);
            cmd->loop_part.size1 = 0;
            cmd->loop_part.size0 = (s16)(((loop_align + padded_loop + 3U) & 0xFFFCU) * 2U);
            cmd->loop_align = loop_align;
            cmd->tail.pcm.loop_samples = (s16)padded_loop;
        }
        main_align = (u8)(main_start & 3U);
        cmd->main_part.ptr0 = MathUtil_ByteOffsetU32Ptr(v->sample_data_ptr, (main_start & 0xFFFCU) * 2U);
        cmd->main_part.size1 = 0;
        cmd->main_part.size0 = (s16)(((main_align + padded_main + 3U) & 0xFFFCU) * 2U);
        cmd->adpcm_main_frames = 0U;
        cmd->main_align = main_align;
        cmd->tail.pcm.main_samples = (s16)padded_main;
    }

    cmd->lead_in_samples = lead_samples;
    if (loop_mode == -1) {
        cmd->end_offset = 0x4000;
    } else if (loop_mode == -2) {
        cmd->end_offset = (s16)(main_align + main_len);
        cmd->loop_offset = (s16)((main_align + main_len) - 0x20U);
    } else {
        cmd->end_offset = (s16)(main_align + main_len);
        if (cmd->loop_part.ptr0 != NULL) {
            cmd->loop_offset = (s16)((s32)(loop_align + (u32)loop_mode) | 0x8000);
        } else {
            cmd->loop_offset = (s16)(main_align + (u32)loop_mode);
        }
    }

    v->bus_id = (u8)bus_id;
    AudioMixer_StopVoice(voice, 0xC0, &stop_state);

    if (v->state == 1U) {
        u32 ch;

        for (ch = 0U; ch < 4U; ch++) {
            s32 gain = (s32)((f32)v->target_gains[ch] * v->env_current);

            v->cur_gains[ch] = (s16)gain;
            cmd->gain_init[ch] = gain << 16;
            cmd->gain_step[ch] = 0;
        }
    } else {
        u32 ch;

        for (ch = 0U; ch < 4U; ch++) {
            s32 prev_fixed = (s32)v->cur_gains[ch] << 16;
            s32 next_gain = (s32)((f32)v->target_gains[ch] * v->env_current);

            cmd->gain_init[ch] = prev_fixed;
            v->cur_gains[ch] = (s16)next_gain;
            cmd->gain_step[ch] = ((next_gain << 16) - prev_fixed) / 192;
        }
    }

    cmd->pitch_fixed = (u16)v->pitch_ratio;
    frac_pos = (v->sample_pos - (f64)AudioMath_FloorDouble(v->sample_pos)) * 65536.0;
    phase_fixed = (s16)(u32)frac_pos;
    cmd->phase_frac = phase_fixed;
    cmd->output_cmd_ptr = NULL;
    cmd->out_sample_pos = (s16)((s32)phase_fixed + ((s32)v->pitch_ratio * 0x10 * (s32)padded_main));

    *cmd_count_ptr = (u16)(cmd_idx + 1U);
    AudioMixer_AdvanceVoiceEnvelope(voice, 0xC0);
    v->state = stop_state;
}

void AudioMixer_MixAllVoices(u32 *cmd_list, s32 sample_count) {
    TwineMixerVoice *voices = MathUtil_GetMixerVoices();
    TwineMixerFrame *cur_frame;
    u16 *cmd_count_ptr;
    u16 cmd_count;
    u32 bus_mask = 0U;
    s32 active_idx = 0;
    u16 idx;

    for (idx = 0U; idx < gAudioMixer_MixAllVoices_State_1; idx++) {
        if (voices[idx].bus_dirty_flag != 0U) {
            voices[idx].bus_dirty_flag = 0U;
            bus_mask |= (1U << voices[idx].bus_id);
        }
        if (voices[idx].state != 0U) {
            AudioMixer_SynthesizeVoice(MathUtil_MixerVoiceAsU8(&voices[idx]), (u16)(sample_count & 0xFFFF), (s8)(active_idx & 0xFF));
            active_idx++;
        }
    }

    cur_frame = MathUtil_GetCurMixerFrame();
    cmd_count_ptr = MathUtil_GetCurFrameCmdCountPtr();
    cmd_count = *cmd_count_ptr;
    if (cmd_count == 0U) {
        cur_frame->cmds[0].tail.pcm.main_samples = 0;
        cur_frame->cmds[0].output_cmd_ptr = cmd_list;
    } else {
        cur_frame->cmds[cmd_count - 1U].output_cmd_ptr = cmd_list;
    }

    cur_frame->aux_bus_ptr = MathUtil_GetAuxBusBuffer();
    cur_frame->bus_mask = bus_mask;
    {
        TwineSynthConfig *cfg = MathUtil_GetSynthConfig();

        cur_frame->synth_cfg_ptr = MathUtil_SynthCfgAsU32Ptr(cfg);
        if (cfg != NULL) {
            cur_frame->synth_buf_offset = (u16)(gAudioMixer_MixAllVoices_Ptr / 192);
            gAudioMixer_MixAllVoices_Ptr += 0xC0;
            if (gAudioMixer_MixAllVoices_Ptr == cfg->buffer_samples) {
                gAudioMixer_MixAllVoices_Ptr = 0;
            }
        }
    }

    cmd_count = (u16)(cmd_count + 1U);
    *cmd_count_ptr = cmd_count;
    if (cmd_count < gAudioMixer_MixAllVoices_State_2) {
        TwineMixerFrame *next_frame = &cur_frame[cmd_count];

        MathUtil_SetSynthCmdAlignedBase(&next_frame->cmds[0]);
        MathUtil_SetCmdAllocCursor(&next_frame->cmds[0]);
        next_frame->cmd_count = 0U;
    }
}

void AudioMixer_UpdateChannelLifetimes(void) {
    TwineMixerVoice *voices = MathUtil_GetMixerVoices();
    s32 idx;

    for (idx = 0; idx < (s32)gAudioMixer_MixAllVoices_State_1; idx++) {
        if (voices[idx].state != 0U) {
            voices[idx].prev_sample_pos_int = voices[idx].sample_pos_int;
            voices[idx].sample_pos_int = (s32)(u32)voices[idx].sample_pos;
        }
    }
}

void AudioMixer_BuildAndSubmitFrame(void) {
    TwineAudioCallbackFn seq_cb = MathUtil_GetSeqUpdateCallback();
    s32 saved_int;
    u16 cur_buf_idx;
    u16 target_buf;
    void **ai_bufs = MathUtil_GetAiBuffers();

    if (seq_cb != NULL) {
        seq_cb();
    }

    AudioLock_WaitSignal();
    saved_int = __osDisableInt();
    cur_buf_idx = MathUtil_GetAiBufIndex();
    target_buf = (cur_buf_idx == 0U) ? (u16)(gAudioMixer_Init_State_2 - 1U) : (u16)(cur_buf_idx - 1U);
    MathUtil_RestoreInt(saved_int);

    if (MathUtil_IsAudio3DEnabled() != 0U) {
        Audio3D_UpdateAllEmitters();
    }

    if (gAudioDriver_InitVoiceHeap_State_3 != 0xFFFFU) {
        u8 active_bank = MathUtil_GetActiveFrameBank();
        TwineMixerFrame *cur_frame = MathUtil_GetFrameBankPtr(active_bank);
        u16 *cmd_count_ptr = MathUtil_GetFrameBankCountPtr(active_bank);
        TwineSampleCacheEntry *cache_entry;
        u32 submit_bank;
        TwineMixerFrame *submit_frame;
        u16 submit_count;

        if (MathUtil_GetAdpcmDmaPending() != 0U) {
            osRecvMesg(MathUtil_GetAdpcmDmaMesgQueue(), NULL, 1);
            MathUtil_SetAdpcmDmaPending(0U);
            osYieldThread();
        }

        MathUtil_ResetDmaRequestCursors();
        if (MathUtil_GetAudioFrameCallback() != NULL) {
            MathUtil_GetAudioFrameCallback()();
        }

        cache_entry = MathUtil_GetSampleCacheActive();
        while (cache_entry != NULL) {
            if (cache_entry->ttl != 0U) {
                cache_entry->ttl--;
            }
            cache_entry = cache_entry->next;
        }

        MathUtil_SetCurFrameCmdCountPtr(cmd_count_ptr);
        MathUtil_SetCurMixerFrame(cur_frame);
        MathUtil_SetSynthCmdAlignedBase(&cur_frame->cmds[0]);
        MathUtil_SetCmdAllocCursor(&cur_frame->cmds[0]);
        *cmd_count_ptr = 0U;
        cur_frame->cmd_count = 0U;

        if (gAudioDriver_InitVoiceHeap_State_3 != target_buf) {
            u16 buf_cursor = gAudioDriver_InitVoiceHeap_State_3;
            s32 sample_off = 0;
            s32 mixed_frames = 0;

            AudioMixer_UpdateChannelLifetimes();
            if (buf_cursor < target_buf) {
                while ((buf_cursor < target_buf) && ((u16)mixed_frames < gAudioMixer_MixAllVoices_State_2)) {
                    if (MathUtil_IsAudio3DEnabled() != 0U) {
                        gAudioDriver_InitVoiceHeap_Counter--;
                        if (gAudioDriver_InitVoiceHeap_Counter == 0) {
                            gAudioDriver_InitVoiceHeap_Counter = gAudioDriver_InitVoiceHeap_State_1;
                            AudioSeq_TickAllPlayers();
                            AudioEngine_StepFrame();
                        }
                    }
                    AudioMixer_MixAllVoices(ai_bufs[buf_cursor], sample_off & 0xFFFF);
                    buf_cursor++;
                    sample_off += 0xC0;
                    mixed_frames++;
                }
            } else {
                while ((buf_cursor < gAudioMixer_Init_State_2) && ((u16)mixed_frames < gAudioMixer_MixAllVoices_State_2)) {
                    if (MathUtil_IsAudio3DEnabled() != 0U) {
                        gAudioDriver_InitVoiceHeap_Counter--;
                        if (gAudioDriver_InitVoiceHeap_Counter == 0) {
                            gAudioDriver_InitVoiceHeap_Counter = gAudioDriver_InitVoiceHeap_State_1;
                            AudioSeq_TickAllPlayers();
                            AudioEngine_StepFrame();
                        }
                    }
                    AudioMixer_MixAllVoices(ai_bufs[buf_cursor], sample_off & 0xFFFF);
                    buf_cursor++;
                    sample_off += 0xC0;
                    mixed_frames++;
                }

                buf_cursor = 0U;
                while ((buf_cursor < target_buf) && ((u16)mixed_frames < gAudioMixer_MixAllVoices_State_2)) {
                    if (MathUtil_IsAudio3DEnabled() != 0U) {
                        gAudioDriver_InitVoiceHeap_Counter--;
                        if (gAudioDriver_InitVoiceHeap_Counter == 0) {
                            gAudioDriver_InitVoiceHeap_Counter = gAudioDriver_InitVoiceHeap_State_1;
                            AudioSeq_TickAllPlayers();
                            AudioEngine_StepFrame();
                        }
                    }
                    AudioMixer_MixAllVoices(ai_bufs[buf_cursor], sample_off & 0xFFFF);
                    buf_cursor++;
                    sample_off += 0xC0;
                    mixed_frames++;
                }
            }

            if (gMath_DmaRequestCursors_1 != 0U) {
                MathUtil_SetAdpcmDmaPending(1U);
                MathUtil_GetAudioDmaSubmitFn()(MathUtil_GetDmaRequestArray(), gMath_DmaRequestCursors_1, MathUtil_GetAdpcmDmaMesgQueue());
            }

            gAudioDriver_InitVoiceHeap_State_3 = buf_cursor;
            gAudioDriver_ShutdownSync_State_2 = (u16)(gAudioDriver_ShutdownSync_State_2 - (u16)mixed_frames);
        }

        AudioStream_FlushDmaBuffers();
        submit_bank = (u32)(active_bank ^ 1U);
        submit_frame = MathUtil_GetFrameBankPtr(submit_bank);
        MathUtil_SetCurFrameCmdCountPtr(MathUtil_GetFrameBankCountPtr(submit_bank));
        MathUtil_SetCurMixerFrame(submit_frame);

        if (MathUtil_GetSpTaskActive() != 0U) {
            MathUtil_GetSpTaskWaitFn()();
            osYieldThread();
            MathUtil_SetSpTaskActive(0U);
        }

        submit_count = *MathUtil_GetCurFrameCmdCountPtr();
        if (submit_count != 0U) {
            TwineAudioOsTask *task = MathUtil_GetAudioOsTask();

            MathUtil_InitAudioTaskDesc(task, submit_frame, submit_count);
            osWritebackDCache(submit_frame, (s32)submit_count * (s32)sizeof(TwineMixerFrame));
            MathUtil_GetSpTaskSubmitFn()(task);
            MathUtil_SetSpTaskActive(1U);
        }

        MathUtil_SetActiveFrameBank((u8)submit_bank);
        if (MathUtil_IsAudio3DEnabled() != 0U) {
            AudioStream_UpdateRingBuffers();
        }
    } else {
        gAudioDriver_InitVoiceHeap_State_3 = target_buf;
    }

    AudioLock_PostSignal();
}
