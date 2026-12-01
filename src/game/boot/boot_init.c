/* Modular unit boot/boot_init: Boot_MainThread, Boot_InitSystemAndMemory, Boot_IdleThread and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

static void Boot_InitSystemAndMemoryEntry(void *thread_arg);
static void Boot_MainThreadEntry(void *unused_arg);

static void Boot_MainThreadEntry(void *unused_arg) {
    (void)unused_arg;
    Boot_MainThread();
}

static void Boot_InitSystemAndMemoryEntry(void *thread_arg) {
    Boot_InitSystemAndMemory();
    (void)thread_arg;
}

void Boot_MainThread(void) {
    void *raw_msg = &gBoot_MainThread_Block_1;
    void **msg_slots = raw_msg;

    osCreateMesgQueue(&gBoot_MainThread_Block_2, msg_slots, 1);
    osSetEventMesg(0xE, &gBoot_MainThread_Block_2, 0);
    osRecvMesg(&gBoot_MainThread_Block_2, NULL, 1);
    gBoot_MainThread_Flag = 1;
    Video_ClearFramebuffers(0);
    osViSetYScale(1.0f);
    osViBlack(1);
    AudioApi_TriggerDriverReset();
    Input_ResetAllControllers();

    while (osAfterPreNMI() != 0) {
    }
    for (;;) {
        Input_PollSiAndPak();
    }
}

void Boot_InitSystemAndMemory(void) {
    s16 has_expansion_pak;
    s32 mode_offset;
    u32 bank0_size;
    u32 bank1_size;
    u32 bank2_size;
    void *raw_vi_table = &gBoot_InitSystemAndMemory_Block_1;
    BootViModeConfig *vi_modes = raw_vi_table;
    void *raw_active_vi = &gBoot_InitSystemAndMemory_Block_2;
    BootViModeConfig *active_vi = raw_active_vi;
    BootViModeConfig *selected_vi;
    s32 i;

    osCreateThread(&gBoot_entrypoint_Block_2, 3, Boot_MainThreadEntry, NULL, &gBoot_MainThread_Block_1, 0x7F);
    osStartThread(&gBoot_entrypoint_Block_2);

    has_expansion_pak = (osGetMemSize() > 0x7FFFFFU) ? 1 : 0;
    gVideo_ClearFramebuffers_Flag = has_expansion_pak;
    if (has_expansion_pak != 0) {
        Memory_InitArenaBounds((s32)(uintptr_t)&gBoot_InitSystemAndMemory_Block_3, (s32)BOOT_EXPANSION_RAM_END);
        gCamera_ZBufferPtr = Memory_AllocFromArena(BOOT_EXPANSION_FB_SIZE, 1);
        gCamera_FramebufferPtr = Memory_AllocFromArena(BOOT_EXPANSION_FB_SIZE, 0);
        gBoot_InitSystemAndMemory_State_2 = Memory_AllocFromArena(BOOT_EXPANSION_FB_SIZE, 0);
        gBoot_InitSystemAndMemory_State_3 = Memory_AllocFromArena(BOOT_EXPANSION_FB_SIZE, 0);
        gRender_DrawFrameScene_Block_5 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gBoot_InitSystemAndMemory_State_12 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gBoot_InitSystemAndMemory_State_13 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gRender_DrawFrameScene_State_4 = 3;
        gRender_DrawFrameScene_Flag_1 = 2;
    } else {
        Memory_InitArenaBounds((s32)(uintptr_t)&gBoot_InitSystemAndMemory_Block_3, (s32)BOOT_STANDARD_RAM_END);
        gCamera_ZBufferPtr = Memory_AllocFromArena(BOOT_STANDARD_FB_SIZE, 1);
        gCamera_FramebufferPtr = Memory_AllocFromArena(BOOT_STANDARD_FB_SIZE, 0);
        gBoot_InitSystemAndMemory_State_2 = Memory_AllocFromArena(BOOT_STANDARD_FB_SIZE, 0);
        gRender_DrawFrameScene_Block_5 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gBoot_InitSystemAndMemory_State_12 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gBoot_InitSystemAndMemory_State_13 = Memory_AllocFromArena(sizeof(RenderFrameContext), 1);
        gRender_DrawFrameScene_State_4 = 2;
        gRender_DrawFrameScene_Flag_1 = 0;
    }

    Render_ResetVertexCounters();
    gBoot_InitSystemAndMemory_State_4 = 1;
    bank0_size = ROM_OVL_BANK0_END - ROM_OVL_BANK0_START;
    bank1_size = ROM_OVL_BANK1_END - ROM_OVL_BANK1_START;
    bank2_size = ROM_OVL_BANK2_END - ROM_OVL_BANK2_START;
    if ((bank1_size < bank0_size) && (bank2_size < bank0_size)) {
        gBoot_InitSystemAndMemory_State_4 = (s32)bank0_size;
    }
    if ((bank0_size < bank1_size) && (bank2_size < bank1_size)) {
        gBoot_InitSystemAndMemory_State_4 = (s32)bank1_size;
    }
    if ((bank0_size < bank2_size) && (bank1_size < bank2_size)) {
        gBoot_InitSystemAndMemory_State_4 = (s32)bank2_size;
    }

    gBoot_InitSystemAndMemory_State_4 += 0x80;
    gMath_LangBankBuffer = Memory_AllocFromArena((u32)gBoot_InitSystemAndMemory_State_4, 1);
    Scheduler_InitDpEventQueue();
    (void)Memory_GetArenaFrontPtr();
    Boot_InitCoreSubsystems();
    Memory_AllocFromArena((u32)(Audio_InitDriverAndBanks() + 0x400), 1);

    gBoot_InitSystemAndMemory_State_1 = 0x3BB;
    gPak_ScanDirectory_Flag_3 = ((u32)(gOsTvType - 1) < 2U) ? 1 : 0;

    if (gOsTvType != 0) {
        mode_offset = (gOsTvType == 2) ? 0x1C : 0;
    } else {
        mode_offset = 0xE;
    }

    selected_vi = &vi_modes[mode_offset];
    osViSetMode(selected_vi);
    osViBlack(1);

    gBoot_InitSystemAndMemory_Buffer_1[0] = (u8)(mode_offset + 2);
    gBoot_InitSystemAndMemory_Buffer_2[0] = (u8)(mode_offset + 6);

    for (i = 0; i < 5; i++) {
        active_vi->rows[i] = selected_vi[1].rows[i];
    }

    gBoot_InitSystemAndMemory_State_5 = 0x20C;
    gBoot_InitSystemAndMemory_State_7 = 0x800;
    gBoot_InitSystemAndMemory_State_10 = 0x800;
    gBoot_InitSystemAndMemory_State_6 = 0x280;
    gBoot_InitSystemAndMemory_State_9 = 0x500;
    gBoot_InitSystemAndMemory_State_8 = 0x2301FD;
    gBoot_InitSystemAndMemory_State_11 = 0x2501FF;

    DisplayList_AllocBuffers();
    osViSwapBuffer((OpaquePtr)(uintptr_t)(u32)(gCamera_FramebufferPtr));
    Text_LoadLanguageBank(1);
    Input_InitControllers();
    Video_WaitRetraceAndMeasure();

    for (;;) {
        Game_MainLoopTick();
    }
}

void Boot_IdleThread(s32 thread_arg) {
    osCreateViManager(0xFE);
    osCreateThread(&gBoot_IdleThread_Block_2, 2, Boot_InitSystemAndMemoryEntry,
                   (OpaquePtr)(uintptr_t)((uintptr_t)thread_arg), &gBoot_IdleThread_Block_1, 0xA);
    osStartThread(&gBoot_IdleThread_Block_2);
    osSetThreadPri(gBoot_entrypoint_Block_1, 0);
    for (;;) {
    }
}

s32 Angle_Diff12Bit(s32 current_angle, s32 target_angle) {
    return ((target_angle - current_angle) << 20) >> 20;
}
