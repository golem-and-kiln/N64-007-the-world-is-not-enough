/* Modular unit audio/audio_seq_ops: AudioSeq_TickAllPlayers, AudioSeq_ResetPlayerPool, AudioSeq_ScaleTicksByTempo. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioSeq_TickAllPlayers(void) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    u32 idx;

    if (gAudioEngine_StepFrame_Ptr != 0) {
        for (idx = 0U; idx < AUDIO_MAX_SEQ_PLAYERS; idx++) {
            AudioSeqPlayer *p = &players[idx];

            if (p->playing != 0U) {
                u32 scaled_step;
                u32 step_int;
                s32 sched_active;
                s32 layers_active;
                s32 ambient_active;
                AudioCueNode *rel_node;

                Audio_SetActiveSeqPlayer(p);
                gAudioSeq_TickAllPlayers_State = idx;
                gAudioSeq_TickAllPlayers_Buffer[0] = (u8)AudioBus_IsFading((s32)p->bus_idx);
                if (p->tempo_start != NULL) {
                    while ((p->tempo_cur->tick != 0xFFFFFFFFU) && ((u32)(p->tempo_tick + p->half_tick_step) >= p->tempo_cur->tick)) {
                        p->tempo_bpm = p->tempo_cur->tempo_bpm;
                        AudioSeq_SetGroupTempo(p->tempo_bpm, (s32)gAudioSeq_UpdateCueLayers_Buffer[0]);
                        p->tempo_cur++;
                    }
                }
                scaled_step = (((u32)((p->tempo_bpm * 0xC00) / 60) * (u32)((gAudioEngine_StepFrame_Ptr << 16) / gAudioEngine_StepFrame_State)) >> 3) * (u32)p->tempo_scale;
                step_int = scaled_step >> 24;
                p->tick_step = (s32)step_int;
                p->tick_frac = (s32)((scaled_step >> 8) & 0xFFFFU);
                p->half_tick_step = (s32)step_int >> 1;
                if (p->tempo_start != NULL) {
                    u32 tf = (u32)p->tempo_frac + (u32)p->tick_frac;

                    p->tempo_frac = (s32)(tf & 0xFFFFU);
                    p->tempo_tick += (s32)(tf >> 16) + p->tick_step;
                }
                sched_active = AudioSeq_TickCueScheduler();
                layers_active = AudioSeq_UpdateCueLayers();
                AudioSeq_ApplyCueGroupALayers();
                AudioSeq_ApplyCueGroupBLayers();
                AudioSeq_ClearCueTargets();
                rel_node = p->releasing_notes_head;
                ambient_active = AudioSeq_StopAmbientVoices();
                while (rel_node != NULL) {
                    AudioCueNode *next_rel = rel_node->next;

                    if (AudioApi_ValidateVoiceHandle(rel_node->voice_handle) == -1) {
                        AudioSeq_UnlinkCueNodeToFree(&p->releasing_notes_head, rel_node);
                    }
                    rel_node = next_rel;
                }
                if (((sched_active & 0xFF) == 0) && ((layers_active & 0xFF) == 0) && ((ambient_active & 0xFF) == 0)) {
                    p->playing = 0U;
                    p->free_flag = 1U;
                }
            }
        }
    }
}

void AudioSeq_ResetPlayerPool(void) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    AudioCueNode *pool = Audio_GetCuePoolBase();
    AudioCueNode *prev_node = NULL;
    s32 i;

    for (i = 0; i < AUDIO_MAX_SEQ_PLAYERS; i++) {
        players[i].playing = 0U;
        players[i].free_flag = 1U;
    }
    Audio_SetCueFreeList(pool);
    for (i = 0; i < AUDIO_MAX_CUE_NODES; i++) {
        pool[i].prev = prev_node;
        if (prev_node != NULL) {
            prev_node->next = &pool[i];
        }
        prev_node = &pool[i];
    }
    prev_node->next = NULL;
    gAudioSeq_StartPlayer_State = 0;
}

void AudioSeq_ScaleTicksByTempo(u32 *ticks_ptr, void *voice) {
    u32 tempo_scale = (u32)AudioSeq_GetVoiceTempoScale(voice);

    *ticks_ptr = (((*ticks_ptr << 16) / tempo_scale) * 0x3E8U) >> 5;
}
