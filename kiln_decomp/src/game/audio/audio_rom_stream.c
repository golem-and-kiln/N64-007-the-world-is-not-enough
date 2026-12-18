/* Modular unit audio/audio_rom_stream: AudioRomStream_ServiceQueue, AudioRomStream_InitQueue, AudioRomStream_ResetCallback and helpers. */

#include "game_api.h"
#include "audio/voice_codec_and_stream.h"

void AudioRomStream_ServiceQueue(void) {
    AudioRomStreamReq *queue = Audio_GetRomStreamQueue();
    AudioDmaTask *tasks = Audio_GetDmaTaskList();

    if (gAudioRomStream_ServiceQueue_Flag != 0U) {
        osSendMesg(Audio_GetRomStreamMesgQueue(), NULL, 0);
    }

    if (gAudioRomStream_InitQueue_Buffer[0] != 0U) {
        u8 i;

        for (i = 0U; i < gAudioRomStream_InitQueue_Buffer[0]; i++) {
            s32 next_ptr = gMath_DmaRequestCursor + 0xC;
            u16 task_idx;

            gMath_DmaRequestCursor = next_ptr;
            gMath_DmaRequestCursors_2 = (s32)(uintptr_t)Musyx_InvalidateDCache((OpaquePtr)(uintptr_t)(u32)gMath_DmaRequestCursors_2, (OpaquePtr)(uintptr_t)(u32)next_ptr);
            task_idx = gMath_DmaRequestCursors_1;
            tasks[task_idx].ram_addr = queue[i].rom_addr;
            tasks[task_idx].aligned_size = queue[i].aligned_size;
            tasks[task_idx].rom_addr = queue[i].ram_addr;
            gMath_DmaRequestCursors_1 = (u16)(task_idx + 1U);
        }
        gAudioRomStream_InitQueue_Buffer[0] = 0U;
        gAudioRomStream_ServiceQueue_Flag = 1U;
        return;
    }

    gAudioRomStream_ServiceQueue_Flag = 0U;
}

void AudioRomStream_InitQueue(void) {
    if (gMath_AudioFrameCallback == 0) {
        osCreateMesgQueue(Audio_GetRomStreamMesgQueue(), Audio_GetRomStreamMesgBuf(), 1);
        gAudioRomStream_InitQueue_Buffer[0] = 0U;
        Audio_SetStreamServiceCb(AudioRomStream_ServiceQueue);
    }
}

void AudioRomStream_ResetCallback(void) {
    gMath_AudioFrameCallback = 0;
}

void AudioRomStream_ReadSync(s32 rom_addr, s32 ram_addr, s32 byte_size) {
    AudioRomStreamReq *queue = Audio_GetRomStreamQueue();

    TwineEngineLock_Acquire();
    if (gMath_AudioFrameCallback == 0) {
        osCreateMesgQueue(Audio_GetRomStreamMesgQueue(), Audio_GetRomStreamMesgBuf(), 1);
        gAudioRomStream_InitQueue_Buffer[0] = 0U;
        Audio_SetStreamServiceCb(AudioRomStream_ServiceQueue);
    }

    if (gAudioRomStream_InitQueue_Buffer[0] < AUDIO_ROM_STREAM_QUEUE_CAP) {
        u8 idx = gAudioRomStream_InitQueue_Buffer[0];

        queue[idx].ram_addr = rom_addr;
        queue[idx].rom_addr = ram_addr;
        queue[idx].aligned_size = (byte_size + 0xF) & ~0xF;
        gAudioRomStream_InitQueue_Buffer[0] = (u8)(idx + 1U);
        osInvalDCache((OpaquePtr)(uintptr_t)(u32)(rom_addr), byte_size);
        TwineEngineLock_Release();
        osRecvMesg(Audio_GetRomStreamMesgQueue(), NULL, 1);
        osYieldThread();
        return;
    }

    TwineEngineLock_Release();
}

void AudioRomStream_ReadAsync(s32 rom_addr, s32 ram_addr, s32 byte_size) {
    AudioRomStreamReq *queue = Audio_GetRomStreamQueue();

    TwineEngineLock_Acquire();
    if (gMath_AudioFrameCallback == 0) {
        osCreateMesgQueue(Audio_GetRomStreamMesgQueue(), Audio_GetRomStreamMesgBuf(), 1);
        gAudioRomStream_InitQueue_Buffer[0] = 0U;
        Audio_SetStreamServiceCb(AudioRomStream_ServiceQueue);
    }

    if (gAudioRomStream_InitQueue_Buffer[0] < AUDIO_ROM_STREAM_QUEUE_CAP) {
        u8 idx = gAudioRomStream_InitQueue_Buffer[0];

        queue[idx].ram_addr = rom_addr;
        queue[idx].rom_addr = ram_addr;
        queue[idx].aligned_size = (byte_size + 0xF) & ~0xF;
        gAudioRomStream_InitQueue_Buffer[0] = (u8)(idx + 1U);
        osInvalDCache((OpaquePtr)(uintptr_t)(u32)(rom_addr), byte_size);
    }

    TwineEngineLock_Release();
}
