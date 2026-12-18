/* Modular unit boot/scheduler: Scheduler_InitDpEventQueue, Scheduler_FlushTaskQueue. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

void Scheduler_InitDpEventQueue(void) {
    void *raw_msg = &gScheduler_InitDpEventQueue_Block;
    void **msg_slots = raw_msg;

    osCreateMesgQueue(&gRender_DrawFrameScene_Block_4, msg_slots, 8);
    osSetEventMesg(9, &gRender_DrawFrameScene_Block_4, 0);
}

void Scheduler_FlushTaskQueue(void) {
    while (gRender_DrawFrameScene_Counter_1 != gRender_DrawFrameScene_Counter_2) {
        Scheduler_WaitGfxTaskDone();
        osRecvMesg(&gRender_DrawFrameScene_Block_4, NULL, 1);
        gRender_DrawFrameScene_Counter_2++;
    }
}
