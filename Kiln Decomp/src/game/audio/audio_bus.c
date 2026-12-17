/* Modular unit audio/audio_bus: AudioBus_StartVolumeFade, AudioBus_IsFading, AudioBus_StartPanFade and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

static void AudioBus_ApplyPanFade(AudioBusState *bus, s32 target_pan_q16, s32 duration_ticks, u32 timer_q8);
static void AudioBus_ApplyVolumeFade(AudioBusState *bus, s32 target_vol_q16, s32 duration_ticks, u32 timer_q8, u8 action, s32 stop_seq_id);

static void AudioBus_ApplyVolumeFade(AudioBusState *bus, s32 target_vol_q16, s32 duration_ticks, u32 timer_q8, u8 action, s32 stop_seq_id) {
    bus->target_vol = target_vol_q16;
    bus->vol_timer = (s32)timer_q8;
    bus->vol_step = (target_vol_q16 - bus->cur_vol) / duration_ticks;
    bus->vol_fade_action = action;
    bus->stop_seq_id = stop_seq_id;
}

static void AudioBus_ApplyPanFade(AudioBusState *bus, s32 target_pan_q16, s32 duration_ticks, u32 timer_q8) {
    bus->target_pan = target_pan_q16;
    bus->pan_timer = (s32)timer_q8;
    bus->pan_step = (target_pan_q16 - bus->cur_pan) / duration_ticks;
}

void AudioBus_StartVolumeFade(u8 bus_idx, u16 duration_ms, u8 target_vol, u8 mode, u8 stop_on_zero) {
    AudioBusState *buses = Audio_GetBusTable();
    s32 dur = (duration_ms == 0U) ? 1 : (s32)duration_ms;
    u32 timer_q8 = (u32)dur;
    s32 target_q16 = (s32)((u32)bus_idx << 16);
    u32 idx;

    TwineBitStream_ShiftLeftByte(&timer_q8);
    switch ((AudioBusFadeTarget)target_vol) {
        case AUDIO_BUS_TARGET_STATE_2:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PAUSED_A) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_3:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PAUSED_B) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATES_2_3:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if ((u32)((s32)buses[idx].state - AUDIO_BUS_STATE_PAUSED_A) < 2U) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_0:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PLAYING_A) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_1:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PLAYING_B) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATES_0_1:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if ((u32)buses[idx].state < 2U) {
                    buses[idx].target_vol = target_q16;
                    buses[idx].vol_timer = (s32)timer_q8;
                    buses[idx].stop_seq_id = -1;
                    buses[idx].vol_step = (target_q16 - buses[idx].cur_vol) / dur;
                }
            }
            break;
        default:
            AudioBus_ApplyVolumeFade(&buses[target_vol], target_q16, dur, timer_q8, mode, (s32)stop_on_zero);
            break;
    }
}

u32 AudioBus_IsFading(s32 bus_idx) {
    AudioBusState *bus = &Audio_GetBusTable()[bus_idx & 0xFF];

    if ((bus->state != AUDIO_BUS_STATE_INACTIVE) && (bus->vol_timer != 0)) {
        return (u32)bus->vol_step >> 31;
    }
    return 0U;
}

void AudioBus_StartPanFade(u8 bus_idx, u16 duration_ms, u8 target_pan) {
    AudioBusState *buses = Audio_GetBusTable();
    s32 dur = (duration_ms == 0U) ? 1 : (s32)duration_ms;
    u32 timer_q8 = (u32)dur;
    s32 target_q16 = (s32)((u32)bus_idx << 16);
    u32 idx;

    TwineBitStream_ShiftLeftByte(&timer_q8);
    switch ((AudioBusFadeTarget)target_pan) {
        case AUDIO_BUS_TARGET_STATE_2:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PAUSED_A) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_3:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PAUSED_B) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATES_2_3:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if ((u32)((s32)buses[idx].state - AUDIO_BUS_STATE_PAUSED_A) < 2U) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_0:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PLAYING_A) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATE_1:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if (buses[idx].state == AUDIO_BUS_STATE_PLAYING_B) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        case AUDIO_BUS_TARGET_STATES_0_1:
            for (idx = 0U; idx < AUDIO_MAX_BUSES; idx++) {
                if ((u32)buses[idx].state < 2U) {
                    AudioBus_ApplyPanFade(&buses[idx], target_q16, dur, timer_q8);
                }
            }
            break;
        default:
            AudioBus_ApplyPanFade(&buses[target_pan], target_q16, dur, timer_q8);
            break;
    }
}

void AudioBus_SetState(u8 bus_idx, s8 state) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        Audio_GetBusTable()[bus_idx].state = state;
    }
}
