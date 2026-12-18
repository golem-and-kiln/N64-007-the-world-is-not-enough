/* Modular unit player/ammo_pickups: Ammo_HasMatchingWeapon. */

#include "game_api.h"
#include "player/player_and_weapons.h"

s32 Ammo_HasMatchingWeapon(void *player, u16 ammo_type) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    u32 weapon_id;

    for (weapon_id = 4U; weapon_id < 0x21U; weapon_id++) {
        if (state->weapons[weapon_id].owned_count != 0U) {
            if (Player_GetWeaponConfig((s32)weapon_id)->ammo_type == ammo_type) {
                return 1;
            }
        }
    }
    return 0;
}
