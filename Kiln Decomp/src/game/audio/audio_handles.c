/* Modular unit audio/audio_handles: AudioHandle_InitPool, AudioHandle_FreeVoice, AudioHandle_AllocHandle and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

void AudioHandle_InitPool(void) {
    AudioHandleNode *pool = Audio_GetHandlePool();
    AudioHandleNode *prev_node = NULL;
    s32 i;

    gAudioHandle_InitPool_State = 0U;
    Audio_SetActiveHandlesHead(NULL);
    Audio_SetFreeHandlesHead(&pool[0]);
    for (i = 0; i < AUDIO_MAX_HANDLES; i++) {
        pool[i].prev = prev_node;
        if (prev_node != NULL) {
            prev_node->next = &pool[i];
        }
        prev_node = &pool[i];
    }
    prev_node->next = NULL;
}

void AudioHandle_FreeVoice(void *voice) {
    AudioVoice *v = voice;
    AudioVoice *voices = Audio_GetVoices();

    AudioVoice_UnbindGroupChannelAlias(v);
    if (v->voice_handle_id != -1) {
        s32 prev_idx = v->prev_parent_voice;

        if (prev_idx != -1) {
            voices[(u8)prev_idx].next_child_voice = v->next_child_voice;
            if (v->next_child_voice != -1) {
                voices[(u8)v->next_child_voice].prev_parent_voice = v->prev_parent_voice;
            }
        } else {
            s32 next_idx = v->next_child_voice;

            if (next_idx != prev_idx) {
                u8 child_slot = (u8)v->next_child_voice;

                v->handle_node->voice_idx = next_idx;
                voices[child_slot].prev_parent_voice = prev_idx;
                voices[child_slot].handle_node = v->handle_node;
            } else {
                AudioHandleNode *node = v->handle_node;

                if (node->prev != NULL) {
                    node->prev->next = node->next;
                } else {
                    Audio_SetActiveHandlesHead(node->next);
                }
                if (node->next != NULL) {
                    node->next->prev = node->prev;
                }
                node->next = Audio_GetFreeHandlesHead();
                if (Audio_GetFreeHandlesHead() != NULL) {
                    Audio_GetFreeHandlesHead()->prev = node;
                }
                node->prev = NULL;
                Audio_SetFreeHandlesHead(node);
            }
        }
    }
}

u32 AudioHandle_AllocHandle(void *voice) {
    AudioVoice *v = voice;
    u32 handle_id;
    AudioHandleNode *cur;
    AudioHandleNode *prev_node = NULL;
    AudioHandleNode *free_node;

    do {
        handle_id = gAudioHandle_InitPool_State;
        gAudioHandle_InitPool_State = handle_id + 1U;
    } while (handle_id == 0xFFFFFFFFU);

    cur = Audio_GetActiveHandlesHead();
    while ((cur != NULL) && (handle_id >= cur->handle_id)) {
        if (cur->handle_id == handle_id) {
            do {
                handle_id = gAudioHandle_InitPool_State;
                gAudioHandle_InitPool_State = handle_id + 1U;
            } while (handle_id == 0xFFFFFFFFU);
        }
        prev_node = cur;
        cur = cur->next;
    }

    free_node = Audio_GetFreeHandlesHead();
    if (free_node != NULL) {
        AudioHandleNode *next_free = free_node->next;

        Audio_SetFreeHandlesHead(next_free);
        if (next_free != NULL) {
            next_free->prev = NULL;
        }
        if (prev_node != NULL) {
            prev_node->next = free_node;
            free_node->prev = prev_node;
        } else {
            Audio_SetActiveHandlesHead(free_node);
            free_node->prev = NULL;
        }
        free_node->next = cur;
        if (cur != NULL) {
            cur->prev = free_node;
        }
        free_node->handle_id = handle_id;
        free_node->voice_idx = v->voice_handle_id;
        v->handle_node = free_node;
        return handle_id;
    }

    return 0xFFFFFFFFU;
}

s32 AudioHandle_ResolveVoiceIndex(u32 handle) {
    if (handle != 0xFFFFFFFFU) {
        AudioHandleNode *cur = Audio_GetActiveHandlesHead();

        while (cur != NULL) {
            if (cur->handle_id == handle) {
                return cur->voice_idx;
            }
            if (handle < cur->handle_id) {
                break;
            }
            cur = cur->next;
        }
    }
    return -1;
}
