/* Modular unit boot/boot_entry: entrypoint and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

static void Boot_IdleThreadEntry(void *thread_arg);

static void Boot_IdleThreadEntry(void *thread_arg) {
    Boot_IdleThread((s32)(uintptr_t)thread_arg);
}

void entrypoint(void) {
    bzero(gBoot_entrypoint_Block_1, BOOT_MAIN_BSS_SIZE);
    osInitialize();
    osCreateThread(gBoot_entrypoint_Block_1, 1, Boot_IdleThreadEntry, NULL, &gBoot_entrypoint_Block_2, 8);
    osStartThread(gBoot_entrypoint_Block_1);
}
