/* Modular unit audio/audio_bus_2: AudioBus_ReleaseVoiceSlot, AudioBus_AcquireVoiceSlot, AudioBus_ResetVoiceSlots. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

void AudioBus_ReleaseVoiceSlot(void *voice) {
    AudioVoice *v = voice;
    u8 voice_idx = (u8)v->voice_handle_id;
    AudioVoiceSlotLink *bus_links = Audio_GetBusLinks();
    AudioVoiceSlotLink *slot = &bus_links[voice_idx];
    u8 *bus_heads = Audio_GetBusHeadVoices();
    AudioBusPriorityLink *bus_prio = Audio_GetBusPriorityLinks();

    if (slot->active == 1U) {
        u8 prev_v = slot->prev_idx;
        u8 next_v = slot->next_idx;

        if (prev_v != 0xFFU) {
            bus_links[prev_v].next_idx = next_v;
        } else {
            bus_heads[v->priority] = next_v;
        }

        if (next_v != 0xFFU) {
            bus_links[next_v].prev_idx = slot->prev_idx;
        } else if (slot->prev_idx == next_v) {
            AudioBusPriorityLink *prio_link = &bus_prio[v->priority];
            u16 next_b = prio_link->next_bus;
            u16 prev_b = prio_link->prev_bus;

            if (prev_b != 0xFFFFU) {
                bus_prio[prev_b].next_bus = next_b;
            } else {
                gAudioBus_ReleaseVoiceSlot_State = next_b;
            }
            if (next_b != 0xFFFFU) {
                bus_prio[next_b].prev_bus = prio_link->prev_bus;
            }
        }
        slot->active = 0U;
    }
}

void AudioBus_AcquireVoiceSlot(void *voice, u8 bus_idx) {
    AudioVoice *v = voice;
    u8 voice_idx = (u8)v->voice_handle_id;
    AudioVoiceSlotLink *bus_links = Audio_GetBusLinks();
    AudioVoiceSlotLink *slot = &bus_links[voice_idx];
    u8 *bus_heads = Audio_GetBusHeadVoices();
    AudioBusPriorityLink *bus_prio = Audio_GetBusPriorityLinks();

    if (slot->active == 1U) {
        if (v->priority == bus_idx) {
            return;
        }
        AudioBus_ReleaseVoiceSlot(v);
    }

    slot->active = 1U;
    slot->prev_idx = 0xFFU;
    slot->next_idx = bus_heads[bus_idx];
    if (slot->next_idx != 0xFFU) {
        bus_links[slot->next_idx].prev_idx = voice_idx;
    } else {
        u16 first_bus = gAudioBus_ReleaseVoiceSlot_State;
        u16 new_bus = (u16)bus_idx;

        if (first_bus != 0xFFFFU) {
            if (new_bus >= first_bus) {
                u16 cur_bus = first_bus;
                u16 prev_bus = first_bus;

                while ((cur_bus != 0xFFFFU) && (new_bus >= cur_bus)) {
                    prev_bus = cur_bus;
                    cur_bus = bus_prio[cur_bus].next_bus;
                }
                bus_prio[prev_bus].next_bus = new_bus;
                bus_prio[new_bus].prev_bus = prev_bus;
                bus_prio[new_bus].next_bus = cur_bus;
                if (cur_bus != 0xFFFFU) {
                    bus_prio[cur_bus].prev_bus = new_bus;
                }
            } else {
                bus_prio[new_bus].next_bus = first_bus;
                bus_prio[new_bus].prev_bus = 0xFFFFU;
                bus_prio[first_bus].prev_bus = new_bus;
                gAudioBus_ReleaseVoiceSlot_State = new_bus;
            }
        } else {
            bus_prio[new_bus].next_bus = 0xFFFFU;
            bus_prio[new_bus].prev_bus = 0xFFFFU;
            gAudioBus_ReleaseVoiceSlot_State = new_bus;
        }
    }
    bus_heads[bus_idx] = voice_idx;
    v->priority = bus_idx;
}

void AudioBus_ResetVoiceSlots(void) {
    AudioVoiceSlotLink *free_links = Audio_GetFreeVoiceLinks();
    AudioVoiceSlotLink *bus_links = Audio_GetBusLinks();
    u8 *bus_heads = Audio_GetBusHeadVoices();
    u8 total = gAudioVoice_TriggerNote_Buffer[0];
    u8 i;
    u32 j;

    for (i = 0U; i < total; i++) {
        free_links[i].prev_idx = (u8)(i - 1U);
        free_links[i].next_idx = (u8)(i + 1U);
        free_links[i].active = 1U;
    }
    free_links[0].prev_idx = 0xFFU;
    free_links[total - 1U].next_idx = 0xFFU;
    gAudioVoice_StealOrAllocate_Buffer_1[0] = 0U;
    gAudioVoice_StealOrAllocate_Buffer_4[0] = (u8)(total - 1U);

    for (i = 0U; i < total; i++) {
        bus_links[i].active = 0U;
    }
    for (j = 0U; j < AUDIO_MAX_BUSES; j++) {
        bus_heads[j] = 0xFFU;
    }
    gAudioBus_ReleaseVoiceSlot_State = 0xFFFFU;
    gAudioVoice_StealOrAllocate_Buffer_2[0] = 0U;
    gAudioVoice_StealOrAllocate_Buffer_3[0] = 0U;
}
