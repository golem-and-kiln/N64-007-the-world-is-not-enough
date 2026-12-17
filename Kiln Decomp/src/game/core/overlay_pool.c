/* Modular unit core/overlay_pool: OverlayPool_Init. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void OverlayPool_Init(void) {
    u32 pool_addr;
    TwineOverlayNode *nodes;
    u32 idx;

    gOverlayPool_Init_State_2 = 0;
    gOverlayPool_Init_State_3 = 0;
    gOverlayPool_Init_Block = 0;
    gOverlayPool_Init_State_4 = 0;
    pool_addr = Memory_AllocTagged(0x2C00, 0xD);
    gOverlayPool_Init_State_1 = pool_addr;
    nodes = (OpaquePtr)(uintptr_t)(u32)((s32)pool_addr);
    memset(nodes, 0, 0x1640U);
    for (idx = 0U; idx < 0xC0U; idx += 1U) {
        ListNode_PushFront(&gOverlayPool_Init_Block, &nodes[idx]);
    }
    gOverlayPool_Init_Counter = 0;
}
