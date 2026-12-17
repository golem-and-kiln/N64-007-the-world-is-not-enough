/* Modular unit audio/audio_stream: AudioStream_ResetTable, AudioStream_UpdateRingBuffers, AudioStream_FlushDmaBuffers and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioStream_ResetTable(void) {
    AudioStreamChannel *streams = Audio_GetStreamTable();
    s32 count = (s32)gAudioVoice_TriggerNote_Buffer[0];
    s32 i;

    for (i = 0; i < count; i++) {
        streams[i].active = 0;
    }
}

void AudioStream_UpdateRingBuffers(void) {
    AudioStreamChannel *streams = Audio_GetStreamTable();
    s32 count = (s32)gAudioVoice_TriggerNote_Buffer[0];
    s32 i;

    for (i = 0; i < count; i++) {
        AudioStreamChannel *st = &streams[i];

        if (st->active == 1) {
            u32 cur_offset = (u32)AudioChannel_GetSampleOffset(i);
            u32 prev_offset = st->last_sample_offset;

            if (prev_offset != cur_offset) {
                if (prev_offset < cur_offset) {
                    s32 seg_len = (s32)(cur_offset - prev_offset);

                    if ((st->fill_cb((s32)(uintptr_t)(st->buffer + prev_offset), seg_len, 0, 0, st->user_data) & 0xFFU) != 0U) {
                        AudioCache_InvalidateRange(st->buffer + prev_offset, seg_len);
                    }
                } else {
                    s32 tail_len = st->buffer_samples - (s32)prev_offset;

                    if ((st->fill_cb((s32)(uintptr_t)(st->buffer + prev_offset), tail_len, (s32)(uintptr_t)(st->buffer), (s32)cur_offset, st->user_data) & 0xFFU) != 0U) {
                        AudioCache_InvalidateRange(st->buffer + prev_offset, tail_len);
                        AudioCache_InvalidateRange(st->buffer, (s32)cur_offset);
                    }
                }
            }
            st->last_sample_offset = cur_offset;
        }
    }
}

void AudioStream_FlushDmaBuffers(void) {
    AudioStreamChannel *streams = Audio_GetStreamTable();
    s32 count = (s32)gAudioVoice_TriggerNote_Buffer[0];
    s32 i;

    for (i = 0; i < count; i++) {
        if (streams[i].active == 1) {
            AudioCache_WriteAndInvalidateQuad(streams[i].buffer, streams[i].buffer_samples);
        }
    }
}

s32 AudioStream_StartChannel(s32 bus_idx, s32 buf_ptr, s32 buf_size, s32 pitch, u8 vol, u8 pan, u8 surround, u8 flags, s32 loop_start, s32 loop_end) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 ch_idx;

        TwineEngineLock_Acquire();
        ch_idx = AudioVoice_AllocStreamVoice(bus_idx & 0xFF);
        if (ch_idx != -1) {
            AudioStreamChannel *st = &Audio_GetStreamTable()[ch_idx];
            AudioSampleDesc desc;
            f32 pitch_f;
            s32 pitch_fixed;

            st->buffer = (OpaquePtr)(uintptr_t)(u32)(buf_ptr);
            st->buffer_samples = buf_size;
            st->fill_cb = Audio_ToStreamFillFn(loop_start);
            st->active = 1;
            st->last_sample_offset = 0U;
            st->user_data = loop_end;
            desc.flags = (u32)pitch | 0x400000U;
            desc.sample_addr = buf_ptr;
            desc.base_rate_or_offset = 0;
            desc.sample_len = buf_size;
            desc.loop_start = 0;
            desc.loop_len = buf_size;
            desc.format = 0U;
            AudioChannel_InitVoice(ch_idx, &desc, 1);
            pitch_f = ((f32)(u32)pitch / (f32)gAudioEngine_StepFrame_State) * 4096.0f;
            if (pitch_f >= AUDIO_S32_OVERFLOW_F32) {
                pitch_fixed = (s32)(pitch_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U;
            } else {
                pitch_fixed = (s32)pitch_f;
            }
            AudioChannel_SetPitchRatio(ch_idx, (s16)(pitch_fixed & 0xFFFF));
            AudioChannel_SetStereoGain(ch_idx, (u32)vol << 16, (u32)pan << 16, (u32)surround << 16, (u32)flags << 16);
            AudioChannel_ResetEnvelope(ch_idx);
        }
        TwineEngineLock_Release();
        return ch_idx;
    }
    return -1;
}

s32 AudioStream_CalcBufferBytes(s32 sample_count) {
    return (sample_count + 4) * 2;
}

void AudioStream_SetChannelMix(s32 channel_idx, s32 volume, s32 pan, s32 surround, u8 flags) {
    if ((AudioDriver_IsInitializedFlag() != 0U) && (channel_idx != -1)) {
        TwineEngineLock_Acquire();
        AudioChannel_SetStereoGain(channel_idx, (u32)(volume & 0xFF) << 16, (u32)(pan & 0xFF) << 16, (u32)(surround & 0xFF) << 16, (u32)flags << 16);
        TwineEngineLock_Release();
    }
}

void AudioStream_StopChannel(s32 channel_idx) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        AudioStreamChannel *st = &Audio_GetStreamTable()[channel_idx];

        TwineEngineLock_Acquire();
        if (st->active == 1) {
            st->active = 0;
            AudioVoice_FreeStreamVoice(channel_idx);
        }
        TwineEngineLock_Release();
    }
}
