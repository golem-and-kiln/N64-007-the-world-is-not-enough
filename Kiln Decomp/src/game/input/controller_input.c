/* Modular unit input/controller_input: Input_SetRepeatState, Input_ClearControllerState, Input_SnapshotAndClearAll and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Input_SetRepeatState(s32 controller_idx, u16 buttons, s16 timer) {
    u16 *active_flags = Input_GetContActiveFlags();
    s16 *lockout_timers = Input_GetContLockoutTimers();
    u16 *repeat_rates = Input_GetContRepeatRates();
    u16 *repeat_timers = Input_GetContRepeatTimers();
    u16 *repeat_masks = Input_GetContRepeatMasks();
    s16 *hold_counts = Input_GetContRepeatHoldCounts();
    u32 port = (u32)controller_idx & 0xFFFFU;

    if (port < 4U && active_flags[port] != 0U && lockout_timers[port] == 0) {
        repeat_rates[port] = (u16)timer;
        repeat_timers[port] = buttons;
        repeat_masks[port] = 0;
        hold_counts[port] = 0;
    }
}

void Input_ClearControllerState(s32 controller_idx) {
    u16 *active_flags = Input_GetContActiveFlags();
    u16 *repeat_timers = Input_GetContRepeatTimers();
    s16 *hold_counts = Input_GetContRepeatHoldCounts();
    u16 *motor_states = Input_GetContMotorStates();
    u32 port = (u32)controller_idx & 0xFFFFU;

    if (port < 4U && active_flags[port] != 0U) {
        repeat_timers[port] = 0;
        hold_counts[port] = 0;
        motor_states[port] = 2;
    }
}

void Input_SnapshotAndClearAll(void) {
    u16 *repeat_timers = Input_GetContRepeatTimers();
    u16 *repeat_snapshots = Input_GetContRepeatSnapshots();
    u32 port;

    for (port = 0; port < 4U; port++) {
        repeat_snapshots[port] = repeat_timers[port];
        Input_ClearControllerState((s32)port);
    }
}

void Input_ResetAllControllers(void) {
    u16 *active_flags = Input_GetContActiveFlags();
    u16 *repeat_timers = Input_GetContRepeatTimers();
    s16 *hold_counts = Input_GetContRepeatHoldCounts();
    s16 *lockout_timers = Input_GetContLockoutTimers();
    u16 *motor_states = Input_GetContMotorStates();
    u32 port;

    for (port = 0; port < 4U; port++) {
        if (active_flags[port] != 0U) {
            repeat_timers[port] = 0;
            hold_counts[port] = 0;
            lockout_timers[port] = 0;
            motor_states[port] = 2;
        }
    }
}

void Input_RestoreAllSnapshots(void) {
    u16 *active_flags = Input_GetContActiveFlags();
    u16 *repeat_timers = Input_GetContRepeatTimers();
    u16 *repeat_snapshots = Input_GetContRepeatSnapshots();
    u32 port;

    for (port = 0; port < 4U; port++) {
        if (active_flags[port] != 0U) {
            repeat_timers[port] = repeat_snapshots[port];
        }
    }
}

void Input_SetControllerMask(s32 controller_idx, s16 mask) {
    s16 *stick_masks = Input_GetContStickMasks();

    stick_masks[controller_idx & 0xFFFF] = mask;
}

void Input_PollSiAndPak(void) {
    if (gInput_PollSiAndPak_Flag_1 != 0) {
        InputContPad *pads = Input_GetContPads();
        InputControllerState *states = Input_GetControllerStates();
        u16 *active_flags = Input_GetContActiveFlags();
        u16 *motor_states = Input_GetContMotorStates();
        u16 *repeat_timers = Input_GetContRepeatTimers();
        u16 *repeat_masks = Input_GetContRepeatMasks();
        u16 *repeat_rates = Input_GetContRepeatRates();
        s16 *hold_counts = Input_GetContRepeatHoldCounts();
        s16 *lockout_timers = Input_GetContLockoutTimers();
        s16 *stick_masks = Input_GetContStickMasks();
        InputPakAsyncRequest *req = Input_GetPakAsyncRequest();
        s32 port;

        osRecvMesg(&gRumble_InitMotor_Block, NULL, 1);
        osContGetReadData(pads);
        for (port = 0; port < 4; port++) {
            u16 raw_btn;
            u16 prev_btn;

            if (pads[port].errno_val == 4U && gMath_DemoMode[0] != 2U) {
                continue;
            }
            states[port].stick_x = (s16)pads[port].stick_x;
            states[port].stick_y = (s16)pads[port].stick_y;
            if (stick_masks[port] != 0) {
                if (states[port].stick_x < -0x1E) {
                    pads[port].button |= 0x0200U;
                }
                if (states[port].stick_x >= 0x1F) {
                    pads[port].button |= 0x0100U;
                }
                if (states[port].stick_y < -0x1F) {
                    pads[port].button |= 0x0400U;
                }
                if (states[port].stick_y >= 0x20) {
                    pads[port].button |= 0x0800U;
                }
            }
            if ((pads[port].button & 0x0300U) == 0x0300U) {
                pads[port].button ^= 0x0300U;
            }
            if ((pads[port].button & 0x0C00U) == 0x0C00U) {
                pads[port].button ^= 0x0C00U;
            }
            raw_btn = pads[port].button;
            prev_btn = states[port].prev_buttons;
            states[port].pressed_buttons = (u16)(raw_btn & (prev_btn ^ raw_btn));
            states[port].prev_buttons = raw_btn;
            if (active_flags[port] != 0U) {
                if (lockout_timers[port] != 0) {
                    lockout_timers[port]--;
                }
                if (repeat_timers[port] == 0U) {
                    if ((motor_states[port] & 2U) != 0U) {
                        Rumble_InitMotor(port);
                    }
                } else {
                    hold_counts[port]++;
                    if ((u16)hold_counts[port] >= 0x258U) {
                        Input_ClearControllerState(port);
                        lockout_timers[port] = 0x3C;
                    } else {
                        s16 new_mask;

                        repeat_timers[port]--;
                        new_mask = (s16)((s16)repeat_masks[port] - (s16)repeat_rates[port]);
                        if (new_mask < 0) {
                            repeat_masks[port] = (u16)(new_mask + 0x100);
                            if ((motor_states[port] & 1U) == 0U) {
                                Rumble_StartMotor(port);
                            }
                        } else {
                            repeat_masks[port] = (u16)new_mask;
                            if ((motor_states[port] & 1U) != 0U) {
                                Rumble_StopMotor(port);
                            }
                        }
                    }
                }
            }
        }

        switch ((InputPakAsyncCommand)gInput_PollSiAndPak_Flag_2) {
        case INPUT_PAK_CMD_EEPROM_READ:
            osEepromLongRead(
                &gRumble_InitMotor_Block,
                (u8)req->file_no,
                (OpaquePtr)(uintptr_t)(u32)(req->pfs != NULL ? (s32)(uintptr_t)(req->pfs) : 0),
                (s32)(uintptr_t)(req->company_code));
            break;

        case INPUT_PAK_CMD_EEPROM_WRITE:
            osEepromLongWrite(
                &gRumble_InitMotor_Block,
                (u8)req->file_no,
                (OpaquePtr)(uintptr_t)(u32)(req->pfs != NULL ? (s32)(uintptr_t)(req->pfs) : 0),
                (s32)(uintptr_t)(req->company_code));
            break;

        case INPUT_PAK_CMD_PFS_NUM_FILES:
            gInput_PakAsyncStatus = (u32)osPfsNumFiles(req->pfs, (OpaquePtr)(uintptr_t)(u32)(req->file_no), req->company_code);
            break;

        case INPUT_PAK_CMD_PFS_FREE_BLOCKS:
            gInput_PakAsyncStatus = (u32)osPfsFreeBlocks(req->pfs, (OpaquePtr)(uintptr_t)(u32)(req->file_no));
            break;

        case INPUT_PAK_CMD_PFS_FILE_STATE:
            gInput_PakAsyncStatus = (u32)osPfsFileState(req->pfs, req->file_no, req->company_code);
            break;

        case INPUT_PAK_CMD_PFS_DELETE_FILE:
            gInput_PakAsyncStatus = (u32)osPfsDeleteFile(
                req->pfs,
                (u16)req->file_no,
                (u32)(s32)(uintptr_t)(req->company_code),
                req->game_code,
                (OpaquePtr)(uintptr_t)(u32)(req->data_size));
            break;

        case INPUT_PAK_CMD_PFS_INIT_PAK:
            gInput_PakAsyncStatus = (u32)osPfsInitPak(&gRumble_InitMotor_Block, req->pfs, req->file_no);
            break;

        case INPUT_PAK_CMD_PFS_REPAIR_ID:
            gInput_PakAsyncStatus = (u32)osPfsRepairId(req->pfs);
            break;

        case INPUT_PAK_CMD_PFS_RW_FILE:
            gInput_PakAsyncStatus = (u32)osPfsReadWriteFile(
                req->pfs,
                req->file_no,
                (u8)(s32)(uintptr_t)(req->company_code),
                (s32)(intptr_t)req->game_code,
                req->data_size,
                Input_U16PtrToU8Ptr(req->buffer));
            break;

        case INPUT_PAK_CMD_PFS_ALLOC_FILE:
            gInput_PakAsyncStatus = (u32)osPfsAllocateFile(
                req->pfs,
                (u16)req->file_no,
                (u32)(s32)(uintptr_t)(req->company_code),
                req->game_code,
                (OpaquePtr)(uintptr_t)(u32)(req->data_size),
                (s32)(uintptr_t)(req->buffer),
                req->out_status);
            break;

        case INPUT_PAK_CMD_PFS_FIND_FILE:
            gInput_PakAsyncStatus = (u32)osPfsFindFile(
                req->pfs,
                (u16)req->file_no,
                (u32)(s32)(uintptr_t)(req->company_code),
                req->game_code,
                (OpaquePtr)(uintptr_t)(u32)(req->data_size),
                (OpaquePtr)(uintptr_t)(u32)((s32)(uintptr_t)(req->buffer)));
            break;

        case INPUT_PAK_CMD_MOTOR_INIT:
            gInput_PakAsyncStatus = (u32)osMotorInit(&gRumble_InitMotor_Block, req->pfs, req->file_no);
            break;

        case INPUT_PAK_CMD_CONT_QUERY:
            gInput_PakAsyncStatus = (u32)osContStartQuery(&gRumble_InitMotor_Block);
            osRecvMesg(&gRumble_InitMotor_Block, NULL, 1);
            osContGetQuery(Input_GetContStatuses());
            break;

        case INPUT_PAK_CMD_GBPAK_INIT:
            gInput_PakAsyncStatus = (u32)osGbpakInit(
                &gRumble_InitMotor_Block,
                &Input_GetPfsHandles()[gPak_InitPort_State],
                gPak_InitPort_State);
            break;

        case INPUT_PAK_CMD_NONE:
        default:
            break;
        }
        gInput_PollSiAndPak_Flag_2 = 0;
        osContStartReadData(&gRumble_InitMotor_Block);
    }
}

u32 Input_InitControllers(void) {
    s16 *stick_masks = Input_GetContStickMasks();
    u16 *active_flags = Input_GetContActiveFlags();
    u16 *repeat_timers = Input_GetContRepeatTimers();
    s16 *hold_counts = Input_GetContRepeatHoldCounts();
    s16 *lockout_timers = Input_GetContLockoutTimers();
    u16 *motor_states = Input_GetContMotorStates();
    s16 *unused_timers = Input_GetContUnusedTimers();
    s32 i;

    gPak_InitPort_Buffer[0] = 1;
    gInput_PollSiAndPak_Flag_1 = 0;
    gPak_ClearFileTable_State_1 = -1;
    gInput_InitControllers_State_1 = 0;
    gInput_PollSiAndPak_Flag_2 = 0;
    gInput_InitControllers_State_3 = 0;
    gPak_ClearFileTable_State_2 = 0;
    gPak_EnumerateFiles_State_2 = 0;
    for (i = 0; i < 4; i++) {
        stick_masks[i] = 0;
        active_flags[i] = 0;
        repeat_timers[i] = 0;
        hold_counts[i] = 0;
        lockout_timers[i] = 0;
        motor_states[i] = 2;
        unused_timers[i] = 0;
    }
    osCreateMesgQueue(&gRumble_InitMotor_Block, Input_PtrToMesgSlot(&gInput_InitControllers_Block), 1);
    osSetEventMesg(5, &gRumble_InitMotor_Block, (OpaquePtr)(uintptr_t)(u32)(1));
    gPak_ScanDirectory_Flag_1 = (s16)osContInit(&gRumble_InitMotor_Block, gPak_EnumerateFiles_Buffer, Input_GetContStatuses());
    gInput_InitControllers_State_2 = (s16)osEepromProbe(&gRumble_InitMotor_Block);
    osContStartReadData(&gRumble_InitMotor_Block);
    gInput_PollSiAndPak_Flag_1 = 1;
    Input_PollSiAndPak();
    gPak_ScanDirectory_Flag_2 = ((gInput_ContPrevButtons & 0x1000U) != 0U) ? 1 : 0;
    return gPak_EnumerateFiles_Buffer[0];
}

void Input_ProbeConnectedControllers(void) {
    u16 *active_flags = Input_GetContActiveFlags();
    InputPfsHandle *handles = Input_GetPfsHandles();
    u32 port;

    for (port = 0; port < 4U; port++) {
        active_flags[port] = 0;
        Pak_QueueAsyncRequest(INPUT_PAK_CMD_MOTOR_INIT, &handles[port], (u16)port, NULL, NULL, 0, NULL, NULL);
        if (Pak_ExecuteCommandSync() == 0) {
            active_flags[port] = 1;
        }
    }
}
