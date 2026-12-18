/* Modular unit level/surface_decals: Decal_FreeChain, Decal_SpawnBulletHole. */

#include "game_api.h"
#include "level/portal_and_collision.h"

void Decal_FreeChain(void * decal_node) {
    SurfaceDecalNode * node = decal_node;

    while (node != NULL) {
        SurfaceDecalNode * next_node = node->next;
        Particle_FreeNode(node);
        node = next_node;
    }
}

void Decal_SpawnBulletHole(void * room, f32 * hit_pos, f32 * hit_normal, void * target_actor) {
    SurfaceDecalNode * node = Particle_AllocNode();

    if (node != NULL) {
        f32 nx = hit_normal[0];
        f32 ny = hit_normal[1];
        f32 nz = hit_normal[2];
        f32 horiz_len = Vec2_LengthApprox(nx, nz);
        f32 pitch = -(Math_Atan2Fast(ny, horiz_len) * 651.8986206f);
        f32 yaw = Math_Atan2Fast(nx, nz) * 651.8986206f;
        void * sfx_pos = hit_pos;

        node->target_actor = target_actor;
        node->pos.x = hit_pos[0];
        node->pos.y = hit_pos[1];
        node->pos.z = hit_pos[2];
        ModelAsset_SetVisualEntry(node, 4, 0x1B);
        node->pitch = pitch;
        node->yaw = yaw;
        node->flags = 0;
        ListNode_LinkOffset8(node, room);
        Sfx_PlayBulletRicochet(sfx_pos);
    }
}
