/* Modular unit input/mem: Mem_PhysToK1. */

#include "game_api.h"
#include "input/controller_and_save.h"

s32 Mem_PhysToK1(s32 phys_addr) {
    return (s32)(((u32)phys_addr & 0x0FFFFFFFU) | 0xB0000000U);
}
