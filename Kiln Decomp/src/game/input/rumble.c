/* Modular unit input/rumble: Rumble_StartMotor, Rumble_StopMotor, Rumble_InitMotor. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Rumble_StartMotor(s32 controller_idx) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u16 *motor_states = Input_GetContMotorStates();
    u32 port = (u32)controller_idx & 0xFFFFU;

    if (Input_CallMotorAccess(&handles[port], 1) == 0) {
        motor_states[port] |= 3U;
    }
}

void Rumble_StopMotor(s32 controller_idx) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u16 *motor_states = Input_GetContMotorStates();
    u32 port = (u32)controller_idx & 0xFFFFU;
    s32 retry;

    for (retry = 0; retry < 3; retry++) {
        Input_CallMotorAccess(&handles[port], 0);
    }
    motor_states[port] &= 0xFFFEU;
}

void Rumble_InitMotor(s32 controller_idx) {
    InputPfsHandle *handles = Input_GetPfsHandles();
    u16 *motor_states = Input_GetContMotorStates();
    u16 *active_flags = Input_GetContActiveFlags();
    u32 port = (u32)controller_idx & 0xFFFFU;

    if (osMotorInit(&gRumble_InitMotor_Block, &handles[port], (s32)port) == 0) {
        s32 retry;

        for (retry = 0; retry < 3; retry++) {
            Input_CallMotorAccess(&handles[port], 0);
        }
        motor_states[port] &= 0xFFFCU;
        return;
    }
    active_flags[port] = 0;
}
