/* Modular unit input/boot: Boot_InitCoreSubsystems. */

#include "game_api.h"
#include "input/controller_and_save.h"

s32 Boot_InitCoreSubsystems(void) {
    s32 arena_size = (gVideo_ClearFramebuffers_Flag != 0) ? 0xAA000 : 0x4B000;

    Heap_InitArena((OpaquePtr)(uintptr_t)(u32)((s32)Memory_GetArenaFrontPtr()), arena_size);
    Dma_StartAsyncSystem();
    AudioApi_SetMemoryCallbacks(&gBoot_InitCoreSubsystems_Block_1);
    osCreateThread(
        &gBoot_InitCoreSubsystems_Block_2,
        8,
        Input_MakeThreadEntry(Scheduler_WaitAndHandleVi),
        NULL,
        &gBoot_InitCoreSubsystems_Block_5,
        0x75);
    osStartThread(&gBoot_InitCoreSubsystems_Block_2);
    osCreateThread(
        &gBoot_InitCoreSubsystems_Block_3,
        7,
        Input_MakeThreadEntry(Scheduler_TaskThreadMain),
        NULL,
        &gBoot_InitCoreSubsystems_Block_4,
        0x7A);
    osStartThread(&gBoot_InitCoreSubsystems_Block_3);
    return 0;
}
