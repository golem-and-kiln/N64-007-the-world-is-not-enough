/* Modular unit audio/audio_channel: TwineChannelTable_IsActive, AudioChannel_AreAnyPaused, AudioChannel_InitVoice and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

s32 TwineChannelTable_IsActive(s32 channel_idx) {
    AudioChannelState *channels = Audio_GetChannelTable();

    return channels[channel_idx].active != 0U;
}

s32 AudioChannel_AreAnyPaused(void) {
    return 0;
}

void AudioChannel_InitVoice(s32 channel_idx, void *sample_desc, s32 pitch) {
    AudioChannelState *channels = Audio_GetChannelTable();
    AudioChannelState *ch = &channels[channel_idx & 0xFFFF];
    AudioSampleDesc *desc = sample_desc;
    u32 loop_tail;

    ch->pitch_ratio = 0x1000;
    ch->active = 0U;
    ch->flags = 0U;
    ch->loop_enabled = 1U;
    ch->env_cur_18 = 0;
    ch->env_cur_1A = 0;
    ch->env_cur_1C = 0;
    ch->env_cur_1E = 0;
    ch->gain_right = 0;
    ch->gain_left = 0;
    ch->aux_left = 0;
    ch->aux_right = 0;
    if ((pitch & 0xFF) != 0) {
        AudioChannelState *raw_ch = &channels[channel_idx];

        raw_ch->attack_time = 0U;
        raw_ch->decay_time = 0U;
        raw_ch->sustain_level = 1.0f;
        raw_ch->release_time = 0x14U;
    }
    ch = &channels[channel_idx];
    ch->sample_addr = desc->sample_addr;
    ch->sample_pos = (f64)(u32)desc->base_rate_or_offset;
    ch->sample_offset = desc->base_rate_or_offset;
    ch->base_rate = desc->base_rate_or_offset;
    ch->sample_len = desc->sample_len;
    ch->loop_start = desc->loop_start;
    ch->loop_len = desc->loop_len;
    ch->sample_format = desc->format;
    if (ch->loop_len == 0) {
        ch->loop_tail = 0U;
    } else {
        loop_tail = (u32)(ch->sample_len - (ch->loop_start + ch->loop_len));
        ch->loop_tail = loop_tail;
        if (loop_tail < 0xAU) {
            ch->loop_tail = 0U;
        }
    }
    if (((u32)desc->sample_addr & 0xF0000000U) != 0x80000000U) {
        ch->flags |= 1U;
    }
}

void AudioChannel_TriggerRelease(s32 channel_idx, s32 fade_enable) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];

    ch->release_time = 0x14U;
    if ((fade_enable & 0xFF) != 0) {
        ch->env_stage = 3U;
        ch->env_target = 0.0f;
        ch->env_rate = 0.0f;
        ch->env_start = ch->env_level;
        ch->env_timer = ch->release_time;
    }
}

void AudioChannel_SetLoopRange(s32 channel_idx, void *loop_desc) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];
    AudioEnvelopeDesc *env = loop_desc;

    ch->attack_time = env->attack_time;
    ch->decay_time = env->decay_time;
    ch->sustain_level = (f32)((f64)env->sustain_level * AUDIO_ENV_SUSTAIN_SCALE);
    ch->release_time = env->release_time;
}

void AudioChannel_ResetEnvelope(s32 channel_idx) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx & 0xFFFF];

    ch->env_stage = 0U;
    ch->env_rate = 0.0f;
    ch->env_start = 0.0f;
    ch->env_level = 0.0f;
    ch->env_target = 1.0f;
    ch->active = 1U;
    ch->env_timer = ch->attack_time;
}

void AudioChannel_ClearLoopFlag(s32 channel_idx) {
    Audio_GetChannelTable()[channel_idx].loop_enabled = 0U;
}

void AudioChannel_NoopSync(void) {
}

void AudioChannel_SetPitchRatio(s32 channel_idx, s16 pitch_ratio) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];

    if ((u32)((s32)pitch_ratio & 0xFFFF) < 0x2001U) {
        ch->pitch_ratio = pitch_ratio;
        return;
    }
    ch->pitch_ratio = 0x2000;
}

void AudioChannel_SetStereoGain(s32 channel_idx, u32 volume, u32 pan, u32 surround_pan, u32 flags) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];

    AudioMixer_ComputePanVolumes(&ch->gain_left, &ch->gain_right, volume, pan, surround_pan, &ch->aux_left, flags, &ch->aux_right);
}

void AudioChannel_StopImmediate(s32 channel_idx) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];

    if (ch->active != 0U) {
        ch->active = 0U;
        ch->stopped_flag = 1U;
    }
}

void AudioChannel_KeyOff(s32 channel_idx) {
    AudioChannelState *ch = &Audio_GetChannelTable()[channel_idx];

    if (ch->active != 0U) {
        ch->release_time = 0x14U;
        if (ch->loop_enabled != 0U) {
            ch->loop_enabled = 0U;
            return;
        }
        ch->env_stage = 3U;
        ch->env_target = 0.0f;
        ch->env_rate = 0.0f;
        ch->env_start = ch->env_level;
        ch->env_timer = ch->release_time;
    }
}

void AudioChannel_ClearActiveFlag(s32 channel_idx) {
    Audio_GetChannelTable()[channel_idx].active = 0U;
}

s32 AudioChannel_GetSampleOffset(s32 channel_idx) {
    return Audio_GetChannelTable()[channel_idx].sample_offset;
}
