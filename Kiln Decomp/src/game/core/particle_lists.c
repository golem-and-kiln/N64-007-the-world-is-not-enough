/* Modular unit core/particle_lists: Particle_AllocNode, Particle_FreeNode, Particle_RecycleAll and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

static TwineParticleNode *Core_PopParticleFreeNode(void *list_head);

static TwineParticleNode *Core_PopParticleFreeNode(void *list_head) {
    TwineParticleNode *head = list_head;
    TwineParticleNode *node = head->list_next;

    if (node != NULL) {
        TwineParticleNode *next_node = node->list_next;

        head->list_next = next_node;
        if (next_node != NULL) {
            next_node->list_prev = head;
        }
        node->list_next = NULL;
        node->list_prev = NULL;
        node->owner_slot = 0;
    }
    return node;
}

void *Particle_AllocNode(void) {
    TwineParticleNode *particle;

    Particle_RecycleAll();
    particle = Core_PopParticleFreeNode(&gParticle_FreeNode_Block);
    if (particle != NULL) {
        Vec3_Zero(&particle->pos);
        Vec3_Zero(&particle->vel);
        gParticle_FreeNode_Counter += 1;
        particle->active_flag = 1U;
        ListNode_LinkNextOffset10(&gParticle_AllocNode_Block, particle);
    }
    return particle;
}

void Particle_FreeNode(void *node) {
    TwineParticleNode *particle = node;
    TwineParticleNode *sub_prev = particle->sub_prev;
    TwineParticleNode *sub_next = particle->sub_next;
    TwineParticleNode *list_prev;
    TwineParticleNode *list_next;

    gParticle_FreeNode_Counter -= 1;
    if (sub_prev != NULL) {
        sub_prev->sub_next = sub_next;
    }
    if (sub_next != NULL) {
        sub_next->sub_prev = sub_prev;
    }
    list_prev = particle->list_prev;
    list_next = particle->list_next;
    if (list_prev != NULL) {
        list_prev->list_next = list_next;
    }
    if (list_next != NULL) {
        list_next->list_prev = list_prev;
    }
    particle->list_prev = NULL;
    particle->list_next = NULL;
    particle->sub_prev = NULL;
    particle->sub_next = NULL;
    ListNode_LinkNextOffset10(&gParticle_FreeNode_Block, particle);
}

void Particle_RecycleAll(void) {
    if (gActor_UpdateAll_Flag == 0) {
        TwineParticleNode *cur = Core_GetActiveParticleListHead();

        if (cur != NULL) {
            u32 count = 1U;

            do {
                TwineParticleNode *next_node = cur->list_next;

                if ((count >= 0x39U) && (cur->active_flag == 1U)) {
                    Particle_FreeNode(cur);
                }
                cur = next_node;
                count += 1U;
            } while (cur != NULL);
        }
    }
}

void Particle_FreeByOwner(s32 owner_a, s32 owner_b) {
    TwineParticleNode *cur = Core_GetActiveParticleListHead();

    while (cur != NULL) {
        TwineParticleNode *next_node = cur->list_next;
        s32 tag = cur->owner_id;

        if ((tag == owner_a) || (tag == owner_b)) {
            Particle_FreeNode(cur);
        }
        cur = next_node;
    }
}
