#ifndef TWINE_GAMEPLAY_MODS_H
#define TWINE_GAMEPLAY_MODS_H

#include "port/settings.h"
#include <stdint.h>

#ifndef TWINE_ENABLE_GAMEPLAY_MODS
#define TWINE_ENABLE_GAMEPLAY_MODS 1
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define TWINE_MAX_DISCOVERED_MODS 64

typedef struct TwineDiscoveredModInfo {
    int load_order; /* 1..N strictly A -> Z by folder name */
    char folder_name[128];
    char id[128];
    char name[128];
    char category[64];
    char source[32]; /* "blueprint" or "custom" */
    char vanilla_behavior[256];
    char modded_behavior[256];
    char overrides_dir[512];
    bool default_enabled;
    bool active_in_session;
} TwineDiscoveredModInfo;

int TwineMods_IsCompiledIn(void);
void TwineMods_SetForceVanilla(int force_vanilla);
int TwineMods_IsForceVanilla(void);

/* cli_mode: 0 = use settings.json, 1 = force --vanilla, 2 = force --modded */
void TwineMods_Init(const char *port_root, const TwineGameplayModSettings *cfg, int cli_mode);
int TwineMods_GetSessionIsVanilla(void);
int TwineMods_GetDiscoveredCount(void);
int TwineMods_GetDiscovered(int index, TwineDiscoveredModInfo *out_info);
int TwineMods_IsFolderDisabledInSettings(const TwineGameplayModSettings *cfg, const char *folder_name);
void TwineMods_SetFolderDisabledInSettings(TwineGameplayModSettings *cfg, const char *folder_name, int disabled);
int TwineMods_HasPendingReload(const TwineGameplayModSettings *pending_cfg, int pending_is_vanilla);

void TwineMods_ApplyConfig(const TwineGameplayModSettings *cfg);
void TwineMods_GetConfig(TwineGameplayModSettings *out_cfg);

int TwineMods_IsAnyActive(void);
int TwineMods_ActiveCount(void);
int TwineMods_TotalCount(void);

int TwineMods_IsDisableAutoAimActive(void);
int TwineMods_IsScopedDefaultZoomActive(void);
int TwineMods_IsMoveWhileAimingActive(void);
int TwineMods_IsDisableDefaultAutoLevelActive(void);
int TwineMods_IsSplitUseReloadActive(void);
int TwineMods_IsDedicatedEquipmentCycleActive(void);
int TwineMods_IsPauseObjectivesHotkeyActive(void);

/* Non-recomp_context hooks implemented in port/mods/twine_gameplay_mods.cpp */
void twine_mod_on_profile_reset(uint8_t *rdram);
void twine_mod_on_fps_tick(uint8_t *rdram);
void twine_mod_seed_scoped_weapon_zoom(uint8_t *rdram, uint32_t actor, uint32_t state, int8_t cur_wpn, int aiming);
void twine_mod_apply_pause_objectives_page(uint8_t *rdram, int *pending_objectives_open);

#ifdef __RECOMP_H__
typedef struct TwineQuickPunchState {
    int phase;          /* 0=IDLE, 1=FIRE_EDGE_NEXT_FRAME, 2=SWINGING */
    int8_t return_wpn;  /* Weapon or gadget to restore after punch */
    int ticks;          /* Frames elapsed in current punch */
    int seen_swing_anim;/* 1 once viewmodel enters FIRE_HOLD/FIRE_LOOP/ALT_HOLD */
} TwineQuickPunchState;

void twine_mod_handle_equipment_cycle(uint8_t *rdram,
                                      recomp_context *ctx,
                                      uint32_t actor,
                                      uint32_t rig,
                                      uint32_t state,
                                      int8_t cur_wpn,
                                      int8_t pend_wpn,
                                      int *pending_gadget_delta,
                                      int8_t *last_gadget_id);
void twine_mod_handle_weapon_equipment_swap(uint8_t *rdram,
                                            recomp_context *ctx,
                                            uint32_t actor,
                                            uint32_t rig,
                                            uint32_t state,
                                            int8_t cur_wpn,
                                            int8_t pend_wpn,
                                            int *pending_swap_toggle,
                                            int8_t *last_gadget_id);
void twine_mod_handle_quick_punch(uint8_t *rdram,
                                  recomp_context *ctx,
                                  uint32_t actor,
                                  uint32_t rig,
                                  uint32_t state,
                                  int8_t cur_wpn,
                                  int8_t pend_wpn,
                                  int *pending_punch,
                                  int manual_switch_requested,
                                  TwineQuickPunchState *qp);
void twine_mod_split_use_interact(recomp_context *ctx, int mkb_use_active, int mkb_reload_active);
void twine_mod_split_use_reload(recomp_context *ctx, int mkb_use_active, int mkb_reload_active);
void twine_mod_allow_move_while_aiming(recomp_context *ctx);
#endif

#ifdef __cplusplus
}
#endif

#endif /* TWINE_GAMEPLAY_MODS_H */
