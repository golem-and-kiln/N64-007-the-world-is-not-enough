#include "recomp.h"
#include "mods/twine_gameplay_mods.h"
#include "cJSON.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

extern "C" {
void Player_UpdateWeaponScale(uint8_t *rdram, recomp_context *ctx);
void Player_ResetWeaponScale(uint8_t *rdram, recomp_context *ctx);
void Player_CancelReloadAndEquip(uint8_t *rdram, recomp_context *ctx);
void Sfx_PlayUiSound(uint8_t *rdram, recomp_context *ctx);
}

enum TwineModBit : uint32_t {
    TWINE_MOD_BIT_DISABLE_AUTO_AIM       = (1u << 0),
    TWINE_MOD_BIT_SCOPED_DEFAULT_ZOOM    = (1u << 1),
    TWINE_MOD_BIT_MOVE_WHILE_AIMING      = (1u << 2),
    TWINE_MOD_BIT_DISABLE_AUTO_LEVEL     = (1u << 3),
    TWINE_MOD_BIT_SPLIT_USE_RELOAD       = (1u << 4),
    TWINE_MOD_BIT_DEDICATED_EQUIP_CYCLE  = (1u << 5),
    TWINE_MOD_BIT_PAUSE_OBJECTIVES_KEY   = (1u << 6),
};

static std::atomic<int> g_force_vanilla{0};
static std::atomic<int> g_cli_mode{0}; /* 0=settings, 1=vanilla, 2=modded */
static std::atomic<int> g_session_is_vanilla{0};
static std::atomic<uint32_t> g_active_mask{0x7Fu};
static TwineGameplayModSettings g_saved_cfg{};
static TwineGameplayModSettings g_boot_cfg{};
static std::vector<TwineDiscoveredModInfo> g_discovered_mods;
static bool g_mods_latched = false;

static int ascii_icmp(const char *a, const char *b) {
    if (!a) a = "";
    if (!b) b = "";
    while (*a && *b) {
        unsigned char ca = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*a)));
        unsigned char cb = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(*b)));
        if (ca != cb) return static_cast<int>(ca) - static_cast<int>(cb);
        a++;
        b++;
    }
    return static_cast<int>(std::tolower(static_cast<unsigned char>(*a)))
         - static_cast<int>(std::tolower(static_cast<unsigned char>(*b)));
}

static bool ascii_ieq(const char *a, const char *b) {
    return ascii_icmp(a, b) == 0;
}

static uint32_t bit_for_mod_id(const char *id) {
    if (!id || !id[0]) return 0u;
    if (ascii_ieq(id, "disable_auto_aim")) return TWINE_MOD_BIT_DISABLE_AUTO_AIM;
    if (ascii_ieq(id, "scoped_weapon_default_zoom")) return TWINE_MOD_BIT_SCOPED_DEFAULT_ZOOM;
    if (ascii_ieq(id, "move_while_aiming")) return TWINE_MOD_BIT_MOVE_WHILE_AIMING;
    if (ascii_ieq(id, "disable_default_auto_level")) return TWINE_MOD_BIT_DISABLE_AUTO_LEVEL;
    if (ascii_ieq(id, "split_use_and_reload")) return TWINE_MOD_BIT_SPLIT_USE_RELOAD;
    if (ascii_ieq(id, "dedicated_equipment_cycling")) return TWINE_MOD_BIT_DEDICATED_EQUIP_CYCLE;
    if (ascii_ieq(id, "pause_objectives_hotkey")) return TWINE_MOD_BIT_PAUSE_OBJECTIVES_KEY;
    return 0u;
}

static bool legacy_flag_for_id(const TwineGameplayModSettings &cfg, const char *id) {
    if (!id || !id[0]) return true;
    if (ascii_ieq(id, "disable_auto_aim")) return cfg.disable_auto_aim;
    if (ascii_ieq(id, "scoped_weapon_default_zoom")) return cfg.scoped_weapon_default_zoom;
    if (ascii_ieq(id, "move_while_aiming")) return cfg.move_while_aiming;
    if (ascii_ieq(id, "disable_default_auto_level")) return cfg.disable_default_auto_level;
    if (ascii_ieq(id, "split_use_and_reload")) return cfg.split_use_and_reload;
    if (ascii_ieq(id, "dedicated_equipment_cycling")) return cfg.dedicated_equipment_cycling;
    if (ascii_ieq(id, "pause_objectives_hotkey")) return cfg.pause_objectives_hotkey;
    return true;
}

static uint32_t compute_active_mask(const TwineGameplayModSettings &cfg, int force_vanilla) {
    (void)force_vanilla;
    if (!g_discovered_mods.empty()) {
        uint32_t mask = 0u;
        for (const TwineDiscoveredModInfo &m : g_discovered_mods) {
            if (m.active_in_session) {
                mask |= bit_for_mod_id(m.id);
            }
        }
        return mask;
    }
    uint32_t mask = 0u;
    if (cfg.disable_auto_aim)            mask |= TWINE_MOD_BIT_DISABLE_AUTO_AIM;
    if (cfg.scoped_weapon_default_zoom)  mask |= TWINE_MOD_BIT_SCOPED_DEFAULT_ZOOM;
    if (cfg.move_while_aiming)           mask |= TWINE_MOD_BIT_MOVE_WHILE_AIMING;
    if (cfg.disable_default_auto_level)  mask |= TWINE_MOD_BIT_DISABLE_AUTO_LEVEL;
    if (cfg.split_use_and_reload)        mask |= TWINE_MOD_BIT_SPLIT_USE_RELOAD;
    if (cfg.dedicated_equipment_cycling) mask |= TWINE_MOD_BIT_DEDICATED_EQUIP_CYCLE;
    if (cfg.pause_objectives_hotkey)     mask |= TWINE_MOD_BIT_PAUSE_OBJECTIVES_KEY;
    return mask;
}

static inline bool mod_bit_active(uint32_t bit) {
    return (g_active_mask.load(std::memory_order_relaxed) & bit) != 0u;
}

static inline float read_rdram_f32(uint8_t *rdram, int32_t addr) {
    uint32_t bits = static_cast<uint32_t>(MEM_W(addr, 0));
    float val = 0.0f;
    std::memcpy(&val, &bits, sizeof(float));
    return val;
}

static inline void write_rdram_f32(uint8_t *rdram, int32_t addr, float val) {
    uint32_t bits = 0u;
    std::memcpy(&bits, &val, sizeof(uint32_t));
    MEM_W(addr, 0) = static_cast<int32_t>(bits);
}

static bool is_viewmodel_switch_ready(uint8_t *rdram, uint32_t state) {
    uint32_t vm = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(state + 0xA8u), 0));
    if (vm < 0x80000000u || vm >= 0x80800000u) return false;
    int16_t vm_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(vm + 0x7Au), 0));
    return vm_state == 0 || vm_state == 2 || vm_state == 4 || vm_state == 8;
}

static void play_ui_sound_scratch(uint8_t *rdram, const recomp_context *ctx, int32_t sfx_id) {
    recomp_context scratch = *ctx;
    scratch.r4 = static_cast<gpr>(sfx_id);
    scratch.r29 = ctx->r29 - 0x40;
    Sfx_PlayUiSound(rdram, &scratch);
}

static void update_equipped_slot_index(uint8_t *rdram, uint32_t state_ptr, int8_t weapon_id) {
    constexpr int32_t kWeaponSlotTable = static_cast<int32_t>(0x800C4486u);
    MEM_H(static_cast<int32_t>(state_ptr + 0x174u), 0) = 0;
    for (int i = 0; i < 0x1E; i++) {
        int16_t table_id = static_cast<int16_t>(MEM_H(kWeaponSlotTable + i * 0x10, 0));
        if (table_id == static_cast<int16_t>(weapon_id)) {
            MEM_H(static_cast<int32_t>(state_ptr + 0x174u), 0) = static_cast<uint16_t>(i);
        }
    }
}

extern "C" {

int TwineMods_IsCompiledIn(void) {
    return 1;
}

void TwineMods_SetForceVanilla(int force_vanilla) {
    (void)force_vanilla;
    g_force_vanilla.store(0, std::memory_order_relaxed);
    g_cli_mode.store(0, std::memory_order_relaxed);
    g_session_is_vanilla.store(0, std::memory_order_relaxed);
}

int TwineMods_IsForceVanilla(void) {
    return 0;
}

int TwineMods_IsFolderDisabledInSettings(const TwineGameplayModSettings *cfg, const char *folder_name) {
    if (!cfg || !folder_name || !folder_name[0]) return 0;
    int cnt = cfg->disabled_mod_folder_count;
    if (cnt > TWINE_MAX_DISABLED_MOD_FOLDERS) cnt = TWINE_MAX_DISABLED_MOD_FOLDERS;
    for (int i = 0; i < cnt; i++) {
        if (ascii_ieq(cfg->disabled_mod_folders[i], folder_name)) {
            return 1;
        }
    }
    return 0;
}

void TwineMods_SetFolderDisabledInSettings(TwineGameplayModSettings *cfg, const char *folder_name, int disabled) {
    if (!cfg || !folder_name || !folder_name[0]) return;
    int cnt = cfg->disabled_mod_folder_count;
    if (cnt < 0) cnt = 0;
    if (cnt > TWINE_MAX_DISABLED_MOD_FOLDERS) cnt = TWINE_MAX_DISABLED_MOD_FOLDERS;

    int write = 0;
    for (int i = 0; i < cnt; i++) {
        if (!ascii_ieq(cfg->disabled_mod_folders[i], folder_name)) {
            if (write != i) {
                std::snprintf(cfg->disabled_mod_folders[write],
                              sizeof(cfg->disabled_mod_folders[write]),
                              "%s", cfg->disabled_mod_folders[i]);
            }
            write++;
        }
    }
    if (disabled && write < TWINE_MAX_DISABLED_MOD_FOLDERS) {
        std::snprintf(cfg->disabled_mod_folders[write],
                      sizeof(cfg->disabled_mod_folders[write]),
                      "%s", folder_name);
        write++;
    }
    cfg->disabled_mod_folder_count = write;

    for (const TwineDiscoveredModInfo &m : g_discovered_mods) {
        if (ascii_ieq(m.folder_name, folder_name)) {
            bool en = (disabled == 0);
            if (ascii_ieq(m.id, "disable_auto_aim")) cfg->disable_auto_aim = en;
            else if (ascii_ieq(m.id, "scoped_weapon_default_zoom")) cfg->scoped_weapon_default_zoom = en;
            else if (ascii_ieq(m.id, "move_while_aiming")) cfg->move_while_aiming = en;
            else if (ascii_ieq(m.id, "disable_default_auto_level")) cfg->disable_default_auto_level = en;
            else if (ascii_ieq(m.id, "split_use_and_reload")) cfg->split_use_and_reload = en;
            else if (ascii_ieq(m.id, "dedicated_equipment_cycling")) cfg->dedicated_equipment_cycling = en;
            else if (ascii_ieq(m.id, "pause_objectives_hotkey")) cfg->pause_objectives_hotkey = en;
            break;
        }
    }
}

void TwineMods_Init(const char *port_root, const TwineGameplayModSettings *cfg, int cli_mode) {
    (void)cli_mode;
    g_discovered_mods.clear();
    if (cfg) {
        g_saved_cfg = *cfg;
        g_saved_cfg.enabled = true;
        g_boot_cfg = g_saved_cfg;
    } else {
        std::memset(&g_saved_cfg, 0, sizeof(g_saved_cfg));
        g_saved_cfg.enabled = true;
        g_boot_cfg = g_saved_cfg;
    }

    g_cli_mode.store(0, std::memory_order_relaxed);
    g_force_vanilla.store(0, std::memory_order_relaxed);
    const bool session_vanilla = false;
    g_session_is_vanilla.store(0, std::memory_order_relaxed);

    namespace fs = std::filesystem;
    if (port_root && port_root[0]) {
        std::error_code ec;
        fs::path mods_root = fs::path(port_root) / "mods";
        if (fs::exists(mods_root, ec) && fs::is_directory(mods_root, ec)) {
            std::vector<fs::path> subdirs;
            for (const fs::directory_entry &de : fs::directory_iterator(mods_root, ec)) {
                if (!de.is_directory(ec)) continue;
                std::string fname = de.path().filename().string();
                if (fname.empty() || fname[0] == '.' || fname[0] == '_') continue;
                subdirs.push_back(de.path());
            }
            /* Strictly A -> Z alphabetical load order so Z_modname loads last */
            std::sort(subdirs.begin(), subdirs.end(), [](const fs::path &a, const fs::path &b) {
                return ascii_icmp(a.filename().string().c_str(), b.filename().string().c_str()) < 0;
            });

            int order = 0;
            uint32_t mask = 0u;
            for (const fs::path &dir : subdirs) {
                if (g_discovered_mods.size() >= TWINE_MAX_DISCOVERED_MODS) break;
                order++;
                std::string fname = dir.filename().string();

                TwineDiscoveredModInfo info{};
                info.load_order = order;
                std::snprintf(info.folder_name, sizeof(info.folder_name), "%s", fname.c_str());
                std::snprintf(info.id, sizeof(info.id), "%s", fname.c_str());
                std::snprintf(info.name, sizeof(info.name), "%s", fname.c_str());
                std::snprintf(info.source, sizeof(info.source), "%s", "custom");
                info.default_enabled = true;

                std::string entry_dll;
                std::string overrides_rel = "overrides";
                fs::path mf = dir / "mod.json";
                if (fs::exists(mf, ec)) {
                    std::ifstream ifs(mf, std::ios::binary);
                    if (ifs.is_open()) {
                        std::ostringstream oss;
                        oss << ifs.rdbuf();
                        std::string raw = oss.str();
                        cJSON *mj = cJSON_Parse(raw.c_str());
                        if (mj) {
                            const cJSON *v;
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "id")) && v->valuestring && v->valuestring[0]) {
                                std::snprintf(info.id, sizeof(info.id), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "name")) && v->valuestring && v->valuestring[0]) {
                                std::snprintf(info.name, sizeof(info.name), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "category")) && v->valuestring && v->valuestring[0]) {
                                std::snprintf(info.category, sizeof(info.category), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "source")) && v->valuestring && v->valuestring[0]) {
                                std::snprintf(info.source, sizeof(info.source), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "vanilla_behavior")) && v->valuestring) {
                                std::snprintf(info.vanilla_behavior, sizeof(info.vanilla_behavior), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "modded_behavior")) && v->valuestring) {
                                std::snprintf(info.modded_behavior, sizeof(info.modded_behavior), "%s", v->valuestring);
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "overrides_dir")) && v->valuestring && v->valuestring[0]) {
                                overrides_rel = v->valuestring;
                            }
                            if (cJSON_IsString(v = cJSON_GetObjectItemCaseSensitive(mj, "entry_dll")) && v->valuestring && v->valuestring[0]) {
                                entry_dll = v->valuestring;
                            }
                            if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(mj, "default_enabled"))) {
                                info.default_enabled = cJSON_IsTrue(v);
                            }
                            cJSON_Delete(mj);
                        }
                    }
                }

                fs::path ov_dir = dir / overrides_rel;
                if (fs::exists(ov_dir, ec) && fs::is_directory(ov_dir, ec)) {
                    std::snprintf(info.overrides_dir, sizeof(info.overrides_dir), "%s", ov_dir.string().c_str());
                }

                bool folder_disabled = TwineMods_IsFolderDisabledInSettings(&g_boot_cfg, info.folder_name) != 0;
                bool legacy_ok = legacy_flag_for_id(g_boot_cfg, info.id);
                bool enabled = !session_vanilla && !folder_disabled && (info.default_enabled && legacy_ok);
                info.active_in_session = enabled;

                if (enabled) {
                    mask |= bit_for_mod_id(info.id);
#ifdef _WIN32
                    if (!entry_dll.empty()) {
                        fs::path dll_path = dir / entry_dll;
                        if (fs::exists(dll_path, ec)) {
                            HMODULE hmod = LoadLibraryA(dll_path.string().c_str());
                            if (!hmod) {
                                std::fprintf(stderr, "[Mods] WARN: Failed to load %s\n", dll_path.string().c_str());
                            }
                        }
                    }
#endif
                }

                g_discovered_mods.push_back(info);
            }

            std::fprintf(stdout, "[Mods] Discovered %zu siloed folder(s) in mods/ (A->Z load order):\n",
                         g_discovered_mods.size());
            for (const TwineDiscoveredModInfo &dm : g_discovered_mods) {
                std::fprintf(stdout, "[Mods]   #%d mods/%s/ (%s) [%s]\n",
                             dm.load_order, dm.folder_name, dm.id,
                             dm.active_in_session ? "ACTIVE" : "DISABLED");
            }
            g_active_mask.store(mask, std::memory_order_relaxed);
            g_mods_latched = true;
            return;
        }
    }

    g_active_mask.store(session_vanilla ? 0u : compute_active_mask(g_boot_cfg, 0), std::memory_order_relaxed);
    g_mods_latched = true;
}

int TwineMods_GetSessionIsVanilla(void) {
    return g_session_is_vanilla.load(std::memory_order_relaxed);
}

int TwineMods_GetDiscoveredCount(void) {
    return static_cast<int>(g_discovered_mods.size());
}

int TwineMods_GetDiscovered(int index, TwineDiscoveredModInfo *out_info) {
    if (!out_info || index < 0 || static_cast<size_t>(index) >= g_discovered_mods.size()) {
        return 0;
    }
    *out_info = g_discovered_mods[static_cast<size_t>(index)];
    return 1;
}

int TwineMods_HasPendingReload(const TwineGameplayModSettings *pending_cfg, int pending_is_vanilla) {
    (void)pending_is_vanilla;
    if (!pending_cfg) return 0;
    for (const TwineDiscoveredModInfo &dm : g_discovered_mods) {
        bool want_enabled = !TwineMods_IsFolderDisabledInSettings(pending_cfg, dm.folder_name);
        if (want_enabled != dm.active_in_session) {
            return 1;
        }
    }
    return 0;
}

void TwineMods_ApplyConfig(const TwineGameplayModSettings *cfg) {
    if (!cfg) return;
    g_saved_cfg = *cfg;
    if (!g_mods_latched) {
        int fv = g_force_vanilla.load(std::memory_order_relaxed);
        g_active_mask.store(compute_active_mask(g_saved_cfg, fv), std::memory_order_relaxed);
    }
}

void TwineMods_GetConfig(TwineGameplayModSettings *out_cfg) {
    if (!out_cfg) return;
    *out_cfg = g_saved_cfg;
}

int TwineMods_IsAnyActive(void) {
    return g_active_mask.load(std::memory_order_relaxed) != 0u ? 1 : 0;
}

int TwineMods_ActiveCount(void) {
    if (!g_discovered_mods.empty()) {
        int c = 0;
        for (const TwineDiscoveredModInfo &dm : g_discovered_mods) {
            if (dm.active_in_session) c++;
        }
        return c;
    }
    uint32_t m = g_active_mask.load(std::memory_order_relaxed);
    int c = 0;
    for (int i = 0; i < 7; i++) {
        if ((m & (1u << i)) != 0u) c++;
    }
    return c;
}

int TwineMods_TotalCount(void) {
    if (!g_discovered_mods.empty()) {
        return static_cast<int>(g_discovered_mods.size());
    }
    return 7;
}

int TwineMods_IsDisableAutoAimActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_AIM) ? 1 : 0;
}

int TwineMods_IsScopedDefaultZoomActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_SCOPED_DEFAULT_ZOOM) ? 1 : 0;
}

int TwineMods_IsMoveWhileAimingActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_MOVE_WHILE_AIMING) ? 1 : 0;
}

int TwineMods_IsDisableDefaultAutoLevelActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_LEVEL) ? 1 : 0;
}

int TwineMods_IsSplitUseReloadActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_SPLIT_USE_RELOAD) ? 1 : 0;
}

int TwineMods_IsDedicatedEquipmentCycleActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_DEDICATED_EQUIP_CYCLE) ? 1 : 0;
}

int TwineMods_IsPauseObjectivesHotkeyActive(void) {
    return mod_bit_active(TWINE_MOD_BIT_PAUSE_OBJECTIVES_KEY) ? 1 : 0;
}

void twine_mod_on_profile_reset(uint8_t *rdram) {
    if (!rdram) return;
    const bool no_auto_aim = mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_AIM);
    const bool no_auto_lvl = mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_LEVEL);
    if (!no_auto_aim && !no_auto_lvl) return;

    constexpr int32_t kPlayerSaveRecordsBase = static_cast<int32_t>(0x80115088u);
    constexpr int32_t kPlayerSaveRecordStride = 0xA0;
    for (int i = 0; i < 4; i++) {
        int32_t rec = kPlayerSaveRecordsBase + i * kPlayerSaveRecordStride;
        if (no_auto_aim) {
            MEM_B(rec + 0x01, 0) = 0u; /* Auto Aim -> Off */
        }
        if (no_auto_lvl) {
            MEM_B(rec + 0x04, 0) = 0u; /* Look Ahead -> Off */
            MEM_B(rec + 0x07, 0) = 0u; /* Auto Level -> Off */
        }
    }
}

void twine_mod_on_fps_tick(uint8_t *rdram) {
    const bool no_auto_aim = mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_AIM);
    const bool no_auto_lvl = mod_bit_active(TWINE_MOD_BIT_DISABLE_AUTO_LEVEL);
    if (!rdram || (!no_auto_aim && !no_auto_lvl)) return;

    constexpr int32_t kPlayerSaveRecordsBase = static_cast<int32_t>(0x80115088u);
    constexpr int32_t kPlayerSaveRecordStride = 0xA0;
    for (int i = 0; i < 4; i++) {
        int32_t rec = kPlayerSaveRecordsBase + i * kPlayerSaveRecordStride;
        if (no_auto_aim) {
            MEM_B(rec + 0x01, 0) = 0u;
        }
        if (no_auto_lvl) {
            MEM_B(rec + 0x04, 0) = 0u;
            MEM_B(rec + 0x07, 0) = 0u;
        }
    }
}

void twine_mod_seed_scoped_weapon_zoom(uint8_t *rdram, uint32_t actor, uint32_t state, int8_t cur_wpn, int aiming) {
    if (!rdram || !mod_bit_active(TWINE_MOD_BIT_SCOPED_DEFAULT_ZOOM)) return;

    constexpr uint32_t kWeaponCfgBase = 0x800C469Cu;
    constexpr float kUnscopedGunAdsZoom = 1.25f;

    for (uint32_t wid = 1u; wid < 0x3Bu; wid++) {
        if (wid == 0x24u || (wid >= 0x28u && wid != 0x39u)) continue; /* Watch Grapple + non-gun gadgets */
        float max_zoom = read_rdram_f32(rdram, static_cast<int32_t>(kWeaponCfgBase + wid * 0xE8u + 0x70u));
        if (max_zoom > 1.05f && max_zoom <= 10.0f) {
            int32_t slot_zoom_addr = static_cast<int32_t>(state + 0x200u + wid * 8u);
            float saved_zoom = read_rdram_f32(rdram, slot_zoom_addr);
            if (saved_zoom < 1.0f) {
                float def_zoom = std::clamp(1.0f + (max_zoom - 1.0f) * 0.5f, kUnscopedGunAdsZoom, max_zoom);
                write_rdram_f32(rdram, slot_zoom_addr, def_zoom);
            }
        }
    }

    static bool s_prev_aiming = false;
    static int8_t s_prev_wpn = -1;
    int16_t weapon_state = (actor >= 0x80000000u && actor < 0x80800000u)
                               ? static_cast<int16_t>(MEM_H(static_cast<int32_t>(actor + 0x7Cu), 0))
                               : 0;

    if (aiming && weapon_state != 2 && weapon_state != 5 && cur_wpn >= 1 && cur_wpn < 0x3B) {
        uint32_t wid = static_cast<uint32_t>(cur_wpn);
        uint32_t beh = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(kWeaponCfgBase + wid * 0xE8u + 0x60u), 0));
        float max_zoom = read_rdram_f32(rdram, static_cast<int32_t>(kWeaponCfgBase + wid * 0xE8u + 0x70u));

        if ((beh & 0x2000u) != 0u && max_zoom <= 1.05f) {
            write_rdram_f32(rdram, static_cast<int32_t>(state + 0x44u), kUnscopedGunAdsZoom);
            write_rdram_f32(rdram, static_cast<int32_t>(state + 0x40u), kUnscopedGunAdsZoom);
        } else if (wid != 0x24u && (wid < 0x28u || wid == 0x39u) && max_zoom > 1.05f && max_zoom <= 10.0f) {
            if (!s_prev_aiming || cur_wpn != s_prev_wpn) {
                if (read_rdram_f32(rdram, static_cast<int32_t>(state + 0x40u)) <= 1.05f) {
                    float saved_zoom = read_rdram_f32(rdram, static_cast<int32_t>(state + 0x200u + wid * 8u));
                    float def_zoom = std::clamp(1.0f + (max_zoom - 1.0f) * 0.5f, kUnscopedGunAdsZoom, max_zoom);
                    float apply_zoom = (saved_zoom > 1.05f && saved_zoom <= max_zoom) ? saved_zoom : def_zoom;
                    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x40u), apply_zoom);
                }
            }
        }
    }

    s_prev_aiming = (aiming != 0);
    s_prev_wpn = cur_wpn;
}

void twine_mod_apply_pause_objectives_page(uint8_t *rdram, int *pending_objectives_open) {
    if (!rdram || !pending_objectives_open || !*pending_objectives_open) return;
    if (mod_bit_active(TWINE_MOD_BIT_PAUSE_OBJECTIVES_KEY)) {
        if (MEM_BU(static_cast<int32_t>(0x80102EDDu), 0) == 1) {
            MEM_B(static_cast<int32_t>(0x80102EDEu), 0) = 7; /* Pause Menu Objectives page */
        }
    }
    *pending_objectives_open = 0;
}

void twine_mod_handle_equipment_cycle(uint8_t *rdram,
                                      recomp_context *ctx,
                                      uint32_t actor,
                                      uint32_t rig,
                                      uint32_t state,
                                      int8_t cur_wpn,
                                      int8_t pend_wpn,
                                      int *pending_gadget_delta,
                                      int8_t *last_gadget_id) {
    if (!rdram || !ctx || !pending_gadget_delta || !last_gadget_id) return;
    if (!mod_bit_active(TWINE_MOD_BIT_DEDICATED_EQUIP_CYCLE)) {
        *pending_gadget_delta = 0;
        return;
    }

    if (cur_wpn >= 0x28 && cur_wpn < 55) {
        *last_gadget_id = cur_wpn;
    } else if (cur_wpn > 0 && cur_wpn < 0x28) {
        MEM_H(static_cast<int32_t>(state + 0x134u), 0) = static_cast<uint16_t>(cur_wpn);
    }

    if (*pending_gadget_delta == 0) return;
    int dir = *pending_gadget_delta;
    *pending_gadget_delta = 0;
    if (!is_viewmodel_switch_ready(rdram, state)) return;

    constexpr int kGadgetStart = 0x28;
    constexpr int kGadgetCount = 55 - 0x28;
    int target_gadget = -1;

    if (pend_wpn < kGadgetStart) {
        if (*last_gadget_id >= kGadgetStart && *last_gadget_id < 55 &&
            MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(*last_gadget_id) * 8u), 0) != 0u) {
            target_gadget = *last_gadget_id;
        } else {
            for (int cand = kGadgetStart; cand < 55; cand++) {
                if (MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(cand) * 8u), 0) != 0u) {
                    target_gadget = cand;
                    break;
                }
            }
        }
        if (target_gadget >= kGadgetStart) {
            MEM_H(static_cast<int32_t>(state + 0x134u), 0) = static_cast<uint16_t>(cur_wpn);
            MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = static_cast<uint8_t>(cur_wpn);
            MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = static_cast<uint8_t>(target_gadget);
            *last_gadget_id = static_cast<int8_t>(target_gadget);
            play_ui_sound_scratch(rdram, ctx, 0x118);
            recomp_context scratch = *ctx;
            scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
            scratch.r29 = ctx->r29 - 0x40;
            Player_UpdateWeaponScale(rdram, &scratch);
            update_equipped_slot_index(rdram, state, static_cast<int8_t>(target_gadget));
        } else {
            play_ui_sound_scratch(rdram, ctx, 0xEC);
        }
    } else {
        for (int step = 1; step <= kGadgetCount; step++) {
            int offset = ((pend_wpn - kGadgetStart) + dir * step) % kGadgetCount;
            if (offset < 0) offset += kGadgetCount;
            int cand = kGadgetStart + offset;
            if (MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(cand) * 8u), 0) != 0u) {
                target_gadget = cand;
                break;
            }
        }
        if (target_gadget >= kGadgetStart && target_gadget != pend_wpn) {
            MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = static_cast<uint8_t>(cur_wpn);
            MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = static_cast<uint8_t>(target_gadget);
            *last_gadget_id = static_cast<int8_t>(target_gadget);
            play_ui_sound_scratch(rdram, ctx, 0x118);
            recomp_context scratch = *ctx;
            scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
            scratch.r29 = ctx->r29 - 0x40;
            Player_UpdateWeaponScale(rdram, &scratch);
            update_equipped_slot_index(rdram, state, static_cast<int8_t>(target_gadget));
        } else {
            play_ui_sound_scratch(rdram, ctx, 0xEC);
        }
    }
}

void twine_mod_handle_weapon_equipment_swap(uint8_t *rdram,
                                            recomp_context *ctx,
                                            uint32_t actor,
                                            uint32_t rig,
                                            uint32_t state,
                                            int8_t cur_wpn,
                                            int8_t pend_wpn,
                                            int *pending_swap_toggle,
                                            int8_t *last_gadget_id) {
    if (!rdram || !ctx || !pending_swap_toggle || !last_gadget_id) return;
    if (!*pending_swap_toggle) return;
    *pending_swap_toggle = 0;

    if (!is_viewmodel_switch_ready(rdram, state)) return;

    constexpr int kGadgetStart = 0x28;
    constexpr int kMaxSelectable = 55;

    if (pend_wpn < kGadgetStart) {
        int target_gadget = -1;
        if (*last_gadget_id >= kGadgetStart && *last_gadget_id < kMaxSelectable &&
            MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(*last_gadget_id) * 8u), 0) != 0u) {
            target_gadget = *last_gadget_id;
        } else {
            for (int cand = kGadgetStart; cand < kMaxSelectable; cand++) {
                if (MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(cand) * 8u), 0) != 0u) {
                    target_gadget = cand;
                    break;
                }
            }
        }
        if (target_gadget >= kGadgetStart) {
            MEM_H(static_cast<int32_t>(state + 0x134u), 0) = static_cast<uint16_t>(cur_wpn);
            MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = static_cast<uint8_t>(cur_wpn);
            MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = static_cast<uint8_t>(target_gadget);
            *last_gadget_id = static_cast<int8_t>(target_gadget);
            play_ui_sound_scratch(rdram, ctx, 0x118);
            recomp_context scratch = *ctx;
            scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
            scratch.r29 = ctx->r29 - 0x40;
            Player_UpdateWeaponScale(rdram, &scratch);
            update_equipped_slot_index(rdram, state, static_cast<int8_t>(target_gadget));
        } else {
            play_ui_sound_scratch(rdram, ctx, 0xEC);
        }
    } else {
        *last_gadget_id = cur_wpn;
        int8_t saved = static_cast<int8_t>(MEM_HU(static_cast<int32_t>(state + 0x134u), 0));
        int target_wpn = -1;
        if (saved >= 0 && saved < kGadgetStart &&
            (saved == 0 || MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(saved) * 8u), 0) != 0u)) {
            target_wpn = saved;
        } else {
            for (int cand = 1; cand < kGadgetStart; cand++) {
                if (MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(cand) * 8u), 0) != 0u) {
                    target_wpn = cand;
                    break;
                }
            }
            if (target_wpn < 0) target_wpn = 0;
        }
        MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = static_cast<uint8_t>(cur_wpn);
        MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = static_cast<uint8_t>(target_wpn);
        play_ui_sound_scratch(rdram, ctx, 0x118);
        recomp_context scratch = *ctx;
        scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
        scratch.r29 = ctx->r29 - 0x40;
        Player_UpdateWeaponScale(rdram, &scratch);
        update_equipped_slot_index(rdram, state, static_cast<int8_t>(target_wpn));
    }
}

void twine_mod_handle_quick_punch(uint8_t *rdram,
                                  recomp_context *ctx,
                                  uint32_t actor,
                                  uint32_t rig,
                                  uint32_t state,
                                  int8_t cur_wpn,
                                  int8_t pend_wpn,
                                  int *pending_punch,
                                  int manual_switch_requested,
                                  TwineQuickPunchState *qp) {
    if (!rdram || !ctx || !pending_punch || !qp) return;

    uint32_t viewmodel = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(state + 0xA8u), 0));
    if (viewmodel < 0x80000000u || viewmodel >= 0x80800000u) {
        *pending_punch = 0;
        *qp = {};
        return;
    }

    int16_t vm_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(viewmodel + 0x7Au), 0));
    int16_t action_mode = static_cast<int16_t>(MEM_H(static_cast<int32_t>(actor + 0x7Cu), 0));
    if (action_mode == 2 || action_mode == 5 || action_mode == 10 || vm_state == 10 || vm_state == 11) {
        *pending_punch = 0;
        if (qp->phase != 0) *qp = {};
        return;
    }

    if (qp->phase == 2) {
        if (manual_switch_requested) {
            *qp = {};
            *pending_punch = 0;
            return;
        }
        if (cur_wpn != 0) {
            *qp = {};
            return;
        }
        qp->ticks++;
        if (vm_state == 6 || vm_state == 7 || vm_state == 9) {
            qp->seen_swing_anim = 1;
        }
        if (*pending_punch != 0 && (vm_state == 0 || vm_state == 7)) {
            *pending_punch = 0;
            MEM_H(static_cast<int32_t>(state + 0x176u), 0) = static_cast<uint16_t>(static_cast<int16_t>(-1));
            MEM_H(static_cast<int32_t>(state + 0x178u), 0) = 0u;
            MEM_W(static_cast<int32_t>(state + 0x10u), 0) = 0u;
            qp->phase = 1;
            qp->ticks = 0;
            qp->seen_swing_anim = 0;
            return;
        }
        bool done = (qp->seen_swing_anim && vm_state == 0) ||
                    (qp->ticks >= 40) ||
                    (!qp->seen_swing_anim && qp->ticks >= 15);
        if (done) {
            int8_t ret_wpn = qp->return_wpn;
            if (ret_wpn > 0 && ret_wpn < 55 &&
                MEM_BU(static_cast<int32_t>(state + 0x1FCu + static_cast<uint32_t>(ret_wpn) * 8u), 0) != 0u) {
                MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = 0u;
                MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = static_cast<uint8_t>(ret_wpn);
                recomp_context scratch = *ctx;
                scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
                scratch.r29 = ctx->r29 - 0x40;
                Player_UpdateWeaponScale(rdram, &scratch);
                update_equipped_slot_index(rdram, state, ret_wpn);
            }
            *qp = {};
        }
        return;
    }

    if (qp->phase == 1) {
        *pending_punch = 0;
        return;
    }

    if (*pending_punch != 0) {
        *pending_punch = 0;
        if (cur_wpn == 0 && pend_wpn == 0) {
            return;
        }
        int8_t ret_wpn = (pend_wpn > 0 && pend_wpn < 55) ? pend_wpn : cur_wpn;
        MEM_B(static_cast<int32_t>(state + 0x1FCu), 0) = 1u; /* Ensure Fists (0) unlocked */

        /* Cancel any active ADS / scope scale */
        MEM_H(static_cast<int32_t>(rig + 0x0Cu), 0) =
            static_cast<uint16_t>(MEM_HU(static_cast<int32_t>(rig + 0x0Cu), 0) & ~1u);
        {
            recomp_context scratch = *ctx;
            scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
            scratch.r29 = ctx->r29 - 0x40;
            Player_ResetWeaponScale(rdram, &scratch);
        }

        /* Immediately swap viewmodel to Fists (0) without overwriting saved_weapon_slot (state + 0x134) */
        MEM_B(static_cast<int32_t>(rig + 0x10u), 0) = static_cast<uint8_t>(cur_wpn);
        MEM_B(static_cast<int32_t>(rig + 0x0Eu), 0) = 0u;
        MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0) = 0u;
        MEM_H(static_cast<int32_t>(state + 0x176u), 0) = static_cast<uint16_t>(static_cast<int16_t>(-1));
        MEM_H(static_cast<int32_t>(state + 0x178u), 0) = 0u;
        MEM_W(static_cast<int32_t>(state + 0x10u), 0) = 0u;
        MEM_H(static_cast<int32_t>(state + 0x17Au), 0) = 0u;
        {
            recomp_context scratch = *ctx;
            scratch.r4 = static_cast<gpr>(static_cast<int32_t>(actor));
            scratch.r29 = ctx->r29 - 0x40;
            Player_CancelReloadAndEquip(rdram, &scratch);
        }
        MEM_H(static_cast<int32_t>(viewmodel + 0x7Au), 0) = 0u; /* AI_VM_STATE_IDLE */

        qp->phase = 1;
        qp->return_wpn = ret_wpn;
        qp->ticks = 0;
        qp->seen_swing_anim = 0;
    }
}

void twine_mod_split_use_interact(recomp_context *ctx, int mkb_use_active, int mkb_reload_active) {
    if (!ctx || !mod_bit_active(TWINE_MOD_BIT_SPLIT_USE_RELOAD)) return;
    if (ctx->r2 != 0 && !mkb_use_active && mkb_reload_active) {
        ctx->r2 = 0;
    }
}

void twine_mod_split_use_reload(recomp_context *ctx, int mkb_use_active, int mkb_reload_active) {
    if (!ctx || !mod_bit_active(TWINE_MOD_BIT_SPLIT_USE_RELOAD)) return;
    if (ctx->r2 != 0 && !mkb_reload_active && mkb_use_active) {
        ctx->r2 = 0;
    }
}

void twine_mod_allow_move_while_aiming(recomp_context *ctx) {
    if (!ctx || !mod_bit_active(TWINE_MOD_BIT_MOVE_WHILE_AIMING)) return;
    ctx->r3 &= ~0x00010000ULL;
}

} // extern "C"
