/* Modular unit audio/audio_api: AudioApi_SetVoiceModulation, AudioApi_SetVoiceReverb, AudioApi_StopVoice and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

s32 AudioApi_SetVoiceModulation(s32 voice_handle, s32 modulation) {
    AudioVoice *voices = Audio_GetVoices();
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        s32 voice_id;

        TwineEngineLock_Acquire();
        voice_id = AudioHandle_ResolveVoiceIndex((u32)voice_handle);
        while (voice_id != -1) {
            u8 slot = (u8)voice_id;
            AudioVoice *v = &voices[slot];

            if (v->voice_handle_id == voice_id) {
                u8 bank = ((v->flags & 2U) != 0U) ? v->init_bank : v->midi_bank;

                AudioMidi_SetController7Bit(1, (s32)slot, (s32)bank, (modulation >> 7) & 0xFF);
                AudioMidi_SetController7Bit(0x21, (s32)slot, (s32)bank, modulation & 0x7F);
                voice_id = v->next_child_voice;
                status = 0;
            } else {
                break;
            }
        }
        TwineEngineLock_Release();
    }

    return status;
}

s32 AudioApi_SetVoiceReverb(s32 voice_handle, s32 reverb) {
    AudioVoice *voices = Audio_GetVoices();
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        s32 voice_id;

        TwineEngineLock_Acquire();
        voice_id = AudioHandle_ResolveVoiceIndex((u32)voice_handle);
        while (voice_id != -1) {
            u8 slot = (u8)voice_id;
            AudioVoice *v = &voices[slot];

            if (v->voice_handle_id == voice_id) {
                u8 bank = ((v->flags & 2U) != 0U) ? v->init_bank : v->midi_bank;

                AudioMidi_SetController7Bit(0x5B, (s32)slot, (s32)bank, reverb & 0xFF);
                voice_id = v->next_child_voice;
                status = 0;
            } else {
                break;
            }
        }
        TwineEngineLock_Release();
    }

    return status;
}

s32 AudioApi_StopVoice(s32 voice_handle) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_StopByHandle((u32)voice_handle);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoiceVolume(s32 voice_handle, s32 volume) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_SetVolume((u32)voice_handle, volume & 0xFF);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoicePitchBend(s32 voice_handle, s32 pitch_bend) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_SetPitchBend((u32)voice_handle, pitch_bend & 0xFFFF);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoiceSurroundPan(s32 voice_handle, s32 surround_pan) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_SetSurroundPan((u32)voice_handle, surround_pan & 0xFF);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoicePitchScale(s32 voice_handle, s32 pitch_scale) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_SetPitchScale((u32)voice_handle, pitch_scale & 0xFFFF);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoicePan(s32 voice_handle, s32 pan) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioVoice_SetPan((u32)voice_handle, pan & 0xFF);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_SetVoiceSustain(s32 voice_handle, s32 sustain) {
    AudioVoice *voices = Audio_GetVoices();
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        s32 voice_id;

        TwineEngineLock_Acquire();
        voice_id = AudioHandle_ResolveVoiceIndex((u32)voice_handle);
        while (voice_id != -1) {
            u8 slot = (u8)voice_id;
            AudioVoice *v = &voices[slot];

            if (v->voice_handle_id == voice_id) {
                u8 bank = ((v->flags & 2U) != 0U) ? v->init_bank : v->midi_bank;

                AudioMidi_SetController7Bit(0x40, (s32)slot, (s32)bank, sustain & 0xFF);
                voice_id = v->next_child_voice;
                status = 0;
            } else {
                break;
            }
        }
        TwineEngineLock_Release();
    }

    return status;
}

s32 AudioApi_PlaySfxId(s32 sfx_id, s32 channel, s32 group_id) {
    s32 status = -1;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        status = AudioSfx_PlayMappedId(sfx_id & 0xFFFF, (u8)channel, (u8)group_id);
        TwineEngineLock_Release();
    }
    return status;
}

s32 AudioApi_ValidateVoiceHandle(s32 voice_handle) {
    if (AudioHandle_ResolveVoiceIndex((u32)voice_handle) == -1) {
        return -1;
    }
    return voice_handle;
}

s32 AudioApi_GetGroupVolume(s32 group_idx) {
    return (s32)Audio_GetGroupVolumeTable()[group_idx & 0xF];
}

s32 AudioApi_SetGroupVolume(s32 group_idx, u16 volume) {
    s16 *vol_tbl = Audio_GetGroupVolumeTable();
    s16 prev_vol;

    TwineEngineLock_Acquire();
    prev_vol = vol_tbl[group_idx & 0xF];
    vol_tbl[group_idx & 0xF] = (s16)volume;
    TwineEngineLock_Release();
    return (s32)prev_vol;
}

void AudioApi_StopAllAudio(void) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        AudioSeq_StopAllPlayers();
        Audio3D_StopAllEmitters();
        AudioVoice_StopAllMatchingFlags(0);
        TwineEngineLock_Release();
    }
}

s32 AudioApi_PauseAllAudio(void) {
    s32 active_mask = 0;

    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        gAudioEngine_Init_Buffer_3[0] = 1U;
        if ((AudioChannel_AreAnyPaused() & 0xFF) != 0) {
            active_mask = 1;
        } else {
            s32 total = (s32)gAudioVoice_TriggerNote_Buffer[0];
            s32 i;

            for (i = 0; i < total; i++) {
                active_mask |= TwineChannelTable_IsActive(i);
            }
        }
        gAudioEngine_Init_Buffer_3[0] = 0U;
    }

    return (active_mask & 0xFF) == 0;
}

void AudioApi_SetSfxBusState(s32 sfx_id, s8 state) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        VoiceAudioMapEntry *entry;

        TwineEngineLock_Acquire();
        entry = AudioBank_LookupMapEntry((s16)(sfx_id & 0xFFFF));
        if (entry != NULL) {
            if ((u8)state != 0xFEU) {
                entry->bus_state = state;
                AudioBus_SetState((u8)state, 3);
            } else {
                entry->bus_state = 0x1F;
            }
        }
        TwineEngineLock_Release();
    }
}

void AudioApi_StartBusPanFade(s32 bus_idx, s32 duration_ms, s32 target_pan) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        AudioBus_StartPanFade((u8)bus_idx, (u16)duration_ms, (u8)target_pan);
        TwineEngineLock_Release();
    }
}

void AudioApi_StartBusVolumeFade(s32 bus_idx, s32 duration_ms, s32 target_vol) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        AudioBus_StartVolumeFade((u8)bus_idx, (u16)duration_ms, (u8)target_vol, 0U, 0U);
        TwineEngineLock_Release();
    }
}

void AudioApi_SetBusMuteFlags(s32 bus_idx, s32 duration_ms, s32 mute_a, s32 mute_b) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        if ((mute_a & 0xFF) != 0) {
            AudioBus_StartVolumeFade((u8)bus_idx, (u16)duration_ms, 0x15U, 0U, 0U);
        }
        if ((mute_b & 0xFF) != 0) {
            AudioBus_StartVolumeFade((u8)bus_idx, (u16)duration_ms, 0x16U, 0U, 0U);
        }
        TwineEngineLock_Release();
    }
}

void AudioApi_SetOutputMode(s8 output_mode) {
    gAudioEngine_TickVoices_Buffer[0] = (u8)output_mode;
}

void AudioApi_TickMixerFrame(void) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        AudioDriver_ProcessMixerFrame();
    }
}

void AudioApi_FreeAudioHeap(void) {
    if (gAudioDriver_IsInitializedFlag[0] != 0U) {
        TwineEngineLock_Acquire();
        AudioDriver_FreeHeapBuffer();
        TwineEngineLock_Release();
    }
}

void AudioApi_SetMemoryCallbacks(void *callback_table) {
    AudioMemoryCallbacks *src = callback_table;
    AudioMemoryCallbacks *dst = Audio_GetMemoryCallbacks();
    s32 i;

    for (i = 0; i < 8; i++) {
        dst->entries[i] = src->entries[i];
    }
}

void AudioApi_TriggerDriverReset(void) {
    AudioDriver_MarkResetPending();
}
