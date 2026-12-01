/* Modular unit input/task_scheduler: Scheduler_WaitAndHandleVi, Scheduler_SetViCallback, Scheduler_ClearViCallback and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Scheduler_WaitAndHandleVi(void) {
    s32 frame_skip_reset = (gVideo_ClearFramebuffers_Flag != 0) ? 1 : 0;
    s32 frame_skip_rem = 0;

    osCreateMesgQueue(&gScheduler_WaitAndHandleVi_Block_1, Input_PtrToMesgSlot(&gScheduler_WaitAndHandleVi_Block_2), 1);
    osViSetEvent(&gScheduler_WaitAndHandleVi_Block_1, NULL, 1);
    osCreateMesgQueue(&gVideo_SetBlankAndSync_Block, Input_PtrToMesgSlot(&gScheduler_WaitAndHandleVi_Block_3), 1);
    while (TRUE) {
        osRecvMesg(&gScheduler_WaitAndHandleVi_Block_1, NULL, 1);
        osSendMesg(&gVideo_SetBlankAndSync_Block, NULL, 0);
        gGame_MainLoopTick_State_6 += 1;
        if (frame_skip_rem > 0) {
            frame_skip_rem -= 1;
        } else if (gScheduler_TaskThreadMain_Buffer[0] == 0) {
            InputViCallbackFn vi_cb = Input_GetViCallback();

            frame_skip_rem = frame_skip_reset;
            if (vi_cb != NULL) {
                vi_cb();
            }
        }
    }
}

void Scheduler_SetViCallback(void *callback) {
    Input_SetViCallback(callback);
}

void Scheduler_ClearViCallback(void) {
    Input_SetViCallback(NULL);
}

void Scheduler_TaskThreadMain(void) {
    InputSchedActiveFlags *active = Input_GetSchedActiveFlags();
    void *raw_msg = NULL;

    gScheduler_TaskThreadMain_Block_1 = (s8)INPUT_SCHED_MSG_RSP_DONE;
    osCreateMesgQueue(&gScheduler_SubmitGfxTask_Block, Input_PtrToMesgSlot(&gScheduler_TaskThreadMain_Block_6), 8);
    osSetEventMesg(4, &gScheduler_SubmitGfxTask_Block, &gScheduler_TaskThreadMain_Block_1);
    osCreateMesgQueue(&gScheduler_TaskThreadMain_Block_3, Input_PtrToMesgSlot(&gScheduler_TaskThreadMain_Block_4), 1);
    osCreateMesgQueue(&gScheduler_TaskThreadMain_Block_5, Input_PtrToMesgSlot(&gScheduler_TaskThreadMain_Block_2), 1);
    gScheduler_TaskThreadMain_Ptr_1 = 0;
    active->gfx_busy = 0;
    gScheduler_TaskThreadMain_Ptr_2 = 0;
    gScheduler_TaskThreadMain_Buffer[0] = 0;
    gScheduler_TaskThreadMain_Flag = 0;
    while (TRUE) {
        InputSchedMessage *msg;

        osRecvMesg(&gScheduler_SubmitGfxTask_Block, &raw_msg, 1);
        msg = raw_msg;
        switch ((InputSchedMsgType)msg->msg_type) {
        case INPUT_SCHED_MSG_AUDIO_TASK:
            if (gScheduler_TaskThreadMain_Buffer[0] == 0) {
                gScheduler_TaskThreadMain_Buffer[0] = 1;
                if (gScheduler_TaskThreadMain_Flag != 0) {
                    osSpTaskYield();
                    gScheduler_TaskThreadMain_Ptr_2 = (s32)(uintptr_t)(msg->task_ptr);
                } else {
                    active->audio_state = 1;
                    gScheduler_TaskThreadMain_Flag = 1;
                    osSpTaskLoad(msg->task_ptr);
                    osSpTaskStartGo(msg->task_ptr);
                }
            }
            break;

        case INPUT_SCHED_MSG_GFX_TASK:
            if (gScheduler_TaskThreadMain_Flag == 0 && gScheduler_TaskThreadMain_Buffer[0] == 0) {
                active->gfx_busy = 1;
                gScheduler_TaskThreadMain_Flag = 1;
                gScheduler_TaskThreadMain_State = (s32)(uintptr_t)(msg->task_ptr);
                osSpTaskLoad(msg->task_ptr);
                osSpTaskStartGo((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
            } else {
                gScheduler_TaskThreadMain_Ptr_1 = (s32)(uintptr_t)(msg->task_ptr);
            }
            break;

        case INPUT_SCHED_MSG_RSP_DONE:
            if (gScheduler_TaskThreadMain_Ptr_2 != 0) {
                u32 yield_status;

                do {
                    yield_status = (u32)osSpTaskYielded((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
                } while (yield_status >= 2U);
                osSpTaskLoad((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_Ptr_2));
                osSpTaskStartGo((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_Ptr_2));
                gScheduler_TaskThreadMain_Ptr_2 = 0;
                active->audio_state = (yield_status == 0U) ? 0U : 2U;
            } else if (active->audio_state == 2) {
                gScheduler_TaskThreadMain_Buffer[0] = 0;
                osSendMesg(&gScheduler_TaskThreadMain_Block_5, NULL, 1);
                osSpTaskLoad((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
                osSpTaskStartGo((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
                active->audio_state = 0;
            } else {
                if (active->audio_state == 0) {
                    if (active->gfx_busy != 0) {
                        active->gfx_busy = 0;
                        osSendMesg(&gScheduler_TaskThreadMain_Block_3, NULL, 0);
                    }
                    if (gScheduler_TaskThreadMain_Buffer[0] != 0) {
                        gScheduler_TaskThreadMain_Buffer[0] = 0;
                        osSendMesg(&gScheduler_TaskThreadMain_Block_5, NULL, 0);
                    }
                } else {
                    gScheduler_TaskThreadMain_Buffer[0] = 0;
                    osSendMesg(&gScheduler_TaskThreadMain_Block_5, NULL, 0);
                    active->audio_state = 0;
                }
                if (gScheduler_TaskThreadMain_Ptr_1 == 0) {
                    gScheduler_TaskThreadMain_Flag = 0;
                } else {
                    gScheduler_TaskThreadMain_State = gScheduler_TaskThreadMain_Ptr_1;
                    gScheduler_TaskThreadMain_Ptr_1 = 0;
                    osSpTaskLoad((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
                    osSpTaskStartGo((OpaquePtr)(uintptr_t)(u32)(gScheduler_TaskThreadMain_State));
                    active->gfx_busy = 1;
                }
            }
            break;
        }
    }
}

void Scheduler_SubmitGfxTask(s32 task_ptr) {
    InputSchedMessage *msg = Input_GetSchedGfxMsg();

    msg->msg_type = (u8)INPUT_SCHED_MSG_GFX_TASK;
    msg->task_ptr = (OpaquePtr)(uintptr_t)(u32)(task_ptr);
    osSendMesg(&gScheduler_SubmitGfxTask_Block, msg, 1);
}

void Scheduler_WaitGfxTaskDone(void) {
    osRecvMesg(&gScheduler_TaskThreadMain_Block_3, NULL, 1);
}

void Scheduler_WaitAudioTaskDone(void) {
    osRecvMesg(&gScheduler_TaskThreadMain_Block_5, NULL, 1);
}

void Scheduler_SubmitAudioTask(s32 task_ptr) {
    InputSchedMessage *msg = Input_GetSchedAudioMsg();

    msg->msg_type = (u8)INPUT_SCHED_MSG_AUDIO_TASK;
    msg->task_ptr = (OpaquePtr)(uintptr_t)(u32)(task_ptr);
    osSendMesg(&gScheduler_SubmitGfxTask_Block, msg, 1);
}
