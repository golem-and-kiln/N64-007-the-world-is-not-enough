/* Modular unit audio/audio_driver: AudioDriver_InitVoiceHeap, AudioDriver_StartThread, AudioDriver_InitEmbedded and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioDriver_InitVoiceHeap(s32 *heap_base, s32 voice_count, s32 buf_size, s32 sample_rate) {
    AudioDriverState *driver = Audio_GetDriverState();
    s32 clamped_voices = voice_count;
    u16 voice_u16;
    u16 buf_ms;
    s32 rate;
    f64 rate_f64;
    f32 quantum_f;
    s32 quantum_int;
    u32 idx;

    if (((u32)(clamped_voices & 0xFFFF)) >= 0x21U) {
        clamped_voices = AUDIO_MAX_VOICES;
    }
    gMath_SpTaskActive[0] = 0U;
    voice_u16 = (u16)(clamped_voices & 0xFFFF);
    AudioMixer_AllocChannelPool(voice_u16, *heap_base);
    AudioMixer_AllocVoiceBuffers(voice_u16, *heap_base, sample_rate & 0xFF);
    buf_ms = (u16)(buf_size & 0xFFFF);
    if (buf_ms != 0U) {
        s32 alloc_quantum = ((((*heap_base * (s32)buf_ms) / 1000) / 192) * 0xC0) + 0xC0;

        gMath_SynthConfig = 0;
        gAudioDriver_InitVoiceHeap_State_2 = alloc_quantum;
        gMath_SynthWorkBuffer = (u32)(s32)(uintptr_t)(Audio_HeapAlloc(alloc_quantum * 2, 0, alloc_quantum));
    } else {
        gMath_SynthWorkBuffer = 0U;
    }
    gAudioDriver_InitVoiceHeap_State_3 = 0xFFFFU;
    gMath_AudioFrameCallback = 0;
    gMath_SeqUpdateCallback = 0U;
    Audio_RegisterFrameCallback(AudioMixer_BuildAndSubmitFrame);
    rate = *heap_base;
    rate_f64 = (f64)(u32)rate;
    quantum_f = ((f32)rate_f64 * AUDIO_FRAME_DT_SEC * AUDIO_SAMPLE_QUANTUM_INV) + 0.5f;
    if (quantum_f >= AUDIO_S32_OVERFLOW_F32) {
        quantum_int = (s32)(quantum_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U;
    } else {
        quantum_int = (s32)quantum_f;
    }
    gAudioDriver_InitVoiceHeap_State_1 = quantum_int;
    gAudioDriver_InitVoiceHeap_Counter = quantum_int;
    gAudioEngine_StepFrame_Ptr = (quantum_int * 3) << 6;
    driver->driver_flag_05 = 0x10;
    driver->driver_flag_04 = 1;
    driver->sample_rate = *heap_base;
    idx = 0U;
    while (kStr_N64_RSP_mixer_V1_1_6780[idx] != '\0') {
        driver->version_str[idx] = kStr_N64_RSP_mixer_V1_1_6780[idx];
        idx++;
    }
    driver->version_str[idx] = '\0';
}

s32 AudioDriver_StartThread(s32 *heap_ptr, s32 voice_count, s32 thread_pri, u32 flags) {
    u32 actual_freq;
    u8 *thread_stack;
    s32 output_mode;

    gMath_AudioInitAbortFlag[0] = 0U;
    AudioLock_InitQueue();
    gMath_IsPalMode[0] = (u8)((flags >> 20) & 1U);
    gAudioDriver_StartThread_Block_2 = 1;
    osCreateMesgQueue(&gMath_AiMesgQueue, (OpaquePtr)(uintptr_t)(u32)((s32)(uintptr_t)&gAudioDriver_StartThread_Block_1), 4);
    osSetEventMesg(6U, &gMath_AiMesgQueue, &gAudioDriver_StartThread_Block_2);
    actual_freq = (u32)osAiSetFrequency((u32)*heap_ptr);
    gAudioMixer_Init_State_1 = actual_freq;
    *heap_ptr = (s32)actual_freq;
    thread_stack = Audio_HeapAlloc(0x400, 0x80, 0);
    gAudioDriver_StartThread_State = (u32)(s32)(uintptr_t)(thread_stack);
    Audio_StartMixerThread(thread_stack + 0x400);
    output_mode = 2;
    if ((flags & 0x10000U) == 0U) {
        output_mode = 3;
        if ((flags & 0x20000U) == 0U) {
            output_mode = 4;
            if ((flags & 0x40000U) == 0U) {
                output_mode = ((flags & 0x80000U) == 0U) ? 1 : 0;
            }
        }
    }
    AudioDriver_InitVoiceHeap(heap_ptr, voice_count & 0xFFFF, thread_pri & 0xFFFF, output_mode);
    return 0;
}

s32 AudioDriver_InitEmbedded(s32 *heap_ptr, s32 voice_count, s32 thread_pri, s32 flags) {
    u32 actual_freq;
    s32 output_mode;

    AudioLock_InitQueue();
    actual_freq = (u32)osAiSetFrequency((u32)*heap_ptr);
    gAudioMixer_Init_State_1 = actual_freq;
    *heap_ptr = (s32)actual_freq;
    output_mode = 2;
    if (((u32)flags & 0x10000U) == 0U) {
        output_mode = 3;
        if (((u32)flags & 0x20000U) == 0U) {
            output_mode = 4;
            if (((u32)flags & 0x40000U) == 0U) {
                output_mode = (((u32)flags & 0x80000U) == 0U) ? 1 : 0;
            }
        }
    }
    AudioDriver_InitVoiceHeap(heap_ptr, voice_count & 0xFFFF, thread_pri & 0xFFFF, output_mode);
    return 0;
}

void AudioDriver_ShutdownSync(void) {
    s8 shutdown_msg;

    if (AudioDriver_IsInitializedFlag() != 0U) {
        gAudioDriver_ShutdownSync_State_2 = gAudioMixer_Init_State_2;
        while ((s16)gAudioDriver_ShutdownSync_State_2 > 0) {
        }
        Audio_UnregisterFrameCallback(AudioMixer_BuildAndSubmitFrame);
        if (gMath_SpTaskActive[0] != 0U) {
            Audio_StopMixerHardware();
            osYieldThread();
            gMath_SpTaskActive[0] = 0U;
        }
        if (gMath_SynthConfig != 0) {
            AudioMixer_FlushPendingDma();
            Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)(gMath_SynthConfig));
            gMath_SynthConfig = 0;
        }
        if (gMath_SynthWorkBuffer != 0U) {
            Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SynthWorkBuffer));
        }
        while (gMath_AdpcmDmaPending[0] != 0U) {
        }
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)(gAudio_DmaTaskList));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SampleCacheData));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SampleCachePool));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AdpcmDmaPool));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AdpcmDmaData));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_FrameBankPtr));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gAudioDriver_ShutdownSync_State_1));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_MixerVoices));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AuxBusBuffer));
        shutdown_msg = -1;
        osSendMesg(&gMath_AiMesgQueue, &shutdown_msg, 1);
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AiBuffers));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gAudioDriver_StartThread_State));
    }
}

void AudioDriver_ShutdownAsync(void) {
    if (AudioDriver_IsInitializedFlag() != 0U) {
        gAudioDriver_ShutdownSync_State_2 = gAudioMixer_Init_State_2;
        while ((s16)gAudioDriver_ShutdownSync_State_2 > 0) {
        }
        Audio_UnregisterFrameCallback(AudioMixer_BuildAndSubmitFrame);
        if (gMath_SpTaskActive[0] != 0U) {
            Audio_StopMixerHardware();
            osYieldThread();
            gMath_SpTaskActive[0] = 0U;
        }
        if (gMath_SynthConfig != 0) {
            AudioMixer_FlushPendingDma();
            Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)(gMath_SynthConfig));
            gMath_SynthConfig = 0;
        }
        if (gMath_SynthWorkBuffer != 0U) {
            Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SynthWorkBuffer));
        }
        while (gMath_AdpcmDmaPending[0] != 0U) {
        }
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)(gAudio_DmaTaskList));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SampleCacheData));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_SampleCachePool));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AdpcmDmaPool));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AdpcmDmaData));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_FrameBankPtr));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gAudioDriver_ShutdownSync_State_1));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_MixerVoices));
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)((s32)gMath_AuxBusBuffer));
    }
}

void AudioDriver_ProcessMixerFrame(void) {
    AudioMixer_SetupSynthBuffer(NULL);
}

void AudioDriver_FreeHeapBuffer(void) {
    if (gMath_SynthConfig != 0) {
        AudioMixer_FlushPendingDma();
        Audio_HeapFree((OpaquePtr)(uintptr_t)(u32)(gMath_SynthConfig));
        gMath_SynthConfig = 0;
    }
}

void AudioDriver_CallbackStubA(void) {
}

void AudioDriver_CallbackStubB(void) {
}

void AudioDriver_CallbackStubC(void) {
}

void AudioDriver_CallbackStubD(void) {
}

void AudioDriver_MarkResetPending(void) {
    gMath_AudioInitAbortFlag[0] = 1U;
}

void AudioDriver_ResetHeapCallback(void) {
    Audio_HeapAlloc(0, 0, 0);
}

void AudioDriver_ReleaseHeapCallback(void) {
    Audio_HeapFree(NULL);
}
