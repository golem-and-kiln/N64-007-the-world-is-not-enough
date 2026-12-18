/* Modular unit level/projectile_physics_ext: Projectile_Update. */

#include "game_api.h"
#include "level/portal_and_collision.h"

void Projectile_Update(void * actor) {
    WorldActor * proj_actor = actor;
    ProjectileState * proj = proj_actor->extra_state;

    Projectile_StepFlight(proj_actor, proj);
    if (proj_actor->sub_state != PROJ_STATE_EXPIRED) {
        if ((WorldRoom_ContainsPoint(&proj_actor->pos.x, proj_actor->room) & 0xFF) == 0) {
            proj_actor->sub_state = PROJ_STATE_EXPIRED;
        }
    }
}
