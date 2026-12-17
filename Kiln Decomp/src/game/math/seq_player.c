/* Modular unit math/seq_player: SeqPlayer_FindSlotByBank, SeqPlayer_PlaySequence, SeqPlayer_StopSlot and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

s32 SeqPlayer_FindSlotByBank(s32 bank_index) {
    TwineSeqSlot *slots = MathUtil_GetSeqSlots();
    u32 idx;

    for (;;) {
        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if ((slots[idx].slot_state != TWINE_SEQ_SLOT_FREE) &&
                ((s32)idx != bank_index) &&
                (slots[idx].seq_id == gSeqPlayer_FindSlotByBank_Counter)) {
                break;
            }
        }
        if (idx == TWINE_NUM_SEQ_SLOTS) {
            break;
        }
        gSeqPlayer_FindSlotByBank_Counter++;
        if (gSeqPlayer_FindSlotByBank_Counter == -1) {
            gSeqPlayer_FindSlotByBank_Counter = 0;
        }
    }

    slots[bank_index].seq_id = gSeqPlayer_FindSlotByBank_Counter;
    gSeqPlayer_FindSlotByBank_Counter++;
    if (gSeqPlayer_FindSlotByBank_Counter == -1) {
        gSeqPlayer_FindSlotByBank_Counter = 0;
    }
    return slots[bank_index].seq_id;
}

s32 SeqPlayer_PlaySequence(u32 slot_index, s32 seq_id, s8 volume, s8 pan, u8 flags, u8 loop_count, u8 fade_ticks) {
    if ((MathUtil_IsSeqDriverActive() != 0U) && (slot_index < gSeqPlayer_LoadBank_State_3)) {
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        u32 *bank_table = MathUtil_GetSeqBankTable();
        s32 free_slot;

        for (free_slot = 0; free_slot < TWINE_NUM_SEQ_SLOTS; free_slot++) {
            if (slots[free_slot].slot_state == TWINE_SEQ_SLOT_FREE) {
                break;
            }
        }

        if (free_slot < TWINE_NUM_SEQ_SLOTS) {
            TwineSeqSlot *slot = &slots[free_slot];
            s32 rate = seq_id;
            s32 buf_samples;

            osCreateMesgQueue(&slot->mesg_queue, slot->mesg_buf, 2);
            if (rate == 0) {
                rate = (bank_table[slot_index] == 0U) ? 0x1F40 : 0x3E80;
            }

            slot->volume = (s32)volume;
            slot->pan = pan;
            slot->surround = flags;
            slot->loop_count = loop_count;
            slot->fade_ticks = fade_ticks;
            slot->sample_rate = rate;
            buf_samples = ((((rate * 8) / 30) + 0x9F) / 160) * 0xA0;
            slot->buffer_samples = buf_samples;

            if ((gSeqPlayer_StopSlot_State & 1) != 0) {
                slot->stream_buf = MathUtil_GetSeqSharedBuffers()[free_slot];
            } else {
                s32 buf_bytes = AudioStream_CalcBufferBytes(buf_samples);
                u32 *alloc_buf = MathUtil_GetAudioAllocFn()(buf_bytes, 0);

                slot->stream_buf = alloc_buf;
                osInvalDCache(alloc_buf, buf_bytes);
            }

            if (slot->stream_buf != NULL) {
                TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();
                s32 seq_data_addr = gSeqPlayer_LoadBank_State_2 + (s32)(bank_table[slot_index] & 0xFFFFFFU);

                osRecvMesg(seq_mq, NULL, 1);
                VoiceCodec_InitDecoder(
                    slot,
                    seq_data_addr,
                    (s32)(uintptr_t)(slot->stream_buf),
                    slot->buffer_samples,
                    MathUtil_SeqMarkerCbToS32(SeqPlayer_SendMarkerAndSignal)
                );
                if (MathUtil_IsPalMode() != 0U) {
                    slot->pal_scale_byte = (u8)(slot->pal_scale_byte * 2U);
                }
                slot->audio_channel_id = -1;
                slot->slot_state = TWINE_SEQ_SLOT_LOADING;
                osSendMesg(seq_mq, NULL, 0);
                return SeqPlayer_FindSlotByBank(free_slot);
            }
        }
    }
    return -1;
}

void SeqPlayer_StopSlot(u32 slot_index) {
    TwineSeqSlot *slot = &MathUtil_GetSeqSlots()[slot_index];

    switch ((TwineSeqSlotState)slot->slot_state) {
    case TWINE_SEQ_SLOT_LOADING:
        slot->slot_state = TWINE_SEQ_SLOT_FREE;
        if ((gSeqPlayer_StopSlot_State & 1) == 0) {
            MathUtil_GetAudioFreeFn()(slot->stream_buf);
        }
        break;
    case TWINE_SEQ_SLOT_PLAYING:
        {
            TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();

            osRecvMesg(seq_mq, NULL, 1);
            VoiceCodec_StopPlayback(slot);
            slot->slot_state = TWINE_SEQ_SLOT_STOPPING;
            slot->stop_countdown = 4;
            osSendMesg(seq_mq, NULL, 0);
        }
        break;
    default:
        break;
    }
}

s32 SeqPlayer_StopBySeqId(s32 seq_id) {
    if ((seq_id != -1) && (MathUtil_IsSeqDriverActive() != 0U)) {
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        u32 idx;

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if ((slots[idx].slot_state != TWINE_SEQ_SLOT_FREE) && (slots[idx].seq_id == seq_id)) {
                SeqPlayer_StopSlot(idx);
                return 1;
            }
        }
    }
    return 0;
}

s32 SeqPlayer_IsSeqPlaying(s32 seq_id) {
    if (MathUtil_IsSeqDriverActive() != 0U) {
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        u32 idx;

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if ((slots[idx].slot_state != TWINE_SEQ_SLOT_FREE) && (slots[idx].seq_id == seq_id)) {
                return slots[idx].slot_state != TWINE_SEQ_SLOT_FREE;
            }
        }
    }
    return 0;
}

s32 SeqPlayer_FadeVolumeBySeqId(s32 seq_id, s8 target_vol, s8 step_a, s8 step_b, u8 flags) {
    if (MathUtil_IsSeqDriverActive() != 0U) {
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        u32 idx;

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if ((slots[idx].slot_state != TWINE_SEQ_SLOT_FREE) && (slots[idx].seq_id == seq_id)) {
                TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();
                TwineSeqSlot *slot = &slots[idx];

                osRecvMesg(seq_mq, NULL, 1);
                if (slot->audio_channel_id != -1) {
                    AudioStream_SetChannelMix(slot->audio_channel_id, target_vol & 0xFF, step_a & 0xFF, step_b & 0xFF, flags);
                }
                slot->surround = (u8)step_a;
                slot->loop_count = (u8)step_b;
                slot->pan = target_vol;
                osSendMesg(seq_mq, NULL, 0);
                return 1;
            }
        }
    }
    return 0;
}

void SeqPlayer_UpdateAllSlots(void) {
    if (MathUtil_IsSeqDriverActive() != 0U) {
        TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        s32 idx;

        osRecvMesg(seq_mq, NULL, 1);
        for (idx = 0; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            TwineSeqSlot *slot = &slots[idx];

            if (slot->slot_state != TWINE_SEQ_SLOT_FREE) {
                VoiceCodec_DecodeNextFrame(slot);
                switch ((TwineSeqSlotState)slot->slot_state) {
                case TWINE_SEQ_SLOT_LOADING:
                    if (slot->codec_status == TWINE_SEQ_CODEC_READY) {
                        s32 ch_id;

                        slot->samples_played = 0U;
                        slot->slot_state = TWINE_SEQ_SLOT_PLAYING;
                        slot->tempo_scale = ((f32)slot->frame_blocks * 160.0f) / (f32)(u32)slot->sample_rate;
                        VoiceCodec_StartPlayback(slot);
                        ch_id = AudioStream_StartChannel(
                            slot->volume,
                            (s32)(uintptr_t)(slot->stream_buf),
                            slot->buffer_samples,
                            slot->sample_rate,
                            (u8)slot->pan,
                            slot->surround,
                            slot->loop_count,
                            slot->fade_ticks,
                            MathUtil_SeqPitchCbToS32(SeqPlayer_AdjustChannelPitch),
                            idx
                        );
                        slot->audio_channel_id = ch_id;
                        if (ch_id == -1) {
                            VoiceCodec_StopPlayback(slot);
                            if ((gSeqPlayer_StopSlot_State & 1) == 0) {
                                MathUtil_GetAudioFreeFn()(slot->stream_buf);
                            }
                            slot->slot_state = TWINE_SEQ_SLOT_FREE;
                        }
                    }
                    break;
                case TWINE_SEQ_SLOT_PLAYING:
                    if (slot->codec_status == TWINE_SEQ_CODEC_EOF) {
                        slot->slot_state = TWINE_SEQ_SLOT_STOPPING;
                        slot->stop_countdown = 4;
                    }
                    break;
                case TWINE_SEQ_SLOT_STOPPING:
                    if (slot->stop_countdown == 0) {
                        if ((gSeqPlayer_StopSlot_State & 1) == 0) {
                            MathUtil_GetAudioFreeFn()(slot->stream_buf);
                        }
                        slot->slot_state = TWINE_SEQ_SLOT_FREE;
                    } else {
                        if (slot->stop_countdown == 2) {
                            AudioStream_StopChannel(slot->audio_channel_id);
                            slot->audio_channel_id = -1;
                        }
                        slot->stop_countdown--;
                    }
                    break;
                default:
                    break;
                }
            }
        }
        osSendMesg(seq_mq, NULL, 0);
    }
}

f32 SeqPlayer_UpdateTempoBySeqId(s32 seq_id, f32 *tempo_out) {
    if ((seq_id != -1) && (MathUtil_IsSeqDriverActive() != 0U)) {
        TwineSeqSlot *slots = MathUtil_GetSeqSlots();
        u32 idx;

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if ((slots[idx].slot_state != TWINE_SEQ_SLOT_FREE) && (slots[idx].seq_id == seq_id)) {
                TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();
                TwineSeqSlot *slot = &slots[idx];
                f32 progress = 0.0f;

                osRecvMesg(seq_mq, NULL, 1);
                if (slot->slot_state == TWINE_SEQ_SLOT_PLAYING) {
                    progress = (f32)slot->samples_played / (f32)(u32)slot->sample_rate;
                }
                *tempo_out = slot->tempo_scale;
                osSendMesg(seq_mq, NULL, 0);
                return progress;
            }
        }
    }
    return 0.0f;
}

s32 SeqPlayer_LoadBank(s32 bank_rom_addr, s32 bank_size) {
    if (MathUtil_IsSeqDriverActive() != 0U) {
        u32 *cur_table = MathUtil_GetSeqBankTable();

        if ((cur_table != NULL) && (MathUtil_IsSeqBankAllocated() != 0U)) {
            MathUtil_GetAudioFreeFn()(cur_table);
        }

        if (((u32)bank_rom_addr & 0xF0000000U) != 0x80000000U) {
            TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();
            s32 rom_base = MathUtil_GetAudioRomHandleFn()(bank_rom_addr);
            u32 *count_buf;

            gSeqPlayer_LoadBank_State_1 = rom_base;
            gSeqPlayer_LoadBank_State_2 = rom_base;
            count_buf = alloc_fn(4, 0);
            if (count_buf != NULL) {
                u32 *new_table;

                AudioRomStream_ReadSync((s32)(uintptr_t)(count_buf), gSeqPlayer_LoadBank_State_1, 4);
                gSeqPlayer_LoadBank_State_3 = *count_buf;
                MathUtil_GetAudioFreeFn()(count_buf);
                new_table = alloc_fn((s32)(gSeqPlayer_LoadBank_State_3 * 4U), 0);
                MathUtil_SetSeqBankTable(new_table);
                if (new_table != NULL) {
                    AudioRomStream_ReadSync((s32)(uintptr_t)(new_table), gSeqPlayer_LoadBank_State_1 + 4, (s32)(gSeqPlayer_LoadBank_State_3 * 4U));
                    MathUtil_SetSeqBankAllocated(1U);
                    return 1;
                }
            }
            return 0;
        } else {
            u32 *ram_bank = (OpaquePtr)(uintptr_t)(u32)(bank_rom_addr);

            gSeqPlayer_LoadBank_State_1 = bank_rom_addr;
            gSeqPlayer_LoadBank_State_2 = MathUtil_GetAudioRomHandleFn()(bank_size);
            MathUtil_SetSeqBankTable(&ram_bank[1]);
            MathUtil_SetSeqBankAllocated(0U);
            gSeqPlayer_LoadBank_State_3 = *ram_bank;
            return 1;
        }
    }
    return 0;
}

void SeqPlayer_InitDriver(s32 mode_flags) {
    TwineSeqSlot *slots = MathUtil_GetSeqSlots();
    TwineMesgQueue *seq_mq = MathUtil_GetSeqMesgQueue();
    s32 idx;

    gSeqPlayer_StopSlot_State = mode_flags;
    MathUtil_SetSeqBankTable(NULL);

    for (idx = 0; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
        VoiceCodec_InitDecoder(&slots[idx], 0, 0, 0, 0);
        if (MathUtil_IsPalMode() != 0U) {
            slots[idx].pal_scale_byte = (u8)(slots[idx].pal_scale_byte * 2U);
        }
        slots[idx].slot_state = TWINE_SEQ_SLOT_FREE;
    }

    osCreateMesgQueue(seq_mq, MathUtil_GetSeqMesgQueueBuf(), 1);
    osSendMesg(seq_mq, NULL, 0);

    if ((gSeqPlayer_StopSlot_State & 1) != 0) {
        s32 buf_bytes = AudioStream_CalcBufferBytes(0x10E0);
        u32 **shared = MathUtil_GetSeqSharedBuffers();
        TwineAudioAllocFn alloc_fn = MathUtil_GetAudioAllocFn();

        for (idx = 0; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            u32 *buf = alloc_fn(buf_bytes, 0);

            shared[idx] = buf;
            osInvalDCache(buf, buf_bytes);
        }
    }

    MathUtil_SetSeqUpdateCallback(SeqPlayer_UpdateAllSlots);
    MathUtil_SetSeqDriverActive(1U);
    gSeqPlayer_FindSlotByBank_Counter = 0;
}

void SeqPlayer_CountFreeSlots(void) {
    TwineSeqSlot *slots = MathUtil_GetSeqSlots();
    s32 free_count;

    do {
        s32 idx;

        free_count = 0;
        for (idx = 0; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if (slots[idx].slot_state == TWINE_SEQ_SLOT_FREE) {
                free_count++;
            }
        }
    } while (free_count != TWINE_NUM_SEQ_SLOTS);
}

void SeqPlayer_StopAllAndReset(s32 unused_arg, s32 stop_mode) {
    TwineSeqSlot *slots = MathUtil_GetSeqSlots();
    u32 idx;

    (void)unused_arg;
    (void)stop_mode;
    for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
        SeqPlayer_StopSlot(idx);
    }

    for (;;) {
        s32 free_count = 0;

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            if (slots[idx].slot_state == TWINE_SEQ_SLOT_FREE) {
                free_count++;
            }
        }
        if (free_count == TWINE_NUM_SEQ_SLOTS) {
            break;
        }
    }

    MathUtil_SetSeqDriverActive(0U);
    TwineEngineLock_Acquire();
    MathUtil_SetSeqUpdateCallback(NULL);
    AudioRomStream_ResetCallback();
    TwineEngineLock_Release();

    if ((MathUtil_GetSeqBankTable() != NULL) && (MathUtil_IsSeqBankAllocated() != 0U)) {
        MathUtil_GetAudioFreeFn()(MathUtil_GetSeqBankTable());
    }
    if ((gSeqPlayer_StopSlot_State & 1) != 0) {
        u32 **shared = MathUtil_GetSeqSharedBuffers();

        for (idx = 0U; idx < TWINE_NUM_SEQ_SLOTS; idx++) {
            MathUtil_GetAudioFreeFn()(shared[idx]);
        }
    }
}

s32 SeqPlayer_AdjustChannelPitch(s32 unused_a, s32 delta_coarse, s32 unused_b, s32 delta_fine, s32 slot_index) {
    (void)unused_a;
    (void)unused_b;
    if (MathUtil_IsSeqDriverActive() != 0U) {
        TwineSeqSlot *slot = &MathUtil_GetSeqSlots()[slot_index];
        s32 delta = delta_coarse + delta_fine;

        VoiceCodec_AdvancePlaybackTicks(slot, (u32)delta);
        slot->samples_played += (u32)delta;
    }
    return 0;
}

void SeqPlayer_SendMarkerAndSignal(s32 marker_id, void *seq_state, s32 unused_arg, void *mesg_queue) {
    AudioRomStream_ReadAsync((s32)(uintptr_t)(seq_state), marker_id, unused_arg);
    osSendMesg(mesg_queue, NULL, 1);
}
