/* Modular unit audio/voice_codec: VoiceCodec_InitDecoder, VoiceCodec_DecodeNextFrame, VoiceCodec_AdvancePlaybackTicks and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

static VoiceCodecSynthCtx sVoiceSynthCtx;
static u32 VoiceCodec_ReadStreamBits(VoiceCodecState *state, u32 *bit_pos, u32 *word_val, s32 *bits_left, s32 num_bits);

static u32 VoiceCodec_ReadStreamBits(VoiceCodecState *state, u32 *bit_pos, u32 *word_val, s32 *bits_left, s32 num_bits) {
    u32 out_bits;

    if (*bits_left > num_bits) {
        out_bits = *word_val & ((1U << num_bits) - 1U);
        *word_val >>= num_bits;
        *bits_left -= num_bits;
        return out_bits;
    }

    *bit_pos += 0x20U;
    out_bits = *word_val & ((1U << *bits_left) - 1U);
    *word_val = state->bitstream_buf[(*bit_pos >> 5) & 0x3FFU];
    if (*bits_left != num_bits) {
        out_bits |= (*word_val & ((1U << (num_bits - *bits_left)) - 1U)) << *bits_left;
    }
    *word_val >>= (num_bits - *bits_left);
    *bits_left += 0x20 - num_bits;
    return out_bits;
}

void VoiceCodec_InitDecoder(void *decoder, s32 stream_cb, s32 stream_ctx, s32 output_cb, s32 user_data) {
    VoiceCodecState *state = decoder;

    bzero(state, 0x190U);
    state->prev_pitch_lag = 0x28;
    VoiceCodec_SetStreamCb(state, user_data);
    state->stream_ctx = stream_cb;
    state->output_buf = stream_ctx;
    state->output_buf_size = output_cb;
    state->drain_samples_left = 0;
    osCreateMesgQueue(&state->dma_mq, &state->dma_msg_buf, 1);
    if ((stream_cb == 0) || (user_data == 0)) {
        state->state = VOICE_STATE_IDLE;
    } else {
        state->state = VOICE_STATE_BUFFERING;
    }
    state->dma_busy = 0;
    state->stream_flags = 0;
    state->words_remaining = 0U;
    state->frames_remaining = 0U;
    state->bit_offset = 0U;
    state->dma_byte_offset = 0;
    state->read_word_offset = 0;
    state->decoded_samples = 0U;
    state->playback_samples = 0U;
    state->max_frames_per_tick = 2;
}

void VoiceCodec_DecodeNextFrame(void *decoder) {
    VoiceCodecState *state = decoder;
    s8 frames_budget = state->max_frames_per_tick;
    u32 decoded;
    u32 buffered_samples;
    u32 ring_limit;

    if ((state->dma_busy != 0) && (osRecvMesg(&state->dma_mq, NULL, 0) >= 0)) {
        if (state->dma_byte_offset == 0) {
            u32 hdr1 = state->bitstream_buf[1];

            state->frames_remaining = (u16)(hdr1 >> 16);
            state->stream_flags = (s16)(hdr1 & 0xFFFFU);
            state->words_remaining = state->bitstream_buf[2] & 0xFFFFFFU;
            state->bit_offset = 0x60U;
        }
        state->dma_byte_offset += 0x400;
        if (state->words_remaining >= 0x101U) {
            state->words_remaining -= 0x100U;
        } else {
            state->words_remaining = 0U;
        }
        state->dma_busy = 0;
    }

    if ((state->dma_busy == 0) &&
        ((state->state == VOICE_STATE_BUFFERING) ||
         (state->state == VOICE_STATE_READY) ||
         (state->state == VOICE_STATE_PLAYING))) {
        s32 dma_off = state->dma_byte_offset;

        if ((u32)(dma_off - state->read_word_offset) < 0xC01U) {
            s32 chunk_bytes;

            if (dma_off == 0) {
                chunk_bytes = 0x400;
            } else {
                u32 words_left = state->words_remaining;

                chunk_bytes = (words_left >= 0x101U) ? 0x400 : (s32)(words_left * 4U);
            }
            if (chunk_bytes > 0) {
                state->dma_busy = 1;
                state->stream_cb(
                    state->stream_ctx + dma_off,
                    &state->bitstream_buf[((u32)dma_off & 0xFF8U) >> 2],
                    chunk_bytes,
                    &state->dma_mq);
            }
        }
    }

    decoded = state->decoded_samples;
    buffered_samples = decoded - state->playback_samples;
    ring_limit = (u32)(state->output_buf_size - AUDIO_VOICE_FRAME_SAMPLES);

    while ((buffered_samples < ring_limit) &&
           ((state->state == VOICE_STATE_BUFFERING) || ((s32)state->frames_remaining > 0)) &&
           (((state->dma_byte_offset != 0) && (state->words_remaining == 0U)) ||
            ((u32)(state->dma_byte_offset - state->read_word_offset) >= 0x25U)) &&
           (frames_budget > 0)) {
        void *pcm_dst = Audio_EntryPlusOffset(
            (OpaquePtr)(uintptr_t)(u32)(state->output_buf),
            (s32)(((decoded % (u32)state->output_buf_size) >> 2) * 8U));

        VoiceCodec_DecodeBitstreamFrame(state, (s32)(uintptr_t)(pcm_dst));
        state->read_word_offset = (s32)((state->bit_offset >> 3) & ~3U);
        state->decoded_samples += AUDIO_VOICE_FRAME_SAMPLES;
        state->frames_remaining--;
        if (state->frames_remaining == 0U) {
            state->drain_samples_left = state->output_buf_size;
        }
        decoded = state->decoded_samples;
        frames_budget--;
        buffered_samples = decoded - state->playback_samples;
        ring_limit = (u32)(state->output_buf_size - AUDIO_VOICE_FRAME_SAMPLES);
    }

    if (((state->state == VOICE_STATE_PLAYING) || (state->state == VOICE_STATE_STOPPED)) &&
        ((s32)state->frames_remaining <= 0) &&
        (buffered_samples < ring_limit) &&
        (frames_budget > 0)) {
        do {
            void *pcm_dst = Audio_EntryPlusOffset(
                (OpaquePtr)(uintptr_t)(u32)(state->output_buf),
                (s32)(((decoded % (u32)state->output_buf_size) >> 2) * 8U));

            bzero(pcm_dst, 0x140U);
            decoded = state->decoded_samples + AUDIO_VOICE_FRAME_SAMPLES;
            state->decoded_samples = decoded;
            buffered_samples = decoded - state->playback_samples;
            frames_budget--;
        } while ((buffered_samples < (u32)(state->output_buf_size - AUDIO_VOICE_FRAME_SAMPLES)) &&
                 (frames_budget > 0));
    }

    if ((state->state == VOICE_STATE_BUFFERING) &&
        (buffered_samples >= (u32)(state->output_buf_size - 0x140))) {
        state->state = VOICE_STATE_READY;
    }
}

u32 VoiceCodec_AdvancePlaybackTicks(void *decoder, u32 delta_ticks) {
    VoiceCodecState *state = decoder;

    if (state->state == VOICE_STATE_PLAYING) {
        s32 drain_left = state->drain_samples_left;
        u32 available;
        u32 consumed;

        if (drain_left > 0) {
            s32 next_drain = drain_left - (s32)delta_ticks;

            state->drain_samples_left = next_drain;
            if (next_drain <= 0) {
                state->state = VOICE_STATE_STOPPED;
                state->drain_samples_left = 0;
            }
        }
        available = state->decoded_samples - state->playback_samples;
        consumed = (delta_ticks < available) ? delta_ticks : available;
        state->playback_samples += consumed;
        return consumed;
    }

    return 0U;
}

void VoiceCodec_StartPlayback(void *decoder) {
    VoiceCodecState *state = decoder;

    if (state->state == VOICE_STATE_READY) {
        state->state = VOICE_STATE_PLAYING;
    }
}

void VoiceCodec_StopPlayback(void *decoder) {
    VoiceCodecState *state = decoder;

    state->state = VOICE_STATE_STOPPED;
}

void VoiceCodec_TransformSubbandParams(void *decoder, void *frame_hdr, s32 flags, s32 band_offset) {
    VoiceCodecState *state = decoder;
    s16 *larc = frame_hdr;
    s16 *lar_dst = state->lar_prev[state->lar_buf_idx];
    s32 step_t2;
    s32 step_t8;
    s32 step_t9;

    lar_dst[0] = (s16)(((s32)(((u32)((larc[0] - 0x20) << 10) * 0x3333U) + 0x4000U) >> 15) * 2);
    lar_dst[1] = (s16)(((s32)(((u32)((larc[1] - 0x20) << 10) * 0x3333U) + 0x4000U) >> 15) * 2);
    lar_dst[2] = (s16)(((s32)(((u32)((larc[2] - 0x10) << 10) * 0x3333U) + 0xFCCD1000U) >> 15) * 2);
    lar_dst[3] = (s16)(((s32)(((u32)((larc[3] - 0x10) << 10) * 0x3333U) + 0x04003C00U) >> 15) * 2);
    lar_dst[4] = (s16)(((s32)(((u32)((larc[4] - 8) << 10) * 0x4B17U) + 0xFFC91B1CU) >> 15) * 2);
    lar_dst[5] = (s16)(((s32)((((u32)(larc[5] - 8) << 10) * 0x4444U) + 0x03BBF800U) >> 15) * 2);

    step_t2 = (s32)(larc[6] - 4) << 10;
    lar_dst[6] = (s16)(((s32)(((u32)step_t2 * 0x7ADEU) + 0x0147936CU) >> 15) * 2);

    step_t8 = (s32)(larc[7] - 4);
    step_t9 = step_t8 << 10;
    lar_dst[7] = (s16)(((s32)(((u32)step_t9 * 0x1D04CU) + 0x040D6B40U) >> 15) * 2);

    VoiceCodec_ApplySynthesisWindow(state, flags, band_offset, 0);
    state->lar_buf_idx ^= 1;
}

void VoiceCodec_ReconstructSpectrum(s32 band_count, s32 mode, s16 *out_left, s16 *out_right, s16 *qmf_a, s16 *qmf_b, s32 gain_table, s32 step) {
    s16 rpe_buf[AUDIO_VOICE_SUBFRAME_SAMPLES];
    s16 *nc_ptr = out_left;
    s16 *bc_ptr = out_right;
    s16 *mc_ptr = qmf_a;
    s16 *xmaxc_ptr = qmf_b;
    s16 *xmc_ptr = Audio_S32ToS16Ptr(gain_table);
    s32 sub;

    for (sub = 0; sub < 4; sub++) {
        VoiceCodec_DequantizeBandPair((s32)xmaxc_ptr[sub], (s32)mc_ptr[sub], xmc_ptr, rpe_buf);
        VoiceCodec_UpdatePitchLag((OpaquePtr)(uintptr_t)(u32)(band_count), nc_ptr[sub], (s32)bc_ptr[sub], rpe_buf);
        xmc_ptr += AUDIO_VOICE_RPE_PULSES;
    }

    VoiceCodec_TransformSubbandParams(
        (OpaquePtr)(uintptr_t)(u32)(band_count),
        (OpaquePtr)(uintptr_t)(u32)(mode),
        band_count,
        step);
}

s32 VoiceCodec_DecodeFrameHeader(s32 flags, void *bitstream, s32 out_len) {
    u8 *bytes = bitstream;
    s16 larc[8];
    s16 nc[4];
    s16 bc[4];
    s16 mc[4];
    s16 xmaxc[4];
    s16 xmc[4][AUDIO_VOICE_RPE_PULSES];
    s32 sub;
    u8 *p;

    larc[0] = (s16)(((bytes[1] >> 6) & 3) | ((bytes[0] & 0xF) * 4));
    larc[1] = (s16)(bytes[1] & 0x3F);
    larc[2] = (s16)((bytes[2] >> 3) & 0x1F);
    larc[3] = (s16)(((bytes[3] >> 6) & 3) | ((bytes[2] & 7) * 4));
    larc[4] = (s16)((bytes[3] >> 2) & 0xF);
    larc[5] = (s16)(((bytes[4] >> 6) & 3) | ((bytes[3] & 3) * 4));
    larc[6] = (s16)((bytes[4] >> 3) & 7);
    larc[7] = (s16)(bytes[4] & 7);

    p = &bytes[5];
    for (sub = 0; sub < 4; sub++) {
        nc[sub] = (s16)((p[0] >> 1) & 0x7F);
        bc[sub] = (s16)(((p[1] >> 7) & 1) | ((p[0] & 1) * 2));
        mc[sub] = (s16)((p[1] >> 5) & 3);
        xmaxc[sub] = (s16)(((p[2] >> 7) & 1) | ((p[1] & 0x1F) * 2));
        xmc[sub][0] = (s16)((p[2] >> 4) & 7);
        xmc[sub][1] = (s16)((p[2] >> 1) & 7);
        xmc[sub][2] = (s16)(((p[3] >> 6) & 3) | ((p[2] & 1) * 4));
        xmc[sub][3] = (s16)((p[3] >> 3) & 7);
        xmc[sub][4] = (s16)(p[3] & 7);
        xmc[sub][5] = (s16)((p[4] >> 5) & 7);
        xmc[sub][6] = (s16)((p[4] >> 2) & 7);
        xmc[sub][7] = (s16)(((p[5] >> 7) & 1) | ((p[4] & 3) * 2));
        xmc[sub][8] = (s16)((p[5] >> 4) & 7);
        xmc[sub][9] = (s16)((p[5] >> 1) & 7);
        xmc[sub][10] = (s16)(((p[6] >> 6) & 3) | ((p[5] & 1) * 4));
        xmc[sub][11] = (s16)((p[6] >> 3) & 7);
        xmc[sub][12] = (s16)(p[6] & 7);
        p += 7;
    }

    VoiceCodec_ReconstructSpectrum(
        flags,
        (s32)(uintptr_t)(larc),
        nc,
        bc,
        mc,
        xmaxc,
        (s32)(uintptr_t)(xmc),
        out_len);
    return 0;
}

s32 VoiceCodec_DecodeBitstreamFrame(void *decoder, s32 frame_flags) {
    VoiceCodecState *state = decoder;
    u32 bit_pos = state->bit_offset;
    u32 bit_in_word = bit_pos & 0x1FU;
    s32 bits_left = 0x20 - (s32)bit_in_word;
    u32 word_val = state->bitstream_buf[(bit_pos >> 5) & 0x3FFU] >> bit_in_word;

    if ((state->silence_repeat_count == 0) && (state->zero_repeat_count == 0)) {
        u32 is_zero_run = VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 1);

        if (is_zero_run != 0U) {
            state->zero_repeat_count = (s16)(VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 4) + 1U);
        } else {
            state->silence_repeat_count = (s16)(VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 7) + 1U);
        }
    }

    if (state->zero_repeat_count != 0) {
        bzero((OpaquePtr)(uintptr_t)(u32)(frame_flags), 0x140U);
        state->zero_repeat_count--;
    } else {
        s16 larc[8];
        s16 nc[4];
        s16 bc[4];
        s16 mc[4];
        s16 xmaxc[4];
        s16 xmc[4][AUDIO_VOICE_RPE_PULSES];
        s32 sub;

        larc[0] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 6);
        larc[1] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 6);
        larc[2] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 5);
        larc[3] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 5);
        larc[4] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 4);
        larc[5] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 4);
        larc[6] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 3);
        larc[7] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 3);

        for (sub = 0; sub < 4; sub++) {
            s32 p_idx;

            nc[sub] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 7);
            bc[sub] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 2);
            mc[sub] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 2);
            xmaxc[sub] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 6);
            for (p_idx = 0; p_idx < AUDIO_VOICE_RPE_PULSES; p_idx++) {
                xmc[sub][p_idx] = (s16)VoiceCodec_ReadStreamBits(state, &bit_pos, &word_val, &bits_left, 3);
            }
        }

        state->silence_repeat_count--;
        VoiceCodec_ReconstructSpectrum(
            (s32)(uintptr_t)(state),
            (s32)(uintptr_t)(larc),
            nc,
            bc,
            mc,
            xmaxc,
            (s32)(uintptr_t)(xmc),
            frame_flags);
    }

    state->bit_offset = ((bit_pos & ~0x1FU) - (u32)bits_left) + 0x20U;
    return 0;
}

void VoiceCodec_DequantizeBandPair(s32 code, s32 scale, s16 *out_a, s16 *out_b) {
    static const s8 kSubnormalXmaxTable[8] = {
        -0x39, -0x29, -0x1D, -0x19, -0x0F, -0x0D, -0x0B, -0x09
    };
    s32 exp_val;
    s32 mant_val;
    s32 shift;
    s32 round_bias;
    s32 mult_scale;
    s32 i;

    if (code <= 7) {
        s8 packed = kSubnormalXmaxTable[code];

        exp_val = packed >> 4;
        mant_val = packed & 7;
    } else {
        exp_val = (code - 8) >> 3;
        mant_val = code & 7;
    }

    mult_scale = (mant_val << 11) + 0x47FF;
    shift = 6 - exp_val;
    round_bias = 1 << (shift - 1);

    for (i = 0; i < AUDIO_VOICE_RPE_PULSES; i++) {
        s32 scaled = (((((s32)out_a[i] << 13) - 0x7000) * mult_scale) + 0x4000) >> 15;

        out_a[i] = (s16)((scaled + round_bias) >> shift);
    }

    for (i = 0; i < AUDIO_VOICE_SUBFRAME_SAMPLES; i++) {
        out_b[i] = 0;
    }

    for (i = 0; i < AUDIO_VOICE_RPE_PULSES; i++) {
        out_b[scale + (i * 3)] = out_a[i];
    }
}

void VoiceCodec_UpdatePitchLag(void *decoder, s16 pitch_lag, s32 mode, s16 *out_buf) {
    static const s16 kLtpGainTable[4] = {
        0x0CCD, 0x2CCD, 0x5333, 0x7FFF
    };
    VoiceCodecState *state = decoder;
    s16 lag = state->prev_pitch_lag;
    s32 gain;
    s32 i;

    if ((pitch_lag >= 0x28) && (pitch_lag <= 0x78)) {
        lag = pitch_lag;
    }
    state->prev_pitch_lag = lag;
    gain = (s32)(u16)kLtpGainTable[mode];

    for (i = 0; i < 120; i++) {
        state->ltp_history[i] = state->ltp_history[i + 40];
    }

    for (i = 0; i < AUDIO_VOICE_SUBFRAME_SAMPLES; i++) {
        s32 pred = ((s32)state->ltp_history[(120 - lag) + i] * gain) + 0x4000;

        state->ltp_history[120 + i] = (s16)((pred >> 15) + (s32)out_buf[i]);
    }
}

void VoiceCodec_SynthesizeQmfBand(void) {
    s32 count = sVoiceSynthCtx.sample_count;
    s16 *src = sVoiceSynthCtx.src_samples;
    s16 *dst = sVoiceSynthCtx.dst_samples;

    do {
        s32 x = *src++;
        s32 s;

        x -= ((sVoiceSynthCtx.qmf_state[7] * sVoiceSynthCtx.rp[7]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[7] = (((sVoiceSynthCtx.rp[7] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[6];

        x -= ((sVoiceSynthCtx.qmf_state[6] * sVoiceSynthCtx.rp[6]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[6] = (((sVoiceSynthCtx.rp[6] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[5];

        x -= ((sVoiceSynthCtx.qmf_state[5] * sVoiceSynthCtx.rp[5]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[5] = (((sVoiceSynthCtx.rp[5] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[4];

        x -= ((sVoiceSynthCtx.qmf_state[4] * sVoiceSynthCtx.rp[4]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[4] = (((sVoiceSynthCtx.rp[4] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[3];

        x -= ((sVoiceSynthCtx.qmf_state[3] * sVoiceSynthCtx.rp[3]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[3] = (((sVoiceSynthCtx.rp[3] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[2];

        x -= ((sVoiceSynthCtx.qmf_state[2] * sVoiceSynthCtx.rp[2]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[2] = (((sVoiceSynthCtx.rp[2] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[1];

        x -= ((sVoiceSynthCtx.qmf_state[1] * sVoiceSynthCtx.rp[1]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[1] = (((sVoiceSynthCtx.rp[1] * x) + 0x4000) >> 15) + sVoiceSynthCtx.qmf_state[0];

        x -= ((sVoiceSynthCtx.qmf_state[0] * sVoiceSynthCtx.rp[0]) + 0x4000) >> 15;
        sVoiceSynthCtx.qmf_state[0] = x;

        x += ((0x6E14 * (s32)sVoiceSynthCtx.deemph_state) + 0x4000) >> 15;
        sVoiceSynthCtx.deemph_state = (s16)x;

        s = x << 1;
        if (((s >> 15) + 1) >> 1 != 0) {
            s = ((((s >> 15) + 1) >> 1) < 0) ? -0x8000 : 0x7FFF;
        }
        *dst++ = (s16)(s & ~7);
        count--;
    } while (count >= 0);
}

void VoiceCodec_ApplySynthesisWindow(void *decoder, s32 sample_count, s32 stride, s32 output_ptr) {
    VoiceCodecState *state = decoder;
    VoiceCodecState *ltp_src = (OpaquePtr)(uintptr_t)(u32)(sample_count);
    s16 *pcm_out = Audio_S32ToS16Ptr(stride);
    s32 i;

    (void)output_ptr;

    for (i = 0; i < 8; i++) {
        sVoiceSynthCtx.qmf_state[i] = state->qmf_state[i];
    }
    sVoiceSynthCtx.deemph_state = state->deemph_state;

    sVoiceSynthCtx.blend_mode = VOICE_BLEND_QUARTER;
    VoiceCodec_RunPostFilter(state);
    sVoiceSynthCtx.src_samples = &ltp_src->ltp_history[0];
    sVoiceSynthCtx.dst_samples = &pcm_out[0];
    sVoiceSynthCtx.sample_count = 0xC;
    VoiceCodec_SynthesizeQmfBand();

    sVoiceSynthCtx.blend_mode = VOICE_BLEND_HALF;
    VoiceCodec_RunPostFilter(state);
    sVoiceSynthCtx.src_samples = &ltp_src->ltp_history[13];
    sVoiceSynthCtx.dst_samples = &pcm_out[13];
    sVoiceSynthCtx.sample_count = 0xD;
    VoiceCodec_SynthesizeQmfBand();

    sVoiceSynthCtx.blend_mode = VOICE_BLEND_THREE_QUARTER;
    VoiceCodec_RunPostFilter(state);
    sVoiceSynthCtx.src_samples = &ltp_src->ltp_history[27];
    sVoiceSynthCtx.dst_samples = &pcm_out[27];
    sVoiceSynthCtx.sample_count = 0xC;
    VoiceCodec_SynthesizeQmfBand();

    sVoiceSynthCtx.blend_mode = VOICE_BLEND_FULL;
    VoiceCodec_RunPostFilter(state);
    sVoiceSynthCtx.src_samples = &ltp_src->ltp_history[40];
    sVoiceSynthCtx.dst_samples = &pcm_out[40];
    sVoiceSynthCtx.sample_count = 0x77;
    VoiceCodec_SynthesizeQmfBand();

    for (i = 0; i < 8; i++) {
        state->qmf_state[i] = sVoiceSynthCtx.qmf_state[i];
    }
    state->deemph_state = sVoiceSynthCtx.deemph_state;
}

void VoiceCodec_RunPostFilter(void *decoder) {
    VoiceCodecState *state = decoder;
    s16 *prev_buf;
    s16 *curr_buf;
    s32 i;

    if (state->lar_buf_idx == 0) {
        prev_buf = state->lar_prev[0];
        curr_buf = state->lar_prev[1];
    } else {
        prev_buf = state->lar_prev[1];
        curr_buf = state->lar_prev[0];
    }

    for (i = 0; i < 8; i++) {
        sVoiceSynthCtx.prev_lar = prev_buf[i];
        sVoiceSynthCtx.curr_lar = curr_buf[i];
        switch ((VoiceCodecBlendMode)sVoiceSynthCtx.blend_mode) {
        case VOICE_BLEND_QUARTER:
            VoiceCodec_BlendBandQuarterStep();
            break;
        case VOICE_BLEND_HALF:
            VoiceCodec_BlendBandHalfStep();
            break;
        case VOICE_BLEND_THREE_QUARTER:
            VoiceCodec_BlendBandThreeQuarterStep();
            break;
        case VOICE_BLEND_FULL:
        default:
            VoiceCodec_ClampAndPackSample();
            break;
        }
        sVoiceSynthCtx.rp[i] = sVoiceSynthCtx.packed_rp;
    }
}

void VoiceCodec_BlendBandQuarterStep(void) {
    s32 curr = sVoiceSynthCtx.curr_lar >> 1;

    sVoiceSynthCtx.prev_lar = (sVoiceSynthCtx.prev_lar >> 2) + curr + (curr >> 1);
    VoiceCodec_ClampAndPackSample();
}

void VoiceCodec_BlendBandHalfStep(void) {
    sVoiceSynthCtx.prev_lar = (sVoiceSynthCtx.prev_lar >> 1) + (sVoiceSynthCtx.curr_lar >> 1);
    VoiceCodec_ClampAndPackSample();
}

void VoiceCodec_BlendBandThreeQuarterStep(void) {
    s32 prev_half = sVoiceSynthCtx.prev_lar >> 1;
    s32 curr_quarter = (sVoiceSynthCtx.curr_lar >> 2) + prev_half;

    sVoiceSynthCtx.prev_lar = (prev_half >> 1) + curr_quarter;
    VoiceCodec_ClampAndPackSample();
}

void VoiceCodec_ClampAndPackSample(void) {
    s32 val = sVoiceSynthCtx.prev_lar;
    s32 neg_flag = 0;
    s32 scaled;
    s32 clamped;

    if (val < 0) {
        val = -val;
        neg_flag = 1;
    }

    if (val < 0x2B33) {
        scaled = val << 1;
    } else if (val < 0x4E66) {
        scaled = val + 0x2B33;
    } else {
        scaled = (val >> 2) + 0x6600;
    }

    clamped = (scaled > 0x7FFF) ? 0x7FFF : scaled;
    if (neg_flag != 0) {
        clamped = -clamped;
    }
    sVoiceSynthCtx.packed_rp = (s16)clamped;
}
