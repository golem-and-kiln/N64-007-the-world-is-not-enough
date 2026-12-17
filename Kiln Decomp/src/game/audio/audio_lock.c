/* Modular unit audio/audio_lock: AudioLock_InitQueue, TwineEngineLock_Acquire, TwineEngineLock_Release and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioLock_InitQueue(void) {
    osCreateMesgQueue(&gAudioLock_InitQueue_Block_1, (OpaquePtr)(uintptr_t)(u32)((s32)(uintptr_t)&gAudioLock_InitQueue_Block_2), 1);
    osSendMesg(&gAudioLock_InitQueue_Block_1, NULL, 0);
}

void TwineEngineLock_Acquire(void) {
    if (gTwineEngineLock_Acquire_Counter == 0) {
        osRecvMesg(&gAudioLock_InitQueue_Block_1, NULL, 1);
    }
    gTwineEngineLock_Acquire_Counter += 1;
}

void TwineEngineLock_Release(void) {
    if (gTwineEngineLock_Acquire_Counter > 0) {
        gTwineEngineLock_Acquire_Counter -= 1;
        if (gTwineEngineLock_Acquire_Counter == 0) {
            osSendMesg(&gAudioLock_InitQueue_Block_1, NULL, 0);
        }
    }
}

void AudioLock_WaitSignal(void) {
    osRecvMesg(&gAudioLock_InitQueue_Block_1, NULL, 1);
}

void AudioLock_PostSignal(void) {
    osSendMesg(&gAudioLock_InitQueue_Block_1, NULL, 0);
}
