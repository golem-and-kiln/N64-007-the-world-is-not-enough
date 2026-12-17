/* Modular unit input/particle: Particle_InitPool. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Particle_InitPool(void) {
    InputParticleSlot *pool;
    u32 i;

    gCore_ActiveParticleListHead = 0;
    gParticle_InitPool_State_2 = 0;
    gParticle_InitPool_State_3 = 0;
    gParticle_InitPool_State_4 = 0;
    gParticle_InitPool_State_1 = (s32)Memory_AllocTagged(0x3C00, 0xC);
    pool = (OpaquePtr)(uintptr_t)(u32)(gParticle_InitPool_State_1);
    memset(pool, 0, 0xF00);
    for (i = 0; i < 0x40U; i++) {
        ListNode_LinkNextOffset10(&gParticle_FreeNode_Block, &pool[i]);
    }
    gParticle_FreeNode_Counter = 0;
}
