/* Modular unit audio/audio_seq_core: AudioSeq_SetGroupTempo, AudioSeq_GetVoiceTempoScale, AudioSeq_StartPlayer and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

static void AudioSeq_BindChannelProgram(AudioSeqPlayer *player, u8 channel, u8 program);
static s32 AudioSeq_FindPlayerSlot(s32 seq_id);
static AudioCueNode *AudioSeq_PopFreeCueNode(AudioSeqPlayer *player);
static void AudioSeq_ReleasePlayerCueList(AudioCueNode **list_head, s32 stop_voices);

static s32 AudioSeq_FindPlayerSlot(s32 seq_id) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    u32 target_id = (u32)seq_id & 0x7FFFFFFFU;
    u32 idx;

    for (idx = 0; idx < AUDIO_MAX_SEQ_PLAYERS; idx++) {
        if ((players[idx].free_flag == 0U) && ((u32)players[idx].seq_id == target_id)) {
            return (s32)(idx | ((u32)seq_id & 0x80000000U));
        }
    }
    return -1;
}

static AudioCueNode *AudioSeq_PopFreeCueNode(AudioSeqPlayer *player) {
    AudioCueNode *node = Audio_GetCueFreeList();

    if (node != NULL) {
        AudioCueNode *next_free = node->next;

        Audio_SetCueFreeList(next_free);
        if (next_free != NULL) {
            next_free->prev = NULL;
        }
        node->prev = NULL;
        node->next = player->active_notes_head;
        if (player->active_notes_head != NULL) {
            player->active_notes_head->prev = node;
        }
        player->active_notes_head = node;
    }
    return node;
}

void AudioSeq_UnlinkCueNodeToFree(AudioCueNode **list_head, AudioCueNode *node) {
    AudioCueNode *free_head;

    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        *list_head = node->next;
    }
    free_head = Audio_GetCueFreeList();
    node->next = free_head;
    if (free_head != NULL) {
        free_head->prev = node;
    }
    node->prev = NULL;
    Audio_SetCueFreeList(node);
}

static void AudioSeq_ReleasePlayerCueList(AudioCueNode **list_head, s32 stop_voices) {
    AudioCueNode *tail;
    AudioCueNode *free_head;

    if (stop_voices) {
        AudioCueNode *cur = *list_head;

        while (cur != NULL) {
            AudioVoice_StopByHandleImmediate((u32)cur->voice_handle);
            cur = cur->next;
        }
    }
    tail = *list_head;
    if (tail != NULL) {
        while (tail->next != NULL) {
            tail = tail->next;
        }
        free_head = Audio_GetCueFreeList();
        if (free_head != NULL) {
            tail->next = free_head;
            free_head->prev = tail;
        }
        Audio_SetCueFreeList(*list_head);
        *list_head = NULL;
    }
}

static void AudioSeq_BindChannelProgram(AudioSeqPlayer *player, u8 channel, u8 program) {
    if (channel != 9U) {
        u8 mapped = player->instr_remap[program];

        if (mapped != 0xFFU) {
            AudioInstrumentEntry *entry = &player->instrument_bank[mapped];

            player->channel_program_packed[channel] =
                (s32)(((u32)entry->sfx_or_sample_id << 16) | ((u32)entry->default_vel << 8) | (u32)entry->note_flags);
        }
    } else {
        u8 mapped = player->drum_remap[program];

        if (mapped != 0xFFU) {
            AudioInstrumentEntry *entry = &player->drum_bank[mapped];

            player->channel_program_packed[9] =
                (s32)(((u32)entry->sfx_or_sample_id << 16) | ((u32)entry->default_vel << 8) | (u32)entry->note_flags);
        }
    }
}

void AudioSeq_SetGroupTempo(s32 bpm, s32 group_idx) {
    s32 *tempos = Audio_GetGroupTempoTable();
    s32 idx = group_idx & 0xFF;

    if (idx == 0xFF) {
        idx = 8;
    }
    tempos[idx] = ((bpm * 0x18) << 9) / 240;
}

s32 AudioSeq_GetVoiceTempoScale(void *voice) {
    AudioVoiceState *v = voice;
    s32 *tempos = Audio_GetGroupTempoTable();

    if (v->midi_group != AUDIO_GROUP_DEFAULT) {
        return tempos[v->midi_group];
    }
    return tempos[8];
}

s32 AudioSeq_StartPlayer(void *seq_header, void *track_data, void *cue_table, void *bank_ptr, void *callback) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    u8 *track_vols = Audio_GetTrackVolumeTable();
    AudioSeqDataHeader *seq_hdr = bank_ptr;
    AudioSeqStartConfig *cfg = callback;
    AudioSongCueChannel *cue_channels = NULL;
    u32 slot = 0U;
    s32 i;
    s32 new_id;

    if (cue_table != NULL) {
        AudioSongCueEntry *song_entry = cue_table;

        cue_channels = song_entry->channels;
    }

    while ((slot < AUDIO_MAX_SEQ_PLAYERS) && (players[slot].free_flag == 0U)) {
        slot++;
    }
    if (slot == AUDIO_MAX_SEQ_PLAYERS) {
        return -1;
    }

    {
        AudioSeqPlayer *p = &players[slot];
        AudioInstrumentEntry *scan;
        s32 *track_offsets;

        p->instrument_bank = seq_header;
        p->pending_active = 0;
        p->drum_bank = track_data;
        p->seq_data = seq_hdr;

        for (i = 0; i < 128; i++) {
            p->instr_remap[i] = 0xFFU;
        }
        scan = p->instrument_bank;
        for (i = 0; scan->bank_slot != 0xFFU; i++) {
            p->instr_remap[scan->bank_slot] = (u8)i;
            scan++;
        }

        for (i = 0; i < 128; i++) {
            p->drum_remap[i] = 0xFFU;
        }
        scan = p->drum_bank;
        for (i = 0; scan->bank_slot != 0xFFU; i++) {
            p->drum_remap[scan->bank_slot] = (u8)i;
            scan++;
        }

        p->bus_idx = (u8)(slot + AUDIO_SEQ_BUS_BASE);
        for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
            p->track_bus_map[i] = p->bus_idx;
        }

        if (cfg == NULL) {
            p->track_mask_lo = -1;
            p->track_mask_hi = -1;
            p->tempo_scale = 0x100U;
        } else {
            if ((cfg->flags & 1U) != 0U) {
                p->track_mask_lo = cfg->track_mask_lo;
                p->track_mask_hi = cfg->track_mask_hi;
            } else {
                p->track_mask_lo = -1;
                p->track_mask_hi = -1;
            }
            if ((cfg->flags & 2U) != 0U) {
                p->tempo_scale = cfg->tempo_scale;
            } else {
                p->tempo_scale = 0x100U;
            }
            if ((cfg->flags & 8U) != 0U) {
                for (i = 0; i < (s32)cfg->bus_remap_count; i++) {
                    AudioTrackBusRemap *remap = &cfg->bus_remaps[i];

                    p->track_bus_map[remap->track_idx] = remap->bus_idx;
                    AudioBus_SetState(remap->bus_idx, AUDIO_BUS_STATE_PLAYING_A);
                }
            }
            if ((cfg->flags & 4U) != 0U) {
                AudioBus_StartVolumeFade(cfg->fade_target_vol, cfg->fade_duration_ms, p->bus_idx, 0U, 0U);
                for (i = 0; i < cfg->extra_fade_bus_count; i++) {
                    AudioBus_StartVolumeFade(cfg->fade_target_vol, cfg->fade_duration_ms, cfg->extra_fade_buses[i], 0U, 0U);
                }
            }
        }

        p->tempo_bpm = seq_hdr->initial_tempo;
        AudioSeq_SetGroupTempo(p->tempo_bpm, (s32)(slot & 0xFFU));
        if (seq_hdr->tempo_table_off != 0) {
            AudioTempoEvent *tempo_tbl = (AudioTempoEvent *)Audio_ByteOffset(seq_hdr, seq_hdr->tempo_table_off);

            p->tempo_start = tempo_tbl;
            p->tempo_cur = tempo_tbl;
            p->tempo_frac = 0;
            p->tempo_tick = 0;
        } else {
            p->tempo_start = NULL;
        }

        p->no_loop = 0U;
        track_offsets = Audio_S32Offset(seq_hdr, seq_hdr->track_offsets_off);
        for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
            track_vols[i] = 0x7FU;
            p->tracks[i].frac_ticks = 0U;
            p->tracks[i].cur_tick = 0;
            p->layers[i].note_ptr = NULL;
            p->layers[i].pitch_bend_ptr = NULL;
            p->layers[i].mod_wheel_ptr = NULL;
            if (track_offsets[i] != 0) {
                void *cue_ptr = Audio_ByteOffset(seq_hdr, track_offsets[i]);

                p->tracks[i].cue_start = cue_ptr;
                p->tracks[i].cue_cur = cue_ptr;
            } else {
                p->tracks[i].cue_start = NULL;
                p->tracks[i].cue_cur = NULL;
            }
        }

        p->active_notes_head = NULL;
        p->releasing_notes_head = NULL;
        for (i = 0; i < AUDIO_MAX_MIDI_CHANNELS; i++) {
            AudioMidi_ResetChannelControllers(i, (s32)(slot & 0xFFU));
            p->channel_program_packed[i] = -1;
        }

        for (i = 0; i < 128; i++) {
            u8 mapped = p->instr_remap[i];

            if (mapped != 0xFFU) {
                AudioInstrumentEntry *entry = &p->instrument_bank[mapped];

                if (entry->program_slot != 0xFFU) {
                    p->channel_program_packed[entry->program_slot] =
                        (s32)(((u32)entry->sfx_or_sample_id << 16) | ((u32)entry->default_vel << 8) | (u32)entry->note_flags);
                }
            }
        }
        for (i = 0; i < 128; i++) {
            u8 mapped = p->drum_remap[i];

            if (mapped != 0xFFU) {
                AudioInstrumentEntry *entry = &p->drum_bank[mapped];

                if (entry->program_slot != 0xFFU) {
                    p->channel_program_packed[entry->program_slot] =
                        (s32)(((u32)entry->sfx_or_sample_id << 16) | ((u32)entry->default_vel << 8) | (u32)entry->note_flags);
                }
            }
        }

        if (cue_channels != NULL) {
            for (i = 0; i < AUDIO_MAX_MIDI_CHANNELS; i++) {
                AudioSongCueChannel *ch_cfg = &cue_channels[i];
                u8 prog = ch_cfg->program_idx;

                if (prog != 0xFFU) {
                    AudioSeq_BindChannelProgram(p, (u8)i, prog);
                }
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_VOLUME, i, (s32)(slot & 0xFFU), (s32)ch_cfg->volume);
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PAN, i, (s32)(slot & 0xFFU), (s32)ch_cfg->pan);
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_REVERB, i, (s32)(slot & 0xFFU), (s32)ch_cfg->reverb);
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_CHORUS, i, (s32)(slot & 0xFFU), (s32)ch_cfg->chorus);
            }
        }

        p->loop_count = 0U;
        if ((cfg == NULL) || ((cfg->flags & 0x10U) == 0U)) {
            p->playing = 1U;
        }

        do {
            u32 check_idx;

            new_id = gAudioSeq_StartPlayer_State;
            gAudioSeq_StartPlayer_State = (new_id + 1) & 0x7FFFFFFF;
            for (check_idx = 0U; check_idx < AUDIO_MAX_SEQ_PLAYERS; check_idx++) {
                if ((players[check_idx].free_flag == 0U) && (players[check_idx].seq_id == new_id)) {
                    new_id = -1;
                    break;
                }
            }
        } while (new_id == -1);

        p->seq_id = new_id;
        p->free_flag = 0U;
        return new_id;
    }
}

s32 AudioSeq_UpdateCueLayers(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    s32 any_active = 0;
    s32 layer_idx;

    for (layer_idx = 0; layer_idx < AUDIO_MAX_TRACKS; layer_idx++) {
        AudioSeqLayerState *layer = &player->layers[layer_idx];

        while (layer->note_ptr != NULL) {
            AudioLayerNoteCmd *cmd = layer->note_ptr;
            u32 next_tick = (u32)cmd->delta_tick + layer->last_note_tick;

            any_active = 1;
            if ((u32)(layer->cur_tick + player->half_tick_step) < next_tick) {
                break;
            }

            layer->last_note_tick = next_tick;
            {
                u8 note_byte = cmd->note_or_cmd;
                u8 vel_byte = cmd->vel_or_val;
                u8 ch = layer->channel;

                if ((note_byte == 0xFFU) && (vel_byte == 0xFFU)) {
                    layer->note_ptr = NULL;
                } else {
                    s32 cmd_bytes = 4;
                    u32 is_cmd = ((u32)note_byte >> 7) & 1U;

                    if ((is_cmd != 0U) && (vel_byte == 0U)) {
                        AudioSeq_BindChannelProgram(player, ch, note_byte & 0x7FU);
                    } else if ((is_cmd != 0U) && (vel_byte == 1U)) {
                        AudioMidi_SetController7Bit(0x82, (s32)ch, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], note_byte & 0x7F);
                    } else if (((note_byte & 0x80U) != 0U) && ((vel_byte & 0x80U) != 0U)) {
                        u8 cc = vel_byte & 0x7FU;

                        if (cc == 0x68U) {
                            if (player->pending_active != 0) {
                                AudioSeq_TickSinglePlayer(&player->pending_req, player->pending_handle_out, 1);
                                Audio_GetActiveSeqPlayer()->pending_active = 0;
                            }
                        } else {
                            AudioMidi_SetController7Bit((s32)cc, (s32)ch, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], note_byte & 0x7F);
                        }
                    } else if ((note_byte != 0U) || (vel_byte != 0U)) {
                        u8 track = layer->track_idx;
                        s32 word_idx = (s32)track >> 5;
                        s32 mask = (word_idx == 0) ? player->track_mask_lo : player->track_mask_hi;

                        cmd_bytes = 6;
                        if ((mask & (1 << (track & 0x1FU))) != 0) {
                            s32 packed_sfx = player->channel_program_packed[ch];

                            if (packed_sfx != -1) {
                                s32 note_clamped = (s32)note_byte + (s32)layer->transpose;
                                s32 vel_clamped = (s32)vel_byte + (s32)layer->vel_offset;
                                AudioCueNode *node;

                                if (note_clamped < 0) {
                                    note_clamped = 0;
                                } else if (note_clamped >= 0x80) {
                                    note_clamped = 0x7F;
                                }
                                if (vel_clamped < 0) {
                                    vel_clamped = 0;
                                } else if (vel_clamped >= 0x80) {
                                    vel_clamped = 0x7F;
                                }
                                node = AudioSeq_PopFreeCueNode(player);
                                if (node != NULL) {
                                    s16 transpose_arg = (gAudioSeq_TickAllPlayers_Buffer[0] != 0U) ? -1 : 0;
                                    s32 handle = AudioVoice_StartSfx(
                                        (u32)packed_sfx, note_clamped, (u8)(vel_clamped & 0xFF), 0x40,
                                        ch, gAudioSeq_UpdateCueLayers_Buffer[0], 0U, (u16)track,
                                        player->track_bus_map[track], transpose_arg);

                                    if (handle != -1) {
                                        node->voice_handle = handle;
                                        node->end_tick = next_tick + (u32)cmd->duration;
                                        node->frac_ticks = layer->frac_ticks;
                                        node->cur_tick = layer->cur_tick;
                                    } else {
                                        AudioSeq_UnlinkCueNodeToFree(&player->active_notes_head, node);
                                    }
                                }
                            }
                        }
                    }

                    if (layer->note_ptr != NULL) {
                        layer->note_ptr = (AudioLayerNoteCmd *)Audio_ByteOffset(layer->note_ptr, cmd_bytes);
                    }
                }
            }
        }
    }
    return any_active;
}

void AudioSeq_ClearCueTargets(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    s32 i;

    for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
        AudioSeqLayerState *layer = &player->layers[i];

        if ((layer->note_ptr != NULL) || (layer->pitch_bend_ptr != NULL) || (layer->mod_wheel_ptr != NULL)) {
            s32 frac = layer->frac_ticks + player->tick_frac;

            layer->frac_ticks = frac & 0xFFFF;
            layer->cur_tick += (frac >> 16) + player->tick_step;
        }
    }
}

s32 AudioSeq_StopAmbientVoices(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    AudioCueNode *cur = player->active_notes_head;

    if (cur == NULL) {
        return 0;
    }
    while (cur != NULL) {
        AudioCueNode *next = cur->next;

        if ((u32)(cur->cur_tick + player->half_tick_step) >= cur->end_tick) {
            AudioCueNode *rel_head;

            AudioVoice_StopByHandle((u32)cur->voice_handle);
            if (cur->next != NULL) {
                cur->next->prev = cur->prev;
            }
            if (cur->prev != NULL) {
                cur->prev->next = cur->next;
            } else {
                player->active_notes_head = cur->next;
            }
            rel_head = player->releasing_notes_head;
            cur->next = rel_head;
            if (rel_head != NULL) {
                rel_head->prev = cur;
            }
            cur->prev = NULL;
            player->releasing_notes_head = cur;
        } else {
            s32 frac = cur->frac_ticks + player->tick_frac;

            cur->frac_ticks = frac & 0xFFFF;
            cur->cur_tick += (frac >> 16) + player->tick_step;
        }
        cur = next;
    }
    return 1;
}

void AudioSeq_ApplyCueGroupALayers(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    s32 i;

    for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
        AudioSeqLayerState *layer = &player->layers[i];

        while (layer->pitch_bend_ptr != NULL) {
            u8 *p = layer->pitch_bend_ptr;
            u8 b0 = p[0];
            u8 b1 = p[1];
            s32 delta;
            s32 advance;
            u32 target_tick;

            if ((b0 == 0x80U) && (b1 == 0U)) {
                layer->pitch_bend_ptr = NULL;
                break;
            }
            if ((b0 & 0x80U) != 0U) {
                delta = (s32)(((u32)(b0 & 0x7FU) << 8) | (u32)b1);
                advance = 2;
            } else {
                delta = (s32)b0;
                advance = 1;
            }
            target_tick = (u32)delta + layer->pitch_bend_tick;
            if ((u32)(layer->cur_tick + player->half_tick_step) < target_tick) {
                break;
            }
            p += advance;
            layer->pitch_bend_tick = target_tick;
            {
                u8 v0 = p[0];
                s32 val_delta;

                if ((v0 & 0x80U) != 0U) {
                    u32 raw = (((u32)(v0 & 0x7FU) << 8) | (u32)p[1]);

                    val_delta = (s32)(raw << 17) >> 17;
                    p += 2;
                } else {
                    val_delta = (s32)(v0 << 25) >> 25;
                    p += 1;
                }
                layer->pitch_bend_ptr = p;
                layer->pitch_bend_val = (u16)((s32)layer->pitch_bend_val + val_delta);
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_BEND, (s32)layer->channel, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], (s32)((layer->pitch_bend_val >> 7) & 0xFFU));
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_PITCH_BEND_FINE, (s32)layer->channel, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], (s32)(layer->pitch_bend_val & 0x7FU));
            }
        }
    }
}

void AudioSeq_ApplyCueGroupBLayers(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    s32 i;

    for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
        AudioSeqLayerState *layer = &player->layers[i];

        while (layer->mod_wheel_ptr != NULL) {
            u8 *p = layer->mod_wheel_ptr;
            u8 b0 = p[0];
            u8 b1 = p[1];
            s32 delta;
            s32 advance;
            u32 target_tick;

            if ((b0 == 0x80U) && (b1 == 0U)) {
                layer->mod_wheel_ptr = NULL;
                break;
            }
            if ((b0 & 0x80U) != 0U) {
                delta = (s32)(((u32)(b0 & 0x7FU) << 8) | (u32)b1);
                advance = 2;
            } else {
                delta = (s32)b0;
                advance = 1;
            }
            target_tick = layer->mod_wheel_tick + (u32)delta;
            if ((u32)(layer->cur_tick + player->half_tick_step) < target_tick) {
                break;
            }
            p += advance;
            layer->mod_wheel_tick = target_tick;
            {
                u8 v0 = p[0];
                s32 val_delta;

                if ((v0 & 0x80U) != 0U) {
                    u32 raw = (((u32)(v0 & 0x7FU) << 8) | (u32)p[1]);

                    val_delta = (s32)(raw << 17) >> 17;
                    p += 2;
                } else {
                    val_delta = (s32)(s8)v0;
                    p += 1;
                }
                layer->mod_wheel_ptr = p;
                layer->mod_wheel_val = (u16)((s32)layer->mod_wheel_val + val_delta);
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_MOD_WHEEL, (s32)layer->channel, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], (s32)((layer->mod_wheel_val >> 7) & 0xFFU));
                AudioMidi_SetController7Bit(AUDIO_MIDI_CC_MOD_WHEEL_FINE, (s32)layer->channel, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], (s32)(layer->mod_wheel_val & 0x7FU));
            }
        }
    }
}

s32 AudioSeq_TickCueScheduler(void) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    s32 can_reload_tempo = 1;
    s32 any_active = 0;
    s32 track_idx;

    for (track_idx = 0; track_idx < AUDIO_MAX_TRACKS; track_idx++) {
        AudioSeqTrackCueState *track = &player->tracks[track_idx];

        if (track->cue_cur != NULL) {
            any_active = 1;
            while ((track->cue_cur != NULL) && ((u32)(track->cur_tick + player->half_tick_step) >= track->cue_cur->tick)) {
                AudioCueEvent *cue = track->cue_cur;
                u16 layer_id = cue->layer_id;

                if (layer_id == 0xFFFFU) {
                    track->cue_cur = NULL;
                } else if (layer_id == 0xFFFEU) {
                    if (player->no_loop != 0U) {
                        track->cue_cur = NULL;
                    } else {
                        u16 loop_idx = (u16)(((u16)(u8)cue->transpose << 8) | (u8)cue->vel_offset);

                        track->cue_cur = (AudioCueEvent *)Audio_ByteOffset(track->cue_start, (s32)loop_idx * 12);
                        track->frac_ticks = 0U;
                        track->cur_tick = player->seq_data->loop_start_tick;
                        if (can_reload_tempo) {
                            can_reload_tempo = 0;
                            AudioSeq_LoadCueTimeline(player->seq_data->loop_start_tick);
                            player->loop_count += 1U;
                        }
                    }
                } else {
                    AudioSeqDataHeader *seq_hdr = player->seq_data;
                    s32 *layer_offsets = Audio_S32Offset(seq_hdr, seq_hdr->layer_table_off);
                    AudioLayerHeader *lhdr = (AudioLayerHeader *)Audio_ByteOffset(seq_hdr, layer_offsets[layer_id]);
                    AudioSeqLayerState *layer = &player->layers[track_idx];
                    u8 *chan_map = Audio_ByteOffset(seq_hdr, seq_hdr->channel_map_off);
                    u8 ch;

                    layer->cur_tick = 0;
                    layer->frac_ticks = 0;
                    layer->last_note_tick = 0U;
                    layer->note_ptr = (AudioLayerNoteCmd *)(lhdr + 1);
                    layer->pitch_bend_ptr = (lhdr->pitch_bend_off != 0) ? Audio_ByteOffset(seq_hdr, lhdr->pitch_bend_off) : NULL;
                    layer->pitch_bend_tick = 0U;
                    layer->pitch_bend_val = 0x2000U;
                    layer->mod_wheel_ptr = (lhdr->mod_wheel_off != 0) ? Audio_ByteOffset(seq_hdr, lhdr->mod_wheel_off) : NULL;
                    layer->mod_wheel_tick = 0U;
                    layer->mod_wheel_val = 0U;
                    ch = chan_map[track_idx];
                    layer->channel = ch;
                    layer->vel_offset = cue->vel_offset;
                    layer->transpose = cue->transpose;
                    layer->track_idx = (u8)track_idx;
                    if (cue->program_idx != 0xFFU) {
                        AudioSeq_BindChannelProgram(player, ch, cue->program_idx);
                    }
                    if (cue->volume != 0xFFU) {
                        AudioMidi_SetController7Bit(AUDIO_MIDI_CC_VOLUME, (s32)layer->channel, (s32)gAudioSeq_UpdateCueLayers_Buffer[0], (s32)cue->volume);
                    }
                    track->cue_cur = cue + 1;
                }
            }
            if (track->cue_cur != NULL) {
                u32 frac = track->frac_ticks + (u32)player->tick_frac;

                track->frac_ticks = frac & 0xFFFFU;
                track->cur_tick += (s32)(frac >> 16) + player->tick_step;
            }
        }
    }
    return any_active;
}

void AudioSeq_LoadCueTimeline(s32 start_tick) {
    AudioSeqPlayer *player = Audio_GetActiveSeqPlayer();
    AudioTempoEvent *start = player->tempo_start;

    if (start != NULL) {
        u32 scaled_step;
        u32 step_int;

        player->tempo_cur = start;
        player->tempo_tick = start_tick;
        player->tempo_frac = 0;
        while ((player->tempo_cur->tick != 0xFFFFFFFFU) && ((u32)(player->tempo_tick + player->half_tick_step) >= player->tempo_cur->tick)) {
            player->tempo_bpm = player->tempo_cur->tempo_bpm;
            AudioSeq_SetGroupTempo(player->tempo_bpm, (s32)gAudioSeq_UpdateCueLayers_Buffer[0]);
            player->tempo_cur++;
        }
        scaled_step = (((u32)((player->tempo_bpm * 0xC00) / 60) * (u32)((gAudioEngine_StepFrame_Ptr << 16) / gAudioEngine_StepFrame_State)) >> 3) * (u32)player->tempo_scale;
        step_int = scaled_step >> 24;
        player->tick_step = (s32)step_int;
        player->tick_frac = (s32)((scaled_step >> 8) & 0xFFFFU);
        player->half_tick_step = (s32)step_int >> 1;
    }
}

u32 AudioSeq_GetTrackCount(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 slot = AudioSeq_FindPlayerSlot(seq_id);

        if (slot >= 0) {
            return Audio_GetSeqPlayers()[slot].loop_count;
        }
    }
    return 0U;
}

s32 AudioSeq_IsPlayerActive(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        return AudioSeq_FindPlayerSlot(seq_id) != -1;
    }
    return 0;
}

void AudioSeq_StopPlayer(s32 seq_id) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            AudioSeqPlayer *p = &players[slot];

            if ((p->playing != 0U) && (p->free_flag == 0U)) {
                p->playing = 0U;
                AudioSeq_ReleasePlayerCueList(&p->active_notes_head, 1);
                AudioSeq_ReleasePlayerCueList(&p->releasing_notes_head, 1);
            }
        } else {
            AudioSeqPlayer *p = &players[slot & 0x7FFFFFFF];

            if ((p->playing != 0U) && (p->free_flag == 0U)) {
                p->pending_req.flags |= 8U;
            }
        }
    }
}

void AudioSeq_StopPlayerLocked(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_StopPlayer(seq_id);
        TwineEngineLock_Release();
    }
}

void AudioSeq_ReleaseAndStopPlayer(s32 seq_id) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            AudioSeqPlayer *p = &players[slot];

            if ((p->playing != 0U) && (p->free_flag == 0U)) {
                p->playing = 0U;
                AudioSeq_ReleasePlayerCueList(&p->active_notes_head, 1);
                AudioSeq_ReleasePlayerCueList(&p->releasing_notes_head, 1);
            }
            p->free_flag = 1U;
        } else {
            AudioSeqPlayer *p = &players[slot & 0x7FFFFFFF];

            if ((p->playing != 0U) && (p->free_flag == 0U)) {
                p->pending_handle_out = NULL;
            }
        }
    }
}

void AudioSeq_ReleaseAndStopPlayerLocked(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_ReleaseAndStopPlayer(seq_id);
        TwineEngineLock_Release();
    }
}

void AudioSeq_StopAllPlayers(void) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    u32 idx;

    for (idx = 0U; idx < AUDIO_MAX_SEQ_PLAYERS; idx++) {
        AudioSeq_ReleaseAndStopPlayer(players[idx].seq_id);
    }
}

s32 AudioSeq_SetPauseState(s32 seq_id, s32 paused) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 slot = AudioSeq_FindPlayerSlot(seq_id);

        if (slot >= 0) {
            Audio_GetSeqPlayers()[slot].no_loop = ((paused & 0xFF) == 0) ? 1U : 0U;
            return 1;
        }
    }
    return 0;
}

void AudioSeq_SetMasterVolume(s32 seq_id, s16 volume) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            players[slot].tempo_scale = (u16)volume;
        } else {
            AudioSeqPlayer *p = &players[slot & 0x7FFFFFFF];

            p->pending_req.next_master_vol = (u16)volume;
            p->pending_req.flags |= 0x20U;
        }
    }
}

void AudioSeq_SetMasterVolumeLocked(s32 seq_id, s16 volume) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_SetMasterVolume(seq_id, volume);
        TwineEngineLock_Release();
    }
}

void AudioSeq_MutePlayer(s32 seq_id) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            players[slot].playing = 1U;
        } else {
            players[slot & 0x7FFFFFFF].pending_req.flags &= ~8U;
        }
    }
}

void AudioSeq_MutePlayerLocked(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_MutePlayer(seq_id);
        TwineEngineLock_Release();
    }
}

void AudioSeq_SetTempoScale(s32 seq_id, s32 tempo_scale, s32 ramp_ticks) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            players[slot].track_mask_lo = tempo_scale;
            players[slot].track_mask_hi = ramp_ticks;
        } else {
            AudioSeqPlayer *p = &players[slot & 0x7FFFFFFF];

            p->pending_req.next_tempo_scale = tempo_scale;
            p->pending_req.next_tempo_ramp = ramp_ticks;
            p->pending_req.flags |= 0x10U;
        }
    }
}

void AudioSeq_SetTempoScaleLocked(s32 seq_id, s32 tempo_scale, s32 ramp_ticks) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_SetTempoScale(seq_id, tempo_scale, ramp_ticks);
        TwineEngineLock_Release();
    }
}

void AudioSeq_SetTrackChannelParam(s8 param_type, s32 value, s32 seq_id, s32 track_idx) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    s32 slot = AudioSeq_FindPlayerSlot(seq_id);

    if (slot != -1) {
        if (slot >= 0) {
            AudioSeqPlayer *p = &players[slot];
            s32 i;

            AudioBus_StartVolumeFade((u8)param_type, (u16)(value & 0xFFFF), p->bus_idx, (u8)(track_idx & 0xFF), (u8)seq_id);
            for (i = 0; i < AUDIO_MAX_TRACKS; i++) {
                u8 tbus = p->track_bus_map[i];

                if (tbus != p->bus_idx) {
                    AudioBus_StartVolumeFade((u8)param_type, (u16)(value & 0xFFFF), tbus, 0U, 0U);
                }
            }
        } else {
            AudioSeqPlayer *p = &players[slot & 0x7FFFFFFF];

            switch ((AudioSeqPendingAction)(track_idx & 0xF)) {
                case AUDIO_SEQ_PENDING_SET_PARAM:
                    p->pending_req.next_param = (u8)param_type;
                    break;
                case AUDIO_SEQ_PENDING_CLEAR_HANDLE:
                    p->pending_handle_out = NULL;
                    break;
                case AUDIO_SEQ_PENDING_STOP_AND_PARAM:
                    p->pending_req.next_param = (u8)param_type;
                    p->pending_req.flags |= 8U;
                    break;
                case AUDIO_SEQ_PENDING_FLAG80_AND_PARAM:
                    p->pending_req.next_param = (u8)param_type;
                    p->pending_req.flags |= 0x80U;
                    break;
                default:
                    break;
            }
        }
    }
}

void AudioSeq_SetTrackChannelParamLocked(s32 param_type, s32 value, s32 seq_id, s32 track_idx) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_SetTrackChannelParam((s8)(param_type & 0xFF), value & 0xFFFF, seq_id, track_idx & 0xFF);
        TwineEngineLock_Release();
    }
}

u32 AudioSeq_GetPlayerChannelMask(s32 seq_id) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 slot = AudioSeq_FindPlayerSlot(seq_id);

        if (slot != -1) {
            return Audio_GetSeqPlayers()[slot].bus_idx;
        }
    }
    return 0U;
}

void AudioSeq_SetBusStateById(s32 seq_id, s32 bus_idx, s8 state) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        s32 slot = AudioSeq_FindPlayerSlot(seq_id);

        if (slot != -1) {
            Audio_GetSeqPlayers()[slot].track_bus_map[bus_idx & 0xFF] = (u8)state;
            AudioBus_SetState((u8)state, AUDIO_BUS_STATE_PAUSED_A);
        }
    }
}

void AudioSeq_TickSinglePlayer(void *player, s32 *delta_ticks, s32 flags) {
    AudioSeqPlayer *players = Audio_GetSeqPlayers();
    AudioPendingSeqRequest *req = player;
    s32 slot = AudioSeq_FindPlayerSlot(req->seq_id);

    if (slot != -1) {
        if ((req->flags & 4U) != 0U) {
            AudioSeqPlayer *p = &players[slot];

            p->pending_req = *req;
            p->pending_active = 1;
            p->pending_handle_out = delta_ticks;
            p->pending_req.flags &= ~4U;
            *delta_ticks = (s32)((u32)req->seq_id | 0x80000000U);
            return;
        }

        {
            s32 action = ((req->flags & 1U) != 0U) ? AUDIO_SEQ_PENDING_STOP_AND_PARAM :
                         (((req->flags & 0x40U) != 0U) ? AUDIO_SEQ_PENDING_FLAG80_AND_PARAM : AUDIO_SEQ_PENDING_CLEAR_HANDLE);

            if ((flags & 0xFF) != 0) {
                AudioSeq_SetTrackChannelParam(0, (s32)req->fade_out_ms, req->seq_id, action);
            } else {
                AudioSeq_SetTrackChannelParamLocked(0, (s32)req->fade_out_ms, req->seq_id, action);
            }
        }

        if (delta_ticks != NULL) {
            if ((req->flags & 2U) != 0U) {
                s32 next_slot = AudioSeq_FindPlayerSlot(req->next_seq_id);

                if (next_slot == -1) {
                    *delta_ticks = next_slot;
                    return;
                }
                if ((flags & 0xFF) != 0) {
                    AudioSeq_MutePlayer(req->next_seq_id);
                    AudioSeq_SetTrackChannelParam((s8)req->next_param, (s32)req->fade_in_ms, req->next_seq_id, AUDIO_SEQ_PENDING_SET_PARAM);
                    if ((req->flags & 0x10U) != 0U) {
                        AudioSeq_SetTempoScale(req->next_seq_id, req->next_tempo_scale, req->next_tempo_ramp);
                    }
                    if ((req->flags & 0x20U) != 0U) {
                        AudioSeq_SetMasterVolume(req->next_seq_id, (s16)req->next_master_vol);
                    }
                } else {
                    AudioSeq_MutePlayerLocked(req->next_seq_id);
                    AudioSeq_SetTrackChannelParamLocked((s32)req->next_param, (s32)req->fade_in_ms, req->next_seq_id, AUDIO_SEQ_PENDING_SET_PARAM);
                    if ((req->flags & 0x10U) != 0U) {
                        AudioSeq_SetTempoScaleLocked(req->next_seq_id, req->next_tempo_scale, req->next_tempo_ramp);
                    }
                    if ((req->flags & 0x20U) != 0U) {
                        AudioSeq_SetMasterVolumeLocked(req->next_seq_id, (s16)req->next_master_vol);
                    }
                }
                *delta_ticks = req->next_seq_id;
                return;
            }

            {
                AudioSeqStartConfig cfg;
                s32 new_handle;

                cfg.flags = ((req->flags & 8U) != 0U) ? 0x14U : 4U;
                if ((req->flags & 0x20U) != 0U) {
                    cfg.flags |= 2U;
                    cfg.tempo_scale = req->next_master_vol;
                }
                if ((req->flags & 0x10U) != 0U) {
                    cfg.flags |= 1U;
                    cfg.track_mask_lo = req->next_tempo_scale;
                    cfg.track_mask_hi = req->next_tempo_ramp;
                }
                cfg.fade_duration_ms = req->fade_in_ms;
                cfg.fade_target_vol = req->next_param;
                cfg.extra_fade_bus_count = 0;

                if ((flags & 0xFF) != 0) {
                    new_handle = AudioBank_StartMusicWithConfig(req->next_bank_id, req->next_song_id, req->next_flags, &cfg, 1U);
                    *delta_ticks = new_handle;
                    if ((new_handle != -1) && ((req->flags & 0x80U) != 0U)) {
                        AudioSeq_SetTempoScale(new_handle, 0, 0);
                    }
                } else {
                    new_handle = AudioBank_StartMusicTrackWithConfig(req->next_bank_id, req->next_song_id, req->next_flags, &cfg);
                    *delta_ticks = new_handle;
                    if ((new_handle != -1) && ((req->flags & 0x80U) != 0U)) {
                        AudioSeq_SetTempoScaleLocked(new_handle, 0, 0);
                    }
                }
            }
        }
    }
}

void AudioSeq_TickSinglePlayerLocked(void *player, s32 *delta_ticks) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_TickSinglePlayer(player, delta_ticks, 0);
        TwineEngineLock_Release();
    }
}

s32 AudioSeq_IsHandleInactive(u32 *handle_ptr) {
    u32 handle = *handle_ptr;

    if (handle == 0xFFFFFFFFU) {
        return 1;
    }
    return (s32)((handle >> 31) ^ 1U);
}
