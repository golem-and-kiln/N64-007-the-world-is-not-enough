#include "recomp.h"
#include "port/controls.h"
#include "mods/twine_gameplay_mods.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>

static std::atomic<int> g_twine_widescreen{1};
static std::atomic<int> g_twine_enhanced_visuals{1};
static std::atomic<float> g_twine_fov{60.0f};
static uint32_t g_fov_saved_cam = 0u;
static float g_fov_saved_val = 60.0f;

static std::atomic<int> g_control_profile{TWINE_PROFILE_RETRO_N64};
static std::atomic<float> g_mouse_sens{1.0f};
static std::atomic<float> g_twin_stick_sens{1.0f};
static std::atomic<int> g_invert_look_x{0};
static std::atomic<int> g_invert_look_y{0};
static TwineTwinStickLookState g_twin_stick_look = {};
static std::chrono::steady_clock::time_point g_last_cam_tick{};
static bool g_cam_tick_valid = false;

static inline bool is_modern_fps_profile(int prof) {
    return prof == TWINE_PROFILE_MOUSE_KEYBOARD || prof == TWINE_PROFILE_MODERN;
}

static std::atomic<int> g_in_fps_gameplay{0};
static std::atomic<int> g_in_any_menu{0};
static std::atomic<int> g_in_cutscene{0};
static std::atomic<int> g_in_demo{0};

/* Frame state passed cleanly across hooks within a single frame */
static TwineModernInputState g_frame_modern = {};
static bool g_menu_accept_latched = false;
static bool g_menu_back_latched = false;
static int g_menu_wheel_latched = 0;
static float g_prev_menu_mouse_x = -1000.0f;
static float g_prev_menu_mouse_y = -1000.0f;
static uint32_t g_injected_menu_slots_mask = 0u;
static uint32_t g_last_modal_entries = 0u;
static int g_modal_open_ticks = 0;
static bool g_was_in_fps = false;
static bool g_was_in_cutscene = false;
static int g_cutscene_skip_grace_frames = 0;
static bool g_suppress_fire_until_release = false;
static bool g_suppress_aim_until_release = false;

static bool g_pending_objectives_open = false;
static int g_pending_gadget_delta = 0;
static int g_pending_swap_weapon_gadget = 0;
static int g_pending_punch = 0;
static int8_t g_last_gadget_id = 0x28;
static TwineQuickPunchState g_quick_punch = {};
static bool g_mkb_use_active = false;
static bool g_mkb_reload_active = false;
static bool g_mkb_auto_level_overridden = false;
static uint8_t g_saved_look_ahead_p0 = 0u;
static uint8_t g_saved_auto_level_p0 = 0u;

static bool g_prev_stat_held[0x30] = {};
static uint32_t g_prev_intro_pad_btns = 0u;
static int g_intro_skip_cooldown = 0;

struct TrackedOptionListState {
    uint32_t container_va = 0u;
    uint32_t filter_mode = 0u;
    uint32_t list_idx = 0u;
    uint32_t page_va = 0u;
    uint32_t cur_entry_va = 0u;
    int stale_ticks = 999;
};
static TrackedOptionListState g_tracked_option_list = {};

struct MenuScrollbarDragState {
    bool active = false;
    uint32_t container_va = 0u;
    uint32_t page_va = 0u;
    float grab_offset_y = 0.0f;
    int arrow_hold_dir = 0;      /* +1 = up, -1 = down, 0 = none */
    int arrow_repeat_ticks = 0;
};
static MenuScrollbarDragState g_scrollbar_drag = {};

static inline bool is_valid_rdram_va(uint32_t va) {
    return va >= 0x80000000u && va < 0x80800000u;
}

static inline float read_rdram_f32(uint8_t* rdram, int32_t addr) {
    uint32_t bits = MEM_W(addr, 0);
    float val = 0.0f;
    std::memcpy(&val, &bits, sizeof(float));
    return val;
}

static inline void write_rdram_f32(uint8_t* rdram, int32_t addr, float val) {
    uint32_t bits = 0;
    std::memcpy(&bits, &val, sizeof(uint32_t));
    MEM_W(addr, 0) = bits;
}

static void apply_container_scrollbar_drag(uint8_t* rdram,
                                           uint32_t container_va,
                                           float desired_thumb_top,
                                           float track_y0,
                                           float track_h,
                                           float thumb_h) {
    if (!rdram || !is_valid_rdram_va(container_va)) return;
    uint32_t elems = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(container_va + 0x00u), 0));
    uint8_t elem_count = MEM_BU(static_cast<int32_t>(container_va + 0x19u), 0);
    uint8_t vis_rows = MEM_BU(static_cast<int32_t>(container_va + 0x1Bu), 0);
    if (!is_valid_rdram_va(elems) || elem_count == 0u || elem_count > 64u || vis_rows == 0u) {
        return;
    }

    int total_rows = 0;
    int cum_rows_table[64] = {};
    for (uint8_t i = 0; i < elem_count; i++) {
        cum_rows_table[i] = total_rows;
        uint32_t elem = elems + static_cast<uint32_t>(i) * 0x0Cu;
        int span = std::max<int>(1, static_cast<int>(MEM_BU(static_cast<int32_t>(elem + 0x09u), 0)));
        total_rows += span;
    }
    if (total_rows <= static_cast<int>(vis_rows)) {
        return;
    }

    const int max_scroll_row = total_rows - static_cast<int>(vis_rows);
    const float max_travel = std::max<float>(1.0f, track_h - thumb_h);
    const float t = std::clamp((desired_thumb_top - track_y0) / max_travel, 0.0f, 1.0f);
    const int target_row = std::clamp<int>(
        static_cast<int>(std::lround(t * static_cast<float>(max_scroll_row))),
        0,
        max_scroll_row);

    const uint8_t wrap_or_mode = MEM_BU(static_cast<int32_t>(container_va + 0x1Eu), 0);
    if (wrap_or_mode == 0u) {
        int best_idx = 0;
        int best_dist = 0x7FFFFFFF;
        for (uint8_t i = 0; i < elem_count; i++) {
            int r = cum_rows_table[i];
            if (r > max_scroll_row) continue;
            int dist = std::abs(r - target_row);
            if (dist < best_dist || (dist == best_dist && target_row == max_scroll_row)) {
                best_dist = dist;
                best_idx = static_cast<int>(i);
            }
        }
        MEM_B(static_cast<int32_t>(container_va + 0x18u), 0) = static_cast<uint8_t>(best_idx);
        MEM_B(static_cast<int32_t>(container_va + 0x1Du), 0) = static_cast<uint8_t>(target_row);
    } else {
        MEM_B(static_cast<int32_t>(container_va + 0x1Du), 0) = static_cast<uint8_t>(target_row);
        uint8_t cur_sel = MEM_BU(static_cast<int32_t>(container_va + 0x18u), 0);
        if (cur_sel >= elem_count) cur_sel = static_cast<uint8_t>(elem_count - 1u);
        int sel_row = cum_rows_table[cur_sel];
        if (sel_row < target_row) {
            uint8_t new_sel = cur_sel;
            for (uint8_t i = 0; i < elem_count; i++) {
                if (cum_rows_table[i] >= target_row) {
                    new_sel = i;
                    break;
                }
            }
            MEM_B(static_cast<int32_t>(container_va + 0x18u), 0) = new_sel;
        } else if (sel_row >= target_row + static_cast<int>(vis_rows)) {
            uint8_t new_sel = cur_sel;
            const int end_row = target_row + static_cast<int>(vis_rows);
            for (int i = static_cast<int>(elem_count) - 1; i >= 0; i--) {
                if (cum_rows_table[i] < end_row) {
                    new_sel = static_cast<uint8_t>(i);
                    break;
                }
            }
            MEM_B(static_cast<int32_t>(container_va + 0x18u), 0) = new_sel;
        }
    }

    MEM_H(static_cast<int32_t>(container_va + 0x14u), 0) = 0; /* zero scroll_anim_y for 1:1 drag */
    write_rdram_f32(
        rdram,
        static_cast<int32_t>(container_va + 0x10u),
        std::clamp(static_cast<float>(target_row) / static_cast<float>(total_rows), 0.0f, 1.0f));
}

static inline void set_stat_slot_digital_for_player(uint8_t* rdram, int player_idx, int stat_id, bool held, bool force_edge) {
    if (player_idx < 0 || player_idx >= 4 || stat_id < 0 || stat_id >= 0x30) {
        return;
    }
    constexpr int32_t kStatsBase = static_cast<int32_t>(0x80115088u);
    int32_t slot_addr = kStatsBase + player_idx * 0xA0 + 0x0C + stat_id * 2;
    bool was_held = (player_idx == 0) ? g_prev_stat_held[stat_id] : false;
    bool edge = force_edge || (held && !was_held);

    uint8_t flags = 0;
    if (held || edge) {
        flags |= 0x01u; /* CounterA: held */
        flags |= 0x04u; /* CounterB: held trigger */
    }
    if (edge) {
        flags |= 0x02u; /* CounterC: just pressed */
        flags |= 0x10u; /* CounterD: action trigger */
    }
    MEM_B(slot_addr, 0) = flags;
    MEM_B(slot_addr + 1, 0) = 0; /* counter_slot = 0 (digital) */

    if (player_idx == 0) {
        g_prev_stat_held[stat_id] = held;
    }
}

static inline void set_stat_slot_digital(uint8_t* rdram, int stat_id, bool held, bool force_edge) {
    set_stat_slot_digital_for_player(rdram, 0, stat_id, held, force_edge);
}

static inline void clear_stat_slot(uint8_t* rdram, int stat_id) {
    constexpr int32_t kStatsBase = static_cast<int32_t>(0x80115088u);
    int32_t slot_addr = kStatsBase + 0x0C + stat_id * 2;
    MEM_B(slot_addr, 0) = 0;
    MEM_B(slot_addr + 1, 0) = 0;
    if (stat_id >= 0 && stat_id < 0x30) {
        g_prev_stat_held[stat_id] = false;
    }
}

static inline void set_stat_slot_axis(uint8_t* rdram, int stat_id, uint8_t flags, int8_t counter_slot) {
    constexpr int32_t kStatsBase = static_cast<int32_t>(0x80115088u);
    int32_t slot_addr = kStatsBase + 0x0C + stat_id * 2;
    MEM_B(slot_addr, 0) = flags;
    MEM_B(slot_addr + 1, 0) = static_cast<uint8_t>(counter_slot);
}

static void refresh_game_mode_flags(uint8_t* rdram) {
    if (!rdram) return;
    uint32_t menu_ctrl = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80109BB0u), 0));
    uint32_t menu_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80102F2Cu), 0));
    uint8_t menu_active = MEM_BU(static_cast<int32_t>(0x801002AEu), 0);
    uint8_t game_mode = MEM_BU(static_cast<int32_t>(0x800B19F0u), 0);
    uint8_t demo_mode = MEM_BU(static_cast<int32_t>(0x800CEEB0u), 0);
    uint8_t cutscene_flag = MEM_BU(static_cast<int32_t>(0x800CA338u), 0);
    uint8_t cutscene_busy = static_cast<uint8_t>(
        MEM_BU(static_cast<int32_t>(0x801002AFu), 0) |
        MEM_BU(static_cast<int32_t>(0x801002B0u), 0) |
        MEM_BU(static_cast<int32_t>(0x801002B1u), 0));
    uint8_t input_ready = MEM_BU(static_cast<int32_t>(0x80103EB0u), 0);
    uint32_t player_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x8010A500u), 0));

    bool in_menu = is_valid_rdram_va(menu_ctrl) || is_valid_rdram_va(menu_actor) || (menu_active != 0);
    bool in_cutscene = (game_mode == 5 || game_mode == 6 || game_mode == 7 || game_mode == 16 || cutscene_flag == 1);
    bool in_demo = (demo_mode != 0);
    bool player_controllable = false;
    if (is_valid_rdram_va(player_actor)) {
        int16_t lifecycle = static_cast<int16_t>(MEM_H(static_cast<int32_t>(player_actor + 0x7Au), 0));
        uint32_t actor_flags = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(player_actor + 0x58u), 0));
        uint32_t player_state = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(player_actor + 0x6Cu), 0));
        /* ACTOR_FLAG_CUTSCENE_TRACK (0x40000) -> scripted camera/cutscene, not free FPS control */
        player_controllable = (lifecycle == 1) && ((actor_flags & 0x00040000u) == 0u) && is_valid_rdram_va(player_state);
    }
    bool in_fps = !in_menu && (game_mode == 1) && (demo_mode == 0) && (cutscene_busy == 0) && (input_ready != 0) && player_controllable;

    if (!g_was_in_cutscene && in_cutscene) {
        g_cutscene_skip_grace_frames = 15; /* ~0.5s grace at 30 Hz so carry-over Start/Enter edges cannot skip a cutscene on entry */
    } else if (!in_cutscene) {
        g_cutscene_skip_grace_frames = 0;
    }
    g_was_in_cutscene = in_cutscene;

    if (!g_was_in_fps && in_fps) {
        TwineControls_FlushMouseDelta();
        TwineModernInputState peek = {};
        TwineControls_PeekModernInput(&peek);
        g_suppress_fire_until_release = peek.mouse_lmb_held;
        g_suppress_aim_until_release = peek.mouse_rmb_held;
        g_injected_menu_slots_mask = 0u;
    } else if (g_was_in_fps && !in_fps) {
        g_prev_menu_mouse_x = -1000.0f;
        g_prev_menu_mouse_y = -1000.0f;
        g_menu_accept_latched = false;
        g_menu_back_latched = false;
        g_menu_wheel_latched = 0;
    }
    g_was_in_fps = in_fps;

    g_in_any_menu.store(in_menu ? 1 : 0, std::memory_order_relaxed);
    g_in_fps_gameplay.store(in_fps ? 1 : 0, std::memory_order_relaxed);
    g_in_cutscene.store(in_cutscene ? 1 : 0, std::memory_order_relaxed);
    g_in_demo.store(in_demo ? 1 : 0, std::memory_order_relaxed);
}

static uint32_t sample_any_controller_buttons() {
    TwineN64Pad pad0{};
    TwineXboxInput xb0{};
    TwineControls_GetN64Pad(0, &pad0);
    TwineControls_GetLastXboxInput(0, &xb0);
    uint32_t mask = static_cast<uint32_t>(pad0.buttons);
    if (xb0.a)           mask |= (1u << 16);
    if (xb0.b)           mask |= (1u << 17);
    if (xb0.x)           mask |= (1u << 18);
    if (xb0.y)           mask |= (1u << 19);
    if (xb0.lb)          mask |= (1u << 20);
    if (xb0.rb)          mask |= (1u << 21);
    if (xb0.back_select) mask |= (1u << 22);
    if (xb0.start)       mask |= (1u << 23);
    if (xb0.dpad_up)     mask |= (1u << 24);
    if (xb0.dpad_down)   mask |= (1u << 25);
    if (xb0.dpad_left)   mask |= (1u << 26);
    if (xb0.dpad_right)  mask |= (1u << 27);
    if (xb0.lt >= 0.5f)  mask |= (1u << 28);
    if (xb0.rt >= 0.5f)  mask |= (1u << 29);
    return mask;
}

static bool handle_opening_intro_advance(uint8_t* rdram, const TwineModernInputState& modern, bool fresh_pad_btn) {
    if (g_intro_skip_cooldown > 0) {
        g_intro_skip_cooldown--;
    }

    uint32_t menu_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80102F2Cu), 0));
    if (!is_valid_rdram_va(menu_actor)) {
        return false;
    }

    int16_t menu_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(menu_actor + 0x7Au), 0));
    const bool want_skip = modern.menu_accept_edge || modern.menu_back_edge || modern.intro_skip_edge || fresh_pad_btn;

    /* Opening legal & logo splash screens (STAGE_MENU_STATE_PROMPT_HOLD_2..8) */
    if (menu_state >= 2 && menu_state <= 8) {
        if (want_skip && g_intro_skip_cooldown == 0) {
            MEM_H(static_cast<int32_t>(menu_actor + 0x7Cu), 0) = 0; /* duration_ticks = 0 -> StageMenu_TickPromptHold advances */
            g_intro_skip_cooldown = 6;
        }
        return true;
    }

    /* Title Screen fade-in & blinking "Press Start" (STAGE_MENU_STATE_FADE_IN) */
    if (menu_state == 13) {
        uint32_t ctrl = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80109BB0u), 0));
        if (is_valid_rdram_va(ctrl)) {
            uint32_t bg_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x20u), 0));
            if (is_valid_rdram_va(bg_actor) && MEM_HU(static_cast<int32_t>(bg_actor + 0x78u), 0) == 0x39u) {
                int16_t bg_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(bg_actor + 0x7Au), 0));
                if (bg_state == 0) {
                    if (want_skip && g_intro_skip_cooldown == 0) {
                        uint32_t ext = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(bg_actor + 0x6Cu), 0));
                        if (is_valid_rdram_va(ext)) {
                            static constexpr uint32_t kLogoOffsets[2] = {0x2Cu, 0x34u};
                            for (uint32_t ov_off : kLogoOffsets) {
                                uint32_t ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ext + ov_off), 0));
                                if (is_valid_rdram_va(ov)) {
                                    uint32_t col = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ov + 0x10u), 0));
                                    MEM_W(static_cast<int32_t>(ov + 0x10u), 0) = (col & ~0xFFu) | 0xFFu;
                                }
                            }
                        }
                        MEM_H(static_cast<int32_t>(bg_actor + 0x7Au), 0) = 5; /* TITLE_MENU_STATE_TICK_INTRO_PROMPT */
                        g_intro_skip_cooldown = 6;
                    }
                    return true;
                }
                if (bg_state == 5) {
                    if (want_skip && g_intro_skip_cooldown == 0) {
                        set_stat_slot_digital(rdram, 0x2A, false, true);
                        g_intro_skip_cooldown = 6;
                    }
                    return true;
                }
            }
        }
    }

    /* Credits screens */
    if (menu_state == 22 || menu_state == 23) {
        if ((modern.menu_accept_edge || modern.menu_back_edge) && g_intro_skip_cooldown == 0) {
            set_stat_slot_digital(rdram, 0x24, false, true);
            g_intro_skip_cooldown = 6;
        }
        return true;
    }

    return false;
}

static void measure_overlay_text_box(uint8_t* rdram, uint32_t ov, float* out_w, float* out_h);
static void apply_menu_entry_color(uint8_t* rdram, uint32_t entry_addr, uint32_t default_rgb_addr);

static bool handle_modal_popup_mouse(uint8_t* rdram, const TwineModernInputState& modern) {
    uint32_t menu_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80102F2Cu), 0));
    if (!is_valid_rdram_va(menu_actor)) {
        g_last_modal_entries = 0u;
        g_modal_open_ticks = 0;
        return false;
    }
    int16_t menu_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(menu_actor + 0x7Au), 0));
    if (menu_state != 0x18) {
        g_last_modal_entries = 0u;
        g_modal_open_ticks = 0;
        return false;
    }

    uint32_t group = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x800BF5A0u), 0));
    if (!is_valid_rdram_va(group)) {
        g_last_modal_entries = 0u;
        g_modal_open_ticks = 0;
        return false;
    }

    uint8_t done = MEM_BU(static_cast<int32_t>(group + 0x0Fu), 0);
    uint8_t count = MEM_BU(static_cast<int32_t>(group + 0x0Eu), 0);
    uint32_t entries = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(group + 0x00u), 0));
    uint32_t cur_entry = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(group + 0x04u), 0));
    if (done != 0u || count == 0u || count > 32u || !is_valid_rdram_va(entries) || !is_valid_rdram_va(cur_entry)) {
        g_last_modal_entries = 0u;
        g_modal_open_ticks = 0;
        return false;
    }

    uint32_t tick_cb = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(cur_entry + 0x04u), 0));
    if (tick_cb != 0x80022950u) { /* Menu_TickSelectionList (leave virtual keyboard 0x80018E38 untouched) */
        g_last_modal_entries = 0u;
        g_modal_open_ticks = 0;
        return false;
    }

    if (entries != g_last_modal_entries) {
        g_last_modal_entries = entries;
        g_modal_open_ticks = 0;
    }
    if (g_modal_open_ticks < 1000) {
        g_modal_open_ticks++;
    }

    const float vx = modern.mouse_ui_valid ? modern.mouse_ui_x : (modern.mouse_norm_x * 320.0f);
    const float vy = modern.mouse_ui_valid ? modern.mouse_ui_y : (modern.mouse_norm_y * 240.0f);

    struct ModalButton {
        uint32_t ent;
        uint32_t ov;
        uint32_t stat_id;
        uint32_t res;
        float x0;
        float y0;
        float x1;
        float y1;
    };
    ModalButton btns[3] = {};
    int btn_count = 0;

    uint8_t scan_limit = std::min<uint8_t>(count, 3u);
    for (uint8_t i = 0; i < scan_limit; i++) {
        uint32_t ent = entries + static_cast<uint32_t>(i) * 0x28u;
        uint16_t style_flags = MEM_HU(static_cast<int32_t>(ent + 0x0Cu), 0);
        if ((style_flags & 0x0080u) == 0u) {
            continue;
        }
        uint16_t tid = MEM_HU(static_cast<int32_t>(ent), 0);
        uint32_t ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x08u), 0));
        uint32_t stat_id = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x10u), 0));
        if (!is_valid_rdram_va(ov)) {
            if (tid == 0x301Du) {
                btns[btn_count].ent = ent;
                btns[btn_count].ov = 0u;
                btns[btn_count].stat_id = (stat_id != 0u) ? stat_id : 0x23u;
                btns[btn_count].res = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x14u), 0));
                btns[btn_count].x0 = 0.0f;
                btns[btn_count].y0 = 0.0f;
                btns[btn_count].x1 = 320.0f;
                btns[btn_count].y1 = 240.0f;
                btn_count++;
            }
            continue;
        }

        uint8_t layout_flags = MEM_BU(static_cast<int32_t>(ent + 0x1Cu), 0);
        uint16_t cx = MEM_HU(static_cast<int32_t>(ov + 0x20u), 0);
        int16_t cy = static_cast<int16_t>(MEM_H(static_cast<int32_t>(ov + 0x22u), 0));

        float fw = 0.0f;
        float fh = 0.0f;
        if ((layout_flags & 0x80u) != 0u) {
            fw = static_cast<float>(MEM_HU(static_cast<int32_t>(ov + 0x26u), 0));
            fh = static_cast<float>(MEM_BU(static_cast<int32_t>(ov + 0x29u), 0));
        } else {
            measure_overlay_text_box(rdram, ov, &fw, &fh);
        }
        fw = std::max<float>(fw, 20.0f);
        fh = std::max<float>(fh, 10.0f);

        float x0 = static_cast<float>(cx);
        if ((style_flags & 0x0020u) != 0u) {
            x0 -= fw * 0.5f;
        } else if ((style_flags & 0x0040u) != 0u) {
            x0 -= fw;
        }
        float x1 = x0 + fw;
        float top = static_cast<float>(cy) - ((layout_flags & 0x80u) ? 2.0f : 4.0f);
        float y0 = top;
        float y1 = top + fh;
        float mid_y = (y0 + y1) * 0.5f;

        /* Union small adjacent companion button-icon sprites ((B) / (A)) into the hitbox while excluding border frames */
        for (uint8_t j = 0; j < count; j++) {
            if (j == i) continue;
            uint32_t j_ent = entries + static_cast<uint32_t>(j) * 0x28u;
            uint16_t j_style = MEM_HU(static_cast<int32_t>(j_ent + 0x0Cu), 0);
            uint8_t j_layout = MEM_BU(static_cast<int32_t>(j_ent + 0x1Cu), 0);
            if ((j_layout & 0x80u) == 0u || (j_style & 0x0080u) != 0u) {
                continue;
            }
            uint32_t j_ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(j_ent + 0x08u), 0));
            if (!is_valid_rdram_va(j_ov)) {
                continue;
            }
            float iw = static_cast<float>(MEM_HU(static_cast<int32_t>(j_ov + 0x26u), 0));
            float ih = static_cast<float>(MEM_BU(static_cast<int32_t>(j_ov + 0x29u), 0));
            if (iw < 6.0f || iw > 32.0f || ih < 6.0f || ih > 32.0f) {
                continue;
            }
            float ix0 = static_cast<float>(MEM_HU(static_cast<int32_t>(j_ov + 0x20u), 0));
            if ((j_style & 0x0020u) != 0u) {
                ix0 -= iw * 0.5f;
            } else if ((j_style & 0x0040u) != 0u) {
                ix0 -= iw;
            }
            float ix1 = ix0 + iw;
            float iy0 = static_cast<float>(static_cast<int16_t>(MEM_H(static_cast<int32_t>(j_ov + 0x22u), 0))) - 2.0f;
            float iy1 = iy0 + ih;
            float imid_y = (iy0 + iy1) * 0.5f;

            float h_gap = 0.0f;
            if (ix1 < x0) h_gap = x0 - ix1;
            else if (ix0 > x1) h_gap = ix0 - x1;

            if (h_gap <= 28.0f && std::fabs(imid_y - mid_y) <= 14.0f) {
                x0 = std::min(x0, ix0);
                x1 = std::max(x1, ix1);
                y0 = std::min(y0, iy0);
                y1 = std::max(y1, iy1);
            }
        }

        x0 -= 8.0f;
        x1 += 8.0f;
        y0 -= 4.0f;
        y1 += 6.0f;

        if ((x1 - x0) < 44.0f) {
            float mid_x = (x0 + x1) * 0.5f;
            x0 = mid_x - 22.0f;
            x1 = mid_x + 22.0f;
        }
        if ((y1 - y0) < 20.0f) {
            float cy_mid = (y0 + y1) * 0.5f;
            y0 = cy_mid - 10.0f;
            y1 = cy_mid + 10.0f;
        }

        btns[btn_count].ent = ent;
        btns[btn_count].ov = ov;
        btns[btn_count].stat_id = (tid == 0x301Du && stat_id == 0u) ? 0x23u : stat_id;
        btns[btn_count].res = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x14u), 0));
        btns[btn_count].x0 = x0;
        btns[btn_count].y0 = y0;
        btns[btn_count].x1 = x1;
        btns[btn_count].y1 = y1;
        btn_count++;
    }

    int hit_idx = -1;
    float best_area = 1e9f;
    for (int i = 0; i < btn_count; i++) {
        if (vx >= btns[i].x0 && vx <= btns[i].x1 && vy >= btns[i].y0 && vy <= btns[i].y1) {
            float area = (btns[i].x1 - btns[i].x0) * (btns[i].y1 - btns[i].y0);
            if (hit_idx < 0 || area < best_area) {
                best_area = area;
                hit_idx = i;
            }
        }
    }

    for (int i = 0; i < btn_count; i++) {
        if (!is_valid_rdram_va(btns[i].ov)) {
            continue;
        }
        if (i == hit_idx) {
            uint8_t alpha = MEM_BU(static_cast<int32_t>(btns[i].ov + 0x13u), 0);
            MEM_W(static_cast<int32_t>(btns[i].ov + 0x10u), 0) =
                static_cast<int32_t>(0xFFD83000u | static_cast<uint32_t>(alpha));
        } else {
            apply_menu_entry_color(rdram, btns[i].ent, 0x80102EBCu);
        }
    }

    if (g_modal_open_ticks >= 2 && btn_count > 0) {
        int target_player = (MEM_BU(static_cast<int32_t>(0x800BD690u), 0) != 0u)
                                ? 0
                                : static_cast<int>(MEM_BU(static_cast<int32_t>(0x800BD691u), 0));
        if (target_player < 0 || target_player >= 4) {
            target_player = 0;
        }

        auto fire_modal_stat = [&](int slot_id) {
            set_stat_slot_digital_for_player(rdram, target_player, slot_id, false, true);
            if (target_player != 0) {
                set_stat_slot_digital_for_player(rdram, 0, slot_id, false, true);
            }
        };

        const bool modal_accept = modern.menu_accept_edge || (btn_count == 1 && modern.intro_skip_edge);
        if (modal_accept) {
            if (hit_idx >= 0) {
                fire_modal_stat(static_cast<int>(btns[hit_idx].stat_id));
            } else if (btn_count == 1) {
                fire_modal_stat(static_cast<int>(btns[0].stat_id));
            }
        } else if (modern.menu_back_edge) {
            int cancel_idx = -1;
            for (int i = 0; i < btn_count; i++) {
                if (btns[i].res == 0u) {
                    cancel_idx = i;
                    break;
                }
            }
            if (cancel_idx < 0 && btn_count == 1) {
                cancel_idx = 0;
            }
            if (cancel_idx >= 0) {
                fire_modal_stat(static_cast<int>(btns[cancel_idx].stat_id));
            }
        }
    }

    return true;
}

extern "C" {

void twine_host_set_widescreen(int enabled) {
    g_twine_widescreen.store(enabled ? 1 : 0, std::memory_order_relaxed);
}

void twine_host_set_enhanced_visuals(int enabled) {
    g_twine_enhanced_visuals.store(enabled ? 1 : 0, std::memory_order_relaxed);
}

void twine_host_set_fov(float fov_y) {
    g_twine_fov.store(std::clamp(fov_y, 45.0f, 90.0f), std::memory_order_relaxed);
}

void twine_hook_camera_fov_begin(uint8_t* rdram, recomp_context* ctx) {
    g_fov_saved_cam = 0u;
    if (!rdram || !ctx) return;
    const float user_fov = g_twine_fov.load(std::memory_order_relaxed);
    if (std::fabs(user_fov - 60.0f) < 0.05f) return;

    const uint32_t cam = static_cast<uint32_t>(ctx->r18);
    if (!is_valid_rdram_va(cam)) return;

    const uint8_t game_mode = MEM_BU(static_cast<int32_t>(0x800B19F0u), 0);
    const uint8_t demo_mode = MEM_BU(static_cast<int32_t>(0x800CEEB0u), 0);
    const uint8_t cutscene_flag = MEM_BU(static_cast<int32_t>(0x800CA338u), 0);
    const uint32_t player_actor = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x8010A500u), 0));
    if (game_mode != 1u || demo_mode != 0u || cutscene_flag == 1u || !is_valid_rdram_va(player_actor)) return;
    if ((static_cast<uint32_t>(MEM_W(static_cast<int32_t>(player_actor + 0x58u), 0)) & 0x00040000u) != 0u) return;

    const float orig_fov = read_rdram_f32(rdram, static_cast<int32_t>(cam + 0x84u));
    if (orig_fov < 5.0f || orig_fov > 120.0f) return;

    const float eff_fov = std::clamp(orig_fov * (user_fov / 60.0f), 10.0f, 115.0f);
    g_fov_saved_cam = cam;
    g_fov_saved_val = orig_fov;
    write_rdram_f32(rdram, static_cast<int32_t>(cam + 0x84u), eff_fov);
}

void twine_hook_camera_fov_end(uint8_t* rdram, recomp_context* ctx) {
    if (rdram && ctx && g_fov_saved_cam != 0u && static_cast<uint32_t>(ctx->r18) == g_fov_saved_cam) {
        write_rdram_f32(rdram, static_cast<int32_t>(g_fov_saved_cam + 0x84u), g_fov_saved_val);
        g_fov_saved_cam = 0u;
    }
}

void twine_host_set_control_config(int profile, float mouse_sens, float twin_stick_sens, int invert_x, int invert_y) {
    g_control_profile.store(profile, std::memory_order_relaxed);
    g_mouse_sens.store(mouse_sens, std::memory_order_relaxed);
    g_twin_stick_sens.store(twin_stick_sens, std::memory_order_relaxed);
    g_invert_look_x.store(invert_x ? 1 : 0, std::memory_order_relaxed);
    g_invert_look_y.store(invert_y ? 1 : 0, std::memory_order_relaxed);
}

int twine_host_is_in_fps_gameplay(void) {
    return g_in_fps_gameplay.load(std::memory_order_relaxed);
}

int twine_host_is_in_any_menu(void) {
    return g_in_any_menu.load(std::memory_order_relaxed);
}

int twine_host_is_in_cutscene(void) {
    return g_in_cutscene.load(std::memory_order_relaxed);
}

int twine_host_is_in_demo(void) {
    return g_in_demo.load(std::memory_order_relaxed);
}

void twine_hook_widen_cull_bounds(uint8_t* rdram, uint32_t bounds_vram) {
    if (!g_twine_widescreen.load(std::memory_order_relaxed) || !rdram || bounds_vram < 0x80000000u) return;
    int32_t base = static_cast<int32_t>(bounds_vram);
    write_rdram_f32(rdram, base + 0x0, read_rdram_f32(rdram, base + 0x0) * 1.6f);
    write_rdram_f32(rdram, base + 0x4, read_rdram_f32(rdram, base + 0x4) * 1.6f);
    write_rdram_f32(rdram, base + 0x8, read_rdram_f32(rdram, base + 0x8) * 1.1f);
    write_rdram_f32(rdram, base + 0xC, read_rdram_f32(rdram, base + 0xC) * 1.1f);
}

void twine_hook_widen_portal_init(uint8_t* rdram, uint32_t portal_bounds_vram) {
    if (!g_twine_widescreen.load(std::memory_order_relaxed) || !rdram || portal_bounds_vram < 0x80000000u) return;
    int32_t base = static_cast<int32_t>(portal_bounds_vram);
    write_rdram_f32(rdram, base + 0x0, read_rdram_f32(rdram, base + 0x0) * 1.6f);
    write_rdram_f32(rdram, base + 0x4, read_rdram_f32(rdram, base + 0x4) * 1.6f);
    write_rdram_f32(rdram, base + 0x8, read_rdram_f32(rdram, base + 0x8) * 1.1f);
    write_rdram_f32(rdram, base + 0xC, read_rdram_f32(rdram, base + 0xC) * 1.1f);
}

int twine_hook_skip_entity_scissor(void) {
    return g_twine_widescreen.load(std::memory_order_relaxed);
}

void twine_hook_apply_enhanced_visuals(uint8_t* rdram) {
    if (!rdram) return;

    /* Delegate default Auto-Aim / Look Ahead / Auto Level profile overrides to Gameplay Mods layer */
    twine_mod_on_profile_reset(rdram);

    if (!g_twine_enhanced_visuals.load(std::memory_order_relaxed)) return;
    MEM_B(static_cast<int32_t>(0x8010A4C0u), 0) = 1; /* gStage_LiveGameFlags[0] */
    MEM_W(static_cast<int32_t>(0x8010A4E8u), 0) = 0; /* gHud_DrawSplitscreenBorders_Flag */
    MEM_W(static_cast<int32_t>(0x8010A4ECu), 0) = 1; /* gRender_SetCycleType_Flag (32-bit color) */
    MEM_W(static_cast<int32_t>(0x8010A4F0u), 0) = 0; /* gVideo_SetExpansionPakHiRes_State_1 */
    MEM_W(static_cast<int32_t>(0x8010A4F4u), 0) = 1; /* gVideo_SetExpansionPakHiRes_State_2 */
    MEM_W(static_cast<int32_t>(0x8010A4F8u), 0) = 0; /* gVideo_SetExpansionPakHiRes_State_3 */
}

void twine_hook_force_hires_arg(recomp_context* ctx) {
    if (g_twine_enhanced_visuals.load(std::memory_order_relaxed) && ctx) {
        ctx->r4 = 1;
    }
}

void twine_hook_keep_rumble_active(uint8_t* rdram) {
    if (!rdram) return;
    MEM_H(static_cast<int32_t>(0x80109DC8u), 0) = 1; /* gInput_ContActiveFlags[0] */
    constexpr int32_t pfs0 = static_cast<int32_t>(0x800E0790u); /* gInput_PfsHandles[0] */
    MEM_W(pfs0, 0) = MEM_W(pfs0, 0) | 9u; /* PFS_INITIALIZED | PFS_MOTOR_INITIALIZED */
    MEM_W(pfs0 + 8, 0) = 0;               /* channel 0 */
}

static void sync_mkb_auto_level_override(uint8_t* rdram) {
    if (!rdram) return;
    int prof = g_control_profile.load(std::memory_order_relaxed);
    constexpr int32_t kP0LookAheadAddr = static_cast<int32_t>(0x8011508Cu);
    constexpr int32_t kP0AutoLevelAddr = static_cast<int32_t>(0x8011508Fu);
    if (is_modern_fps_profile(prof)) {
        if (!g_mkb_auto_level_overridden) {
            g_saved_look_ahead_p0 = MEM_BU(kP0LookAheadAddr, 0);
            g_saved_auto_level_p0 = MEM_BU(kP0AutoLevelAddr, 0);
            g_mkb_auto_level_overridden = true;
        }
        MEM_B(kP0LookAheadAddr, 0) = 0u;
        MEM_B(kP0AutoLevelAddr, 0) = 0u;
    } else if (g_mkb_auto_level_overridden) {
        if (!TwineMods_IsDisableDefaultAutoLevelActive()) {
            MEM_B(kP0LookAheadAddr, 0) = g_saved_look_ahead_p0;
            MEM_B(kP0AutoLevelAddr, 0) = g_saved_auto_level_p0;
        }
        g_mkb_auto_level_overridden = false;
    }
}

void twine_hook_post_input_actions(uint8_t* rdram, recomp_context* ctx) {
    (void)ctx;
    if (!rdram) return;

    refresh_game_mode_flags(rdram);
    sync_mkb_auto_level_override(rdram);
    if (g_in_cutscene.load(std::memory_order_relaxed) != 0 && g_cutscene_skip_grace_frames > 0) {
        g_cutscene_skip_grace_frames--;
        clear_stat_slot(rdram, 0x23);
    }
    if (g_in_fps_gameplay.load(std::memory_order_relaxed) != 0) {
        twine_mod_on_fps_tick(rdram);
    }
    TwineControls_ConsumeModernInput(&g_frame_modern);

    const uint32_t cur_pad_btns = sample_any_controller_buttons();
    const bool fresh_pad_btn = (cur_pad_btns & ~g_prev_intro_pad_btns) != 0u;
    g_prev_intro_pad_btns = cur_pad_btns;

    if (handle_opening_intro_advance(rdram, g_frame_modern, fresh_pad_btn)) {
        g_menu_accept_latched = false;
        g_menu_back_latched = false;
        g_menu_wheel_latched = 0;
        return;
    }

    if (handle_modal_popup_mouse(rdram, g_frame_modern)) {
        g_menu_accept_latched = false;
        g_menu_back_latched = false;
        g_menu_wheel_latched = 0;
        return;
    }

    if (g_in_demo.load(std::memory_order_relaxed) != 0 &&
        g_in_cutscene.load(std::memory_order_relaxed) == 0 &&
        (g_frame_modern.menu_accept_edge || g_frame_modern.intro_skip_edge)) {
        set_stat_slot_digital(rdram, 0x23, false, true);
        g_menu_accept_latched = false;
        g_menu_back_latched = false;
        g_menu_wheel_latched = 0;
        return;
    }

    if (g_frame_modern.menu_accept_edge) g_menu_accept_latched = true;
    if (g_frame_modern.menu_back_edge)   g_menu_back_latched = true;
    g_menu_wheel_latched += g_frame_modern.menu_wheel_delta;

    if (g_in_any_menu.load(std::memory_order_relaxed) == 0) {
        g_scrollbar_drag = {};
    }

    int prof = g_control_profile.load(std::memory_order_relaxed);
    if (!is_modern_fps_profile(prof)) {
        g_pending_objectives_open = false;
        g_pending_gadget_delta = 0;
        g_pending_swap_weapon_gadget = 0;
        g_pending_punch = 0;
        g_quick_punch = {};
        g_mkb_use_active = false;
        g_mkb_reload_active = false;
        g_twin_stick_look = {};
        g_cam_tick_valid = false;
        return;
    }

    if (prof == TWINE_PROFILE_MOUSE_KEYBOARD) {
        if (g_suppress_fire_until_release) {
            if (!g_frame_modern.mouse_lmb_held) {
                g_suppress_fire_until_release = false;
            } else {
                g_frame_modern.fire_held = false;
            }
        }
        if (g_suppress_aim_until_release) {
            if (!g_frame_modern.mouse_rmb_held) {
                g_suppress_aim_until_release = false;
            } else {
                g_frame_modern.aim_held = false;
            }
        }
    }

    bool in_fps = (g_in_fps_gameplay.load(std::memory_order_relaxed) != 0);
    bool in_menu = (g_in_any_menu.load(std::memory_order_relaxed) != 0);

    if (g_frame_modern.objectives_edge) {
        if (in_fps) {
            if (TwineMods_IsPauseObjectivesHotkeyActive()) {
                g_pending_objectives_open = true;
            }
            set_stat_slot_digital(rdram, 0x15, true, true);
        } else if (in_menu && MEM_BU(static_cast<int32_t>(0x80102EDDu), 0) == 1) {
            /* Currently in pause menu: Select/Tab resumes directly back to gameplay */
            set_stat_slot_digital(rdram, 0x23, true, true);
        }
    }

    if (!in_fps) {
        g_pending_swap_weapon_gadget = 0;
        g_pending_punch = 0;
        g_quick_punch = {};
        g_mkb_use_active = false;
        g_mkb_reload_active = false;
        g_twin_stick_look = {};
        g_cam_tick_valid = false;
        return;
    }

    /* Map Left Stick / WASD horizontal axis directly to Strafe (2/3) instead of Turn (4/5).
     * Because TWINE defines strafe_left = +(rot.y + 1024), negate stick_x so +X (Right) strafes Right.
     * Keep digital bit 0x01 clear on axis slots so Stats_GetCounterA returns 0 when axis <= 0 or >= 0. */
    constexpr int32_t kStatsBase = static_cast<int32_t>(0x80115088u);
    auto clamp_16_16 = [](float v) -> int32_t {
        long r = std::lround(v * 65536.0f);
        if (r > 65536L) r = 65536L;
        if (r < -65536L) r = -65536L;
        return static_cast<int32_t>(r);
    };
    MEM_W(kStatsBase + 0x80, 0) = static_cast<uint32_t>(clamp_16_16(-g_frame_modern.move_x));
    MEM_W(kStatsBase + 0x84, 0) = static_cast<uint32_t>(clamp_16_16(g_frame_modern.move_y));
    set_stat_slot_axis(rdram, 0, 0x00u, 2); /* Forward (+Y) */
    set_stat_slot_axis(rdram, 1, 0x40u, 2); /* Backward (-Y) */
    set_stat_slot_axis(rdram, 2, 0x00u, 1); /* Strafe Left (+ negated X) */
    set_stat_slot_axis(rdram, 3, 0x40u, 1); /* Strafe Right (- negated X) */
    clear_stat_slot(rdram, 4);              /* Disable Left-Stick Turn Left */
    clear_stat_slot(rdram, 5);              /* Disable Left-Stick Turn Right */
    clear_stat_slot(rdram, 6);              /* Disable vanilla ADS cursor X */
    clear_stat_slot(rdram, 7);
    clear_stat_slot(rdram, 8);              /* Disable vanilla ADS cursor Y */
    clear_stat_slot(rdram, 9);
    clear_stat_slot(rdram, 10);             /* Disable vanilla C-Look pitch */
    clear_stat_slot(rdram, 11);

    set_stat_slot_digital(rdram, 0x0C, g_frame_modern.jump_held, false);
    set_stat_slot_digital(rdram, 0x0D, g_frame_modern.crouch_held, false);
    set_stat_slot_digital(rdram, 0x0E, g_frame_modern.fire_held, false);
    set_stat_slot_digital(rdram, 0x18, g_frame_modern.aim_held, false);

    g_mkb_use_active = g_frame_modern.use_held;
    g_mkb_reload_active = g_frame_modern.reload_held;
    set_stat_slot_digital(rdram, 0x12, g_frame_modern.use_held || g_frame_modern.reload_held, false);

    if (g_frame_modern.pause_held || g_frame_modern.objectives_edge) {
        set_stat_slot_digital(rdram, 0x15, true, g_frame_modern.objectives_edge);
    } else {
        clear_stat_slot(rdram, 0x15);
    }

    bool allow_manual_scope_zoom = false;
    int8_t cur_wpn_id = -1;
    uint32_t p0 = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x8010A500u), 0));
    if (is_valid_rdram_va(p0)) {
        uint32_t p0_rig = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(p0 + 0x68u), 0));
        if (is_valid_rdram_va(p0_rig)) {
            cur_wpn_id = static_cast<int8_t>(MEM_B(static_cast<int32_t>(p0_rig + 0x0Eu), 0));
            if (cur_wpn_id >= 1 && cur_wpn_id < 0x3B) {
                float vanilla_max_zoom = read_rdram_f32(rdram, static_cast<int32_t>(0x800C470Cu + static_cast<uint32_t>(cur_wpn_id) * 0xE8u));
                allow_manual_scope_zoom = (vanilla_max_zoom > 1.05f);
            }
        }
    }

    bool dpad_scope_zoom_active = (prof == TWINE_PROFILE_MODERN) && allow_manual_scope_zoom && g_frame_modern.aim_held;
    bool suppress_dpad_weapon_cycle = dpad_scope_zoom_active && g_frame_modern.weapon_cycle_on_dpad_ud;
    bool suppress_dpad_gadget_cycle = dpad_scope_zoom_active && g_frame_modern.gadget_cycle_on_dpad_ud;
    bool scope_zoom_allowed = (prof == TWINE_PROFILE_MODERN) ? dpad_scope_zoom_active : allow_manual_scope_zoom;

    if (g_frame_modern.punch_edge) {
        g_pending_punch = 1;
    }

    bool inject_punch_fire_edge = false;
    if (g_quick_punch.phase == 1) {
        set_stat_slot_digital(rdram, 0x0E, true, true);
        clear_stat_slot(rdram, 0x18);
        clear_stat_slot(rdram, 0x12);
        g_mkb_use_active = false;
        g_mkb_reload_active = false;
        inject_punch_fire_edge = true;
        g_quick_punch.phase = 2;
    } else if (g_quick_punch.phase == 0 && cur_wpn_id == 0 && (g_frame_modern.punch_held || g_frame_modern.punch_edge)) {
        set_stat_slot_digital(rdram, 0x0E, true, g_frame_modern.punch_edge);
        g_pending_punch = 0;
    }

    if (!inject_punch_fire_edge && !suppress_dpad_weapon_cycle && g_frame_modern.weapon_cycle_delta > 0) {
        set_stat_slot_digital(rdram, 0x14, true, true);
        clear_stat_slot(rdram, 0x13);
    } else if (!inject_punch_fire_edge && !suppress_dpad_weapon_cycle && g_frame_modern.weapon_cycle_delta < 0) {
        set_stat_slot_digital(rdram, 0x13, true, true);
        clear_stat_slot(rdram, 0x14);
    } else {
        clear_stat_slot(rdram, 0x13);
        clear_stat_slot(rdram, 0x14);
    }

    clear_stat_slot(rdram, 0x0F);
    if (TwineMods_IsDedicatedEquipmentCycleActive()) {
        if (!suppress_dpad_gadget_cycle && g_frame_modern.gadget_cycle_delta > 0) {
            g_pending_gadget_delta = 1;
        } else if (!suppress_dpad_gadget_cycle && g_frame_modern.gadget_cycle_delta < 0) {
            g_pending_gadget_delta = -1;
        }
    } else {
        g_pending_gadget_delta = 0;
    }

    if (g_frame_modern.swap_weapon_gadget_edge) {
        g_pending_swap_weapon_gadget = 1;
    }

    if (!inject_punch_fire_edge && scope_zoom_allowed && g_frame_modern.zoom_out_held && !g_frame_modern.zoom_in_held) {
        set_stat_slot_digital(rdram, 0x19, true, false);
        clear_stat_slot(rdram, 0x1A);
    } else if (!inject_punch_fire_edge && scope_zoom_allowed && g_frame_modern.zoom_in_held && !g_frame_modern.zoom_out_held) {
        clear_stat_slot(rdram, 0x19);
        set_stat_slot_digital(rdram, 0x1A, true, false);
        MEM_B(kStatsBase + 0x0C + 0x1A * 2, 0) =
            static_cast<uint8_t>(MEM_BU(kStatsBase + 0x0C + 0x1A * 2, 0) | 0x20u); /* negative sign -> zoom in */
    } else {
        clear_stat_slot(rdram, 0x19);
        clear_stat_slot(rdram, 0x1A);
    }
}

void twine_hook_pause_target_page(uint8_t* rdram) {
    if (!rdram || !g_pending_objectives_open) return;
    int pend = g_pending_objectives_open ? 1 : 0;
    twine_mod_apply_pause_objectives_page(rdram, &pend);
    g_pending_objectives_open = (pend != 0);
}

static void measure_overlay_text_box(uint8_t* rdram, uint32_t ov, float* out_w, float* out_h) {
    uint16_t text_flags = MEM_HU(static_cast<int32_t>(ov + 0x1Eu), 0);
    uint32_t text_ptr = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ov + 0x18u), 0));
    int16_t text_len = static_cast<int16_t>(MEM_H(static_cast<int32_t>(ov + 0x1Cu), 0));

    uint16_t masked = text_flags & 0x0840u;
    int font_id = 1; /* TWINE_FONT_STANDARD */
    if (masked == 0x0040u) font_id = 0;      /* TWINE_FONT_SMALL */
    else if (masked == 0x0800u) font_id = 2; /* TWINE_FONT_LARGE */
    else if (masked == 0x0840u) font_id = 3; /* TWINE_FONT_TITLE */

    /* gFont_GetGlyphTable_Block_1..5 @ 0x800B5A98, stride 0x14 */
    uint32_t table = 0x800B5A98u + static_cast<uint32_t>(font_id) * 0x14u;
    uint32_t glyphs = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(table + 0x08u), 0));
    uint8_t space_w = MEM_BU(static_cast<int32_t>(table + 0x10u), 0);
    int8_t tracking = static_cast<int8_t>(MEM_B(static_cast<int32_t>(table + 0x11u), 0));

    float measured_w = 0.0f;
    float line_w = 0.0f;
    int lines = 1;

    if (is_valid_rdram_va(text_ptr) && text_len > 0 && text_len <= 256 && is_valid_rdram_va(glyphs)) {
        for (int16_t i = 0; i < text_len; i++) {
            uint8_t ch = MEM_BU(static_cast<int32_t>(text_ptr + static_cast<uint32_t>(i)), 0);
            if (ch == 0u) break;
            if (ch == 1u || ch == 2u || ch == 5u || ch == 6u || ch == 7u) {
                i++;
                continue;
            }
            if (ch == 3u || ch == 4u) {
                i++;
                continue;
            }
            if (ch == '\t') {
                line_w = static_cast<float>((static_cast<int>(line_w) / 32 + 1) * 32);
                measured_w = std::max(measured_w, line_w);
                continue;
            }
            if (ch == '\n') {
                measured_w = std::max(measured_w, line_w);
                line_w = 0.0f;
                lines++;
                continue;
            }
            if (ch == ' ') {
                line_w += static_cast<float>(space_w > 0 ? space_w : 5);
                measured_w = std::max(measured_w, line_w);
                continue;
            }
            if (ch >= 0x21u && ch < 0x80u) {
                int32_t g = static_cast<int32_t>(glyphs) + static_cast<int32_t>(ch - 0x21u) * 5;
                uint8_t adv = MEM_BU(g + 2, 0);
                line_w += static_cast<float>(static_cast<int>(adv) + static_cast<int>(tracking));
                measured_w = std::max(measured_w, line_w);
            }
        }
    }

    float line_h = 12.0f;
    if (is_valid_rdram_va(glyphs)) {
        uint8_t lh = MEM_BU(static_cast<int32_t>(glyphs + 0x148u), 0);
        if (lh >= 6u && lh <= 40u) {
            line_h = static_cast<float>(lh);
        }
    }
    float measured_h = static_cast<float>(lines - 1) * (line_h + 3.0f) + line_h;

    if (measured_w < 24.0f) {
        measured_w = (text_len > 0) ? static_cast<float>(std::clamp<int>(text_len * 7, 48, 200)) : 88.0f;
    }
    if (out_w) *out_w = measured_w;
    if (out_h) *out_h = measured_h;
}

static void apply_menu_entry_color(uint8_t* rdram, uint32_t entry_addr, uint32_t default_rgb_addr) {
    if (!is_valid_rdram_va(entry_addr)) return;
    uint32_t ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(entry_addr + 0x08u), 0));
    if (!is_valid_rdram_va(ov)) return;

    uint16_t sflags = MEM_HU(static_cast<int32_t>(entry_addr + 0x0Cu), 0);
    uint8_t cidx = static_cast<uint8_t>(sflags & 0x0Fu);
    uint32_t rgb = 0u;
    if (cidx != 0u) {
        rgb = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x800BD640u + static_cast<uint32_t>(cidx) * 4u), 0));
    } else {
        rgb = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(default_rgb_addr), 0));
    }
    uint8_t alpha = MEM_BU(static_cast<int32_t>(ov + 0x13u), 0);
    MEM_W(static_cast<int32_t>(ov + 0x10u), 0) = static_cast<int32_t>((rgb & ~0xFFu) | static_cast<uint32_t>(alpha));
}

static bool is_inline_option_stepper(uint8_t* rdram, uint32_t ent) {
    uint32_t val_ptr = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x10u), 0));
    uint8_t layout_flags = MEM_BU(static_cast<int32_t>(ent + 0x1Cu), 0);
    if (val_ptr == 0u || (layout_flags & 0x10u) != 0u) {
        return false;
    }
    uint32_t tick_cb = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x04u), 0));
    uint16_t text_id = MEM_HU(static_cast<int32_t>(ent), 0);
    if (tick_cb == 0x80019690u || tick_cb == 0x800192E8u || text_id == 0x000Cu || text_id == 0x000Bu) {
        return false;
    }
    return true;
}

void twine_hook_track_option_list(uint8_t* rdram, uint32_t container_va, uint32_t filter_mode, uint32_t list_idx) {
    if (!rdram || !is_valid_rdram_va(container_va)) return;
    uint32_t ctrl = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80109BB0u), 0));
    uint32_t page = is_valid_rdram_va(ctrl) ? static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x10u), 0)) : 0u;
    uint32_t cur_entry = is_valid_rdram_va(ctrl) ? static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x18u), 0)) : 0u;
    g_tracked_option_list.container_va = container_va;
    g_tracked_option_list.filter_mode = filter_mode;
    g_tracked_option_list.list_idx = list_idx;
    g_tracked_option_list.page_va = page;
    g_tracked_option_list.cur_entry_va = cur_entry;
    g_tracked_option_list.stale_ticks = 0;
}

void twine_hook_mouse_menu_hover(uint8_t* rdram) {
    if (!rdram) return;
    refresh_game_mode_flags(rdram);

    if (g_tracked_option_list.stale_ticks < 1000) {
        g_tracked_option_list.stale_ticks++;
    }

    /* Clear only stat slots we injected on the previous menu tick (never clobber pad/keyboard binds) */
    if (g_injected_menu_slots_mask != 0u) {
        static constexpr int kMenuSlots[8] = {0x1E, 0x1F, 0x21, 0x24, 0x2A, 0x25, 0x26, 0x23};
        for (int s = 0; s < 8; s++) {
            if (g_injected_menu_slots_mask & (1u << s)) {
                clear_stat_slot(rdram, kMenuSlots[s]);
            }
        }
        g_injected_menu_slots_mask = 0u;
    }

    uint32_t ctrl = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x80109BB0u), 0));
    if (!is_valid_rdram_va(ctrl)) {
        g_scrollbar_drag = {};
        return;
    }

    /* Consume pending modern state if Mission_ResetStageProgress didn't run on menu frame */
    TwineModernInputState extra = {};
    TwineControls_ConsumeModernInput(&extra);
    if (extra.menu_accept_edge) g_menu_accept_latched = true;
    if (extra.menu_back_edge)   g_menu_back_latched = true;
    int wheel_delta = g_menu_wheel_latched + extra.menu_wheel_delta;
    g_menu_wheel_latched = 0;

    if ((g_frame_modern.objectives_edge || extra.objectives_edge) &&
        MEM_BU(static_cast<int32_t>(0x80102EDDu), 0) == 1) {
        g_frame_modern.objectives_edge = false;
        set_stat_slot_digital(rdram, 0x23, true, true);
        g_injected_menu_slots_mask |= (1u << 7);
        return;
    }

    const float vx = extra.mouse_ui_valid ? extra.mouse_ui_x : (extra.mouse_norm_x * 320.0f);
    const float vy = extra.mouse_ui_valid ? extra.mouse_ui_y : (extra.mouse_norm_y * 240.0f);

    bool mouse_moved = false;
    if (g_prev_menu_mouse_x < -500.0f) {
        g_prev_menu_mouse_x = vx;
        g_prev_menu_mouse_y = vy;
    } else {
        mouse_moved = (std::fabs(vx - g_prev_menu_mouse_x) > 0.75f) ||
                      (std::fabs(vy - g_prev_menu_mouse_y) > 0.75f);
        if (mouse_moved) {
            g_prev_menu_mouse_x = vx;
            g_prev_menu_mouse_y = vy;
        }
    }

    bool accept_click = g_menu_accept_latched;
    bool back_click = g_menu_back_latched;
    g_menu_accept_latched = false;
    g_menu_back_latched = false;

    uint32_t page = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x10u), 0));
    uint32_t hit_entry = 0;
    uint8_t hit_idx = 0;
    int selectable_count = 0;
    bool found_hit = false;

    struct AuxiliaryBox {
        bool valid = false;
        uint32_t highlight_ent = 0u;
        float x0 = 1e9f;
        float y0 = 1e9f;
        float x1 = -1e9f;
        float y1 = -1e9f;
        void merge(float ax0, float ay0, float ax1, float ay1, uint32_t ent_for_highlight) {
            valid = true;
            x0 = std::min(x0, ax0);
            y0 = std::min(y0, ay0);
            x1 = std::max(x1, ax1);
            y1 = std::max(y1, ay1);
            if (highlight_ent == 0u && ent_for_highlight != 0u) {
                highlight_ent = ent_for_highlight;
            }
        }
        void pad(float px, float py_top, float py_bot) {
            if (!valid) return;
            x0 -= px;
            x1 += px;
            y0 -= py_top;
            y1 += py_bot;
        }
        bool hit(float mx, float my) const {
            return valid && mx >= x0 && mx <= x1 && my >= y0 && my <= y1;
        }
    };
    AuxiliaryBox footer_back;
    AuxiliaryBox footer_accept;
    AuxiliaryBox scroll_up;
    AuxiliaryBox scroll_down;
    AuxiliaryBox scroll_track;
    AuxiliaryBox scroll_thumb;

    /* Resolve active scrollable IndexedContainer for current page / focus before scanning entries
     * so we pick the matching scrollbar widget when lookup_mode/list_idx selects the 2nd instance. */
    uint32_t cur_entry_ptr = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x18u), 0));
    uint32_t cur_tick_cb = is_valid_rdram_va(cur_entry_ptr)
                               ? static_cast<uint32_t>(MEM_W(static_cast<int32_t>(cur_entry_ptr + 0x04u), 0))
                               : 0u;
    const bool in_pak_file_list = (cur_tick_cb == 0x80024BDCu);
    uint32_t active_container = 0u;
    uint32_t active_filter_mode = 2u;
    uint32_t active_list_idx = 0u;
    if (in_pak_file_list) { /* PakMenu_ExecuteSlotAction */
        active_container = 0x80107EA8u;
        active_filter_mode = 2u;
        active_list_idx = 0u;
    } else if (cur_tick_cb != 0x800247A8u && /* Do not hijack Load/Save focus while still in PakMenu_UpdateSlotSelection */
               g_tracked_option_list.stale_ticks <= 2 &&
               g_tracked_option_list.page_va == page &&
               is_valid_rdram_va(g_tracked_option_list.container_va)) {
        active_container = g_tracked_option_list.container_va;
        active_filter_mode = g_tracked_option_list.filter_mode;
        active_list_idx = g_tracked_option_list.list_idx;
    }

    uint32_t thumb_entry_va = 0u;
    uint32_t scroll_up_match_count = 0u;
    uint32_t scroll_down_match_count = 0u;
    uint32_t thumb_match_count = 0u;
    const bool want_second_scrollbar = (active_list_idx != 0u);

    if (is_valid_rdram_va(page)) {
        uint8_t count = MEM_BU(static_cast<int32_t>(page + 0x05u), 0);
        uint32_t entries = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(page), 0));
        if (is_valid_rdram_va(entries) && count > 0 && count <= 64) {
            /* Trace controller-reachable items via nav_targets so dynamically disabled/hidden rows
             * (such as Expansion-Pak-only Video Options slot with text_id 3) cannot be hovered or clicked. */
            uint64_t reachable_mask = 0ULL;
            uint8_t cur_focus = MEM_BU(static_cast<int32_t>(ctrl + 0x08u), 0);
            uint8_t def_focus = MEM_BU(static_cast<int32_t>(page + 0x06u), 0);
            uint8_t seed_idx = (cur_focus < count) ? cur_focus : def_focus;
            if (seed_idx < count) {
                uint8_t queue[64];
                int qhead = 0;
                int qtail = 0;
                reachable_mask |= (1ULL << seed_idx);
                queue[qtail++] = seed_idx;
                constexpr int32_t kNavBackupBfs = static_cast<int32_t>(0x801002E6u);
                while (qhead < qtail) {
                    uint8_t u = queue[qhead++];
                    uint32_t u_ent = entries + static_cast<uint32_t>(u) * 0x28u;
                    for (int k = 0; k < 4; k++) {
                        int8_t nb = static_cast<int8_t>(MEM_B(static_cast<int32_t>(u_ent + 0x24u + static_cast<uint32_t>(k)), 0));
                        if (nb >= 0 && static_cast<uint8_t>(nb) < count) {
                            uint64_t bit = 1ULL << static_cast<uint8_t>(nb);
                            if ((reachable_mask & bit) == 0ULL) {
                                reachable_mask |= bit;
                                queue[qtail++] = static_cast<uint8_t>(nb);
                            }
                        }
                        if (u == cur_focus) {
                            int8_t nb_bak = static_cast<int8_t>(MEM_B(kNavBackupBfs + k, 0));
                            if (nb_bak >= 0 && static_cast<uint8_t>(nb_bak) < count) {
                                uint64_t bit = 1ULL << static_cast<uint8_t>(nb_bak);
                                if ((reachable_mask & bit) == 0ULL) {
                                    reachable_mask |= bit;
                                    queue[qtail++] = static_cast<uint8_t>(nb_bak);
                                }
                            }
                        }
                    }
                }
            }

            float best_area = 1e9f;
            for (uint8_t i = 0; i < count; i++) {
                uint32_t ent = entries + static_cast<uint32_t>(i) * 0x28u;
                uint16_t style_flags = MEM_HU(static_cast<int32_t>(ent + 0x0Cu), 0);
                uint32_t ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x08u), 0));
                if (!is_valid_rdram_va(ov)) continue;

                uint8_t layout_flags = MEM_BU(static_cast<int32_t>(ent + 0x1Cu), 0);
                uint16_t text_id = MEM_HU(static_cast<int32_t>(ent), 0);
                uint16_t cx = MEM_HU(static_cast<int32_t>(ov + 0x20u), 0);
                int16_t cy = static_cast<int16_t>(MEM_H(static_cast<int32_t>(ov + 0x22u), 0));

                /* Scan non-selectable footer ((B) Back, Select (A) / Start (A)) and scrollbar arrow/thumb entries */
                if ((style_flags & 0x0080u) == 0u) {
                    if (text_id == 0x0004u) {
                        uint32_t track_len = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x14u), 0));
                        if (track_len >= 8u && track_len <= 240u) {
                            thumb_match_count++;
                            if (thumb_entry_va == 0u || (want_second_scrollbar && thumb_match_count == 2u)) {
                                thumb_entry_va = ent;
                            }
                        }
                        continue;
                    }

                    const bool is_sprite = (layout_flags & 0x80u) != 0u;
                    float fw = 0.0f;
                    float fh = 0.0f;
                    float ex0 = static_cast<float>(cx);
                    float ey0 = static_cast<float>(cy) - (is_sprite ? 2.0f : 4.0f);
                    if (is_sprite) {
                        fw = static_cast<float>(MEM_HU(static_cast<int32_t>(ov + 0x26u), 0));
                        fh = static_cast<float>(MEM_BU(static_cast<int32_t>(ov + 0x29u), 0));
                        if (fw < 4.0f || fh < 4.0f) continue;
                    } else {
                        int16_t text_len = static_cast<int16_t>(MEM_H(static_cast<int32_t>(ov + 0x1Cu), 0));
                        if (text_id == 3u || text_len <= 0) continue;
                        measure_overlay_text_box(rdram, ov, &fw, &fh);
                        fw = std::max<float>(fw, 20.0f);
                        fh = std::max<float>(fh, 10.0f);
                        if ((style_flags & 0x0020u) != 0u) {
                            ex0 -= fw * 0.5f;
                        } else if ((style_flags & 0x0040u) != 0u) {
                            ex0 -= fw;
                        }
                    }
                    float ex1 = ex0 + fw;
                    float ey1 = ey0 + fh;
                    uint32_t spr = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ent + 0x20u), 0));

                    if (is_sprite && text_id == 0x00ABu) {
                        scroll_up_match_count++;
                        if (!scroll_up.valid || (want_second_scrollbar && scroll_up_match_count == 2u)) {
                            scroll_up = {};
                            scroll_up.merge(ex0, ey0, ex1, ey1, ent);
                        }
                    } else if (is_sprite && text_id == 0x00ACu) {
                        scroll_down_match_count++;
                        if (!scroll_down.valid || (want_second_scrollbar && scroll_down_match_count == 2u)) {
                            scroll_down = {};
                            scroll_down.merge(ex0, ey0, ex1, ey1, ent);
                        }
                    } else if (cy >= 185) {
                        if ((!is_sprite && text_id == 0x0005u) ||
                            (is_sprite && (text_id == 0x0005u || spr == 0x000B0025u))) {
                            footer_back.merge(ex0, ey0, ex1, ey1, is_sprite ? 0u : ent);
                        } else if ((!is_sprite && (text_id == 0x00F0u || text_id == 0x000Cu)) ||
                                   (is_sprite && (text_id == 0x00F0u || spr == 0x000C0025u))) {
                            footer_accept.merge(ex0, ey0, ex1, ey1, is_sprite ? 0u : ent);
                        }
                    }
                    continue;
                }

                /* Truth Oracle StageMenu_DispatchSelection (funcs_9.c:3218): 0x80 is the selectable bit */
                if (reachable_mask != 0ULL && (reachable_mask & (1ULL << i)) == 0ULL) {
                    continue;
                }
                if ((layout_flags & 0x80u) == 0u) {
                    int16_t text_len = static_cast<int16_t>(MEM_H(static_cast<int32_t>(ov + 0x1Cu), 0));
                    if (text_id == 3u || text_len <= 0) {
                        continue;
                    }
                }

                selectable_count++;

                float fw = 0.0f;
                float fh = 0.0f;
                if ((layout_flags & 0x80u) != 0u) {
                    fw = static_cast<float>(MEM_HU(static_cast<int32_t>(ov + 0x26u), 0));
                    fh = static_cast<float>(MEM_BU(static_cast<int32_t>(ov + 0x29u), 0));
                } else {
                    measure_overlay_text_box(rdram, ov, &fw, &fh);
                }
                fw = std::max<float>(fw, 24.0f);
                fh = std::max<float>(fh, 10.0f);

                /* Truth Oracle StageMenu_UpdateCursorOverlay (funcs_9.c:4238): alignment is on style_flags */
                float x0 = static_cast<float>(cx);
                if ((layout_flags & 0x80u) == 0u) {
                    if ((style_flags & 0x0020u) != 0u) {
                        x0 -= fw * 0.5f;
                    } else if ((style_flags & 0x0040u) != 0u) {
                        x0 -= fw;
                    }
                }
                float x1 = x0 + fw + 6.0f;
                x0 -= 6.0f;

                if (is_inline_option_stepper(rdram, ent)) {
                    x1 = std::max<float>(x1, 290.0f);
                }
                float top = static_cast<float>(cy) - ((layout_flags & 0x80u) ? 2.0f : 4.0f);
                float y0 = top - 1.0f;
                float y1 = top + fh + 4.0f;

                if (vx >= x0 && vx <= x1 && vy >= y0 && vy <= y1) {
                    float area = (x1 - x0) * (y1 - y0);
                    if (!found_hit || area < best_area) {
                        best_area = area;
                        hit_entry = ent;
                        hit_idx = i;
                        found_hit = true;
                    }
                }
            }
        }
    }

    footer_back.pad(6.0f, 4.0f, 5.0f);
    footer_accept.pad(6.0f, 4.0f, 5.0f);
    scroll_up.pad(4.0f, 4.0f, 4.0f);
    scroll_down.pad(4.0f, 4.0f, 4.0f);

    bool thumb_valid = false;
    float track_y0 = 0.0f;
    float track_h = 0.0f;
    float thumb_y0 = 0.0f;
    float thumb_h = 0.0f;
    if (is_valid_rdram_va(thumb_entry_va)) {
        uint32_t thumb_ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(thumb_entry_va + 0x08u), 0));
        if (is_valid_rdram_va(thumb_ov)) {
            track_y0 = static_cast<float>(MEM_HU(static_cast<int32_t>(thumb_entry_va + 0x1Au), 0));
            track_h = static_cast<float>(static_cast<uint32_t>(MEM_W(static_cast<int32_t>(thumb_entry_va + 0x14u), 0)));
            const float thumb_x0 = static_cast<float>(MEM_HU(static_cast<int32_t>(thumb_ov + 0x20u), 0));
            const float thumb_w = std::max<float>(static_cast<float>(MEM_HU(static_cast<int32_t>(thumb_ov + 0x26u), 0)), 8.0f);
            thumb_y0 = static_cast<float>(static_cast<int16_t>(MEM_H(static_cast<int32_t>(thumb_ov + 0x22u), 0)));
            thumb_h = std::max<float>(static_cast<float>(MEM_BU(static_cast<int32_t>(thumb_ov + 0x29u), 0)), 4.0f);
            if (track_h >= 8.0f) {
                float sx0 = thumb_x0 - 5.0f;
                float sx1 = thumb_x0 + thumb_w + 5.0f;
                if (scroll_up.valid) {
                    sx0 = std::min(sx0, scroll_up.x0);
                    sx1 = std::max(sx1, scroll_up.x1);
                }
                if (scroll_down.valid) {
                    sx0 = std::min(sx0, scroll_down.x0);
                    sx1 = std::max(sx1, scroll_down.x1);
                }
                scroll_track.merge(sx0, track_y0 - 2.0f, sx1, track_y0 + track_h + 2.0f, thumb_entry_va);
                scroll_thumb.merge(sx0, thumb_y0 - 2.0f, sx1, thumb_y0 + thumb_h + 2.0f, thumb_entry_va);
                thumb_valid = true;
            }
        }
    }

    if (!extra.mouse_lmb_held ||
        g_scrollbar_drag.page_va != page ||
        g_scrollbar_drag.container_va != active_container ||
        !is_valid_rdram_va(active_container) ||
        !thumb_valid) {
        g_scrollbar_drag.active = false;
    }
    if (!extra.mouse_lmb_held) {
        g_scrollbar_drag.arrow_hold_dir = 0;
        g_scrollbar_drag.arrow_repeat_ticks = 0;
    }

    const bool hit_footer_back = footer_back.hit(vx, vy);
    const bool hit_footer_accept = !hit_footer_back && !found_hit && footer_accept.hit(vx, vy);
    const bool hit_scroll_up = !hit_footer_back && !hit_footer_accept && scroll_up.hit(vx, vy);
    const bool hit_scroll_down = !hit_footer_back && !hit_footer_accept && !hit_scroll_up && scroll_down.hit(vx, vy);
    const bool hit_scroll_thumb = !hit_footer_back && !hit_footer_accept && !hit_scroll_up && !hit_scroll_down && scroll_thumb.hit(vx, vy);
    const bool hit_scroll_track = !hit_footer_back && !hit_footer_accept && !hit_scroll_up && !hit_scroll_down && scroll_track.hit(vx, vy);

    auto apply_aux_highlight = [&](const AuxiliaryBox& box, bool hovered) {
        if (!box.valid || !is_valid_rdram_va(box.highlight_ent)) return;
        uint32_t ov = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(box.highlight_ent + 0x08u), 0));
        if (!is_valid_rdram_va(ov)) return;
        if (hovered) {
            uint8_t alpha = MEM_BU(static_cast<int32_t>(ov + 0x13u), 0);
            MEM_W(static_cast<int32_t>(ov + 0x10u), 0) =
                static_cast<int32_t>(0xFFD83000u | static_cast<uint32_t>(alpha));
        } else {
            apply_menu_entry_color(rdram, box.highlight_ent, 0x80102EBCu);
        }
    };
    apply_aux_highlight(footer_back, hit_footer_back);
    apply_aux_highlight(footer_accept, hit_footer_accept);
    apply_aux_highlight(scroll_up, hit_scroll_up);
    apply_aux_highlight(scroll_down, hit_scroll_down);
    apply_aux_highlight(scroll_thumb, hit_scroll_thumb || g_scrollbar_drag.active);

    if (accept_click && hit_scroll_track && thumb_valid && is_valid_rdram_va(active_container)) {
        g_scrollbar_drag.active = true;
        g_scrollbar_drag.container_va = active_container;
        g_scrollbar_drag.page_va = page;
        g_scrollbar_drag.grab_offset_y = hit_scroll_thumb ? (vy - thumb_y0) : (thumb_h * 0.5f);
        apply_container_scrollbar_drag(
            rdram, active_container, vy - g_scrollbar_drag.grab_offset_y, track_y0, track_h, thumb_h);
        return;
    }
    if (g_scrollbar_drag.active && extra.mouse_lmb_held && thumb_valid && is_valid_rdram_va(active_container)) {
        apply_container_scrollbar_drag(
            rdram, active_container, vy - g_scrollbar_drag.grab_offset_y, track_y0, track_h, thumb_h);
        return;
    }

    int hit_list_row = -1;
    if (is_valid_rdram_va(active_container) &&
        !hit_footer_back && !hit_footer_accept && !hit_scroll_up && !hit_scroll_down && !hit_scroll_track && !found_hit) {
        uint8_t wrap_or_mode = MEM_BU(static_cast<int32_t>(active_container + 0x1Eu), 0);
        if (wrap_or_mode != 0u) {
            uint32_t elems = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(active_container + 0x00u), 0));
            uint8_t elem_count = MEM_BU(static_cast<int32_t>(active_container + 0x19u), 0);
            uint8_t vis_rows = MEM_BU(static_cast<int32_t>(active_container + 0x1Bu), 0);
            uint8_t base_y = MEM_BU(static_cast<int32_t>(active_container + 0x20u), 0);
            uint8_t row_h = MEM_BU(static_cast<int32_t>(active_container + 0x21u), 0);
            if (is_valid_rdram_va(elems) && elem_count > 0u && elem_count <= 64u &&
                vis_rows > 0u && row_h >= 6u && row_h <= 64u) {
                int win_top = static_cast<int>(base_y) - 2;
                int win_bot = static_cast<int>(base_y) + static_cast<int>(vis_rows) * static_cast<int>(row_h);
                for (uint8_t i = 0; i < elem_count; i++) {
                    uint32_t elem = elems + static_cast<uint32_t>(i) * 0x0Cu;
                    uint16_t ex = MEM_HU(static_cast<int32_t>(elem + 0x04u), 0);
                    int16_t ey = static_cast<int16_t>(MEM_H(static_cast<int32_t>(elem + 0x06u), 0));
                    int span = std::max<int>(1, static_cast<int>(MEM_BU(static_cast<int32_t>(elem + 0x09u), 0)));
                    if (static_cast<int>(ey) < win_top || static_cast<int>(ey) >= win_bot) {
                        continue;
                    }
                    float rx0 = static_cast<float>(ex) - 10.0f;
                    float rx1 = std::max<float>(276.0f, rx0 + 40.0f);
                    float ry0 = static_cast<float>(ey) - 2.0f;
                    float ry1 = static_cast<float>(static_cast<int>(ey) + span * static_cast<int>(row_h)) - 1.0f;
                    if (vx >= rx0 && vx <= rx1 && vy >= ry0 && vy <= ry1) {
                        hit_list_row = static_cast<int>(i);
                        break;
                    }
                }
            }
        }
    }

    if (hit_list_row >= 0 && (mouse_moved || accept_click)) {
        MEM_B(static_cast<int32_t>(active_container + 0x18u), 0) = static_cast<uint8_t>(hit_list_row);
    }

    bool switched_out_of_pak_list = false;
    if (found_hit && !hit_footer_back && !hit_footer_accept && !hit_scroll_up && !hit_scroll_down &&
        (in_pak_file_list ? accept_click : (mouse_moved || accept_click))) {
        uint8_t cur_idx = MEM_BU(static_cast<int32_t>(ctrl + 0x08u), 0);
        if (cur_idx != hit_idx) {
            uint32_t old_entry = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(ctrl + 0x18u), 0));
            constexpr int32_t kNavBackupAddr = static_cast<int32_t>(0x801002E6u);
            if (is_valid_rdram_va(old_entry)) {
                for (int k = 0; k < 4; k++) {
                    MEM_B(static_cast<int32_t>(old_entry + 0x24u + static_cast<uint32_t>(k)), 0) =
                        MEM_BU(kNavBackupAddr + k, 0);
                }
                apply_menu_entry_color(rdram, old_entry, 0x80102EBCu);
            }
            for (int k = 0; k < 4; k++) {
                MEM_B(kNavBackupAddr + k, 0) =
                    MEM_BU(static_cast<int32_t>(hit_entry + 0x24u + static_cast<uint32_t>(k)), 0);
            }
            apply_menu_entry_color(rdram, hit_entry, 0x80102EC0u);
            MEM_B(static_cast<int32_t>(ctrl + 0x07u), 0) = cur_idx;
            MEM_B(static_cast<int32_t>(ctrl + 0x08u), 0) = hit_idx;
            MEM_W(static_cast<int32_t>(ctrl + 0x18u), 0) = static_cast<int32_t>(hit_entry);
            if (in_pak_file_list) {
                MEM_B(static_cast<int32_t>(ctrl + 0x2Eu), 0) = 1u; /* selection_changed */
                switched_out_of_pak_list = true;
            } else if (!accept_click) {
                /* If user clicked and hovered a new item on the same frame, keep selection_changed=0 so 0x2A triggers immediately */
                MEM_B(static_cast<int32_t>(ctrl + 0x2Eu), 0) = 1u; /* selection_changed */
            }
        }
    }

    auto inject_scroll_step = [&](bool up) {
        MEM_H(static_cast<int32_t>(ctrl + 0x2Au), 0) = 0x001Du; /* allow immediate step */
        const bool use_c_scroll =
            (active_container != 0u && active_filter_mode != 1u) ||
            (active_container == 0u && scroll_up.valid && scroll_down.valid);
        if (up) {
            const int slot = use_c_scroll ? 0x25 : 0x1E;
            set_stat_slot_digital(rdram, slot, true, true);
            g_injected_menu_slots_mask |= (1u << (use_c_scroll ? 5 : 0));
        } else {
            const int slot = use_c_scroll ? 0x26 : 0x1F;
            set_stat_slot_digital(rdram, slot, true, true);
            g_injected_menu_slots_mask |= (1u << (use_c_scroll ? 6 : 1));
        }
    };

    if (accept_click) {
        if (hit_footer_back) {
            set_stat_slot_digital(rdram, 0x24, true, true);
            g_injected_menu_slots_mask |= (1u << 3);
        } else if (hit_footer_accept) {
            set_stat_slot_digital(rdram, 0x2A, true, true);
            g_injected_menu_slots_mask |= (1u << 4);
        } else if (hit_scroll_up) {
            inject_scroll_step(true);
            g_scrollbar_drag.arrow_hold_dir = 1;
            g_scrollbar_drag.arrow_repeat_ticks = 8;
        } else if (hit_scroll_down) {
            inject_scroll_step(false);
            g_scrollbar_drag.arrow_hold_dir = -1;
            g_scrollbar_drag.arrow_repeat_ticks = 8;
        } else if (hit_list_row >= 0) {
            set_stat_slot_digital(rdram, 0x2A, true, true);
            g_injected_menu_slots_mask |= (1u << 4);
        } else if (found_hit && !switched_out_of_pak_list) {
            if (is_inline_option_stepper(rdram, hit_entry)) {
                MEM_H(static_cast<int32_t>(ctrl + 0x2Au), 0) = 0x001Du; /* allow immediate step */
                set_stat_slot_digital(rdram, 0x21, true, true);
                g_injected_menu_slots_mask |= (1u << 2);
            } else {
                set_stat_slot_digital(rdram, 0x2A, true, true);
                g_injected_menu_slots_mask |= (1u << 4);
            }
        } else if (selectable_count == 0) {
            set_stat_slot_digital(rdram, 0x2A, true, true);
            g_injected_menu_slots_mask |= (1u << 4);
        }
    } else if (back_click) {
        set_stat_slot_digital(rdram, 0x24, true, true);
        g_injected_menu_slots_mask |= (1u << 3);
    } else if (extra.mouse_lmb_held && g_scrollbar_drag.arrow_hold_dir != 0) {
        if ((g_scrollbar_drag.arrow_hold_dir > 0 && hit_scroll_up) ||
            (g_scrollbar_drag.arrow_hold_dir < 0 && hit_scroll_down)) {
            if (--g_scrollbar_drag.arrow_repeat_ticks <= 0) {
                inject_scroll_step(g_scrollbar_drag.arrow_hold_dir > 0);
                g_scrollbar_drag.arrow_repeat_ticks = 3;
            }
        } else {
            g_scrollbar_drag.arrow_hold_dir = 0;
            g_scrollbar_drag.arrow_repeat_ticks = 0;
        }
    } else if (wheel_delta != 0) {
        const int step_dir = (wheel_delta > 0) ? 1 : -1;
        inject_scroll_step(step_dir > 0);
        const int rem = wheel_delta - step_dir;
        if (rem != 0) {
            g_menu_wheel_latched = std::clamp(g_menu_wheel_latched + rem, -4, 4);
        }
    }
}

void twine_hook_modern_player_camera(uint8_t* rdram, recomp_context* ctx) {
    if (!rdram || !ctx) return;

    uint32_t actor = static_cast<uint32_t>(ctx->r18);
    uint32_t player0 = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(0x8010A500u), 0));
    if (actor == 0u || actor != player0) return;

    uint32_t rig = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(actor + 0x68u), 0));
    uint32_t state = static_cast<uint32_t>(MEM_W(static_cast<int32_t>(actor + 0x6Cu), 0));
    if (rig < 0x80000000u || rig >= 0x80800000u || state < 0x80000000u || state >= 0x80800000u) return;

    int8_t cur_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Eu), 0));
    uint16_t rig_flags = MEM_HU(static_cast<int32_t>(rig + 0x0Cu), 0);
    bool aiming = (rig_flags & 1u) != 0u;

    /* Delegate gun & scoped weapon ADS zoom behavior to Gameplay Mods layer */
    twine_mod_seed_scoped_weapon_zoom(rdram, actor, state, cur_wpn, aiming ? 1 : 0);

    int prof = g_control_profile.load(std::memory_order_relaxed);
    if (!is_modern_fps_profile(prof)) {
        g_pending_swap_weapon_gadget = 0;
        g_pending_punch = 0;
        g_quick_punch = {};
        g_twin_stick_look = {};
        g_cam_tick_valid = false;
        return;
    }

    int8_t pend_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0));
    int manual_switch_req = (g_frame_modern.weapon_cycle_delta != 0 ||
                             g_pending_gadget_delta != 0 ||
                             g_pending_swap_weapon_gadget != 0) ? 1 : 0;
    twine_mod_handle_quick_punch(
        rdram, ctx, actor, rig, state, cur_wpn, pend_wpn, &g_pending_punch, manual_switch_req, &g_quick_punch);

    if (g_quick_punch.phase == 0) {
        cur_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Eu), 0));
        pend_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0));
        twine_mod_handle_equipment_cycle(
            rdram, ctx, actor, rig, state, cur_wpn, pend_wpn, &g_pending_gadget_delta, &g_last_gadget_id);
        cur_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Eu), 0));
        pend_wpn = static_cast<int8_t>(MEM_B(static_cast<int32_t>(rig + 0x0Fu), 0));
        twine_mod_handle_weapon_equipment_swap(
            rdram, ctx, actor, rig, state, cur_wpn, pend_wpn, &g_pending_swap_weapon_gadget, &g_last_gadget_id);
    }

    /* Preserve each weapon's native aim/scope zoom while keeping crosshair centered under direct mouse or twin-stick look */
    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x1Cu), 0.0f); /* aim_stick_x */
    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x20u), 0.0f); /* aim_stick_y */
    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x2Cu), 0.0f); /* look_delta_x */
    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x30u), 0.0f); /* look_delta_y */
    if (aiming) {
        write_rdram_f32(rdram, static_cast<int32_t>(state + 0x24u), 0.0f); /* move_stick_x (crosshair centered) */
        write_rdram_f32(rdram, static_cast<int32_t>(state + 0x28u), 0.0f); /* move_stick_y (crosshair centered) */
    }

    /* Direct Yaw + Pitch Camera Control (moves world camera smoothly in both hipfire and native aim/scope) */
    float zoom = read_rdram_f32(rdram, static_cast<int32_t>(state + 0x3Cu));
    if (zoom < 1.0f) zoom = 1.0f;

    bool invert_x = (g_invert_look_x.load(std::memory_order_relaxed) != 0);
    bool invert_y = (g_invert_look_y.load(std::memory_order_relaxed) != 0);
    float yaw_delta = 0.0f;
    float pitch_delta = 0.0f;

    if (prof == TWINE_PROFILE_MOUSE_KEYBOARD) {
        g_twin_stick_look = {};
        g_cam_tick_valid = false;
        float x_sign = invert_x ? -1.0f : 1.0f;
        float y_sign = invert_y ? -1.0f : 1.0f;
        constexpr float kMouseYawScale = 2.4f / 3.0f;
        constexpr float kMousePitchScale = 0.0022f / 3.0f;
        float s = g_mouse_sens.load(std::memory_order_relaxed);
        float eff = TwineControls_ComputeEffectiveMouseSens(s, aiming); /* Exact 80% when aiming */
        yaw_delta = -g_frame_modern.mouse_dx * kMouseYawScale * eff * x_sign / zoom;
        pitch_delta = -g_frame_modern.mouse_dy * kMousePitchScale * eff * y_sign / zoom;
        g_frame_modern.mouse_dx = 0.0f;
        g_frame_modern.mouse_dy = 0.0f;
    } else {
        auto now = std::chrono::steady_clock::now();
        float dt = 1.0f / 60.0f;
        if (g_cam_tick_valid) {
            float elapsed = std::chrono::duration<float>(now - g_last_cam_tick).count();
            if (elapsed > 0.0005f && elapsed <= 0.25f) {
                dt = elapsed;
            }
        }
        g_last_cam_tick = now;
        g_cam_tick_valid = true;

        float twin_sens = g_twin_stick_sens.load(std::memory_order_relaxed);
        TwineControls_StepTwinStickLook(
            g_frame_modern.right_stick_x,
            g_frame_modern.right_stick_y,
            dt,
            twin_sens,
            aiming,
            zoom,
            invert_x,
            invert_y,
            &g_twin_stick_look,
            &yaw_delta,
            &pitch_delta);
    }

    if (yaw_delta != 0.0f) {
        constexpr int32_t kYawDeltaAddr = static_cast<int32_t>(0x800E1A1Cu);
        float cur_yaw_delta = read_rdram_f32(rdram, kYawDeltaAddr);
        write_rdram_f32(rdram, kYawDeltaAddr, cur_yaw_delta + yaw_delta);
    }
    MEM_B(static_cast<int32_t>(state + 0x17Eu), 0) = 1u; /* manual pitch: suppress spawn/run/slope auto-level */
    float pitch = read_rdram_f32(rdram, static_cast<int32_t>(state + 0x34u));
    if (pitch_delta != 0.0f) {
        int16_t weapon_state = static_cast<int16_t>(MEM_H(static_cast<int32_t>(actor + 0x7Cu), 0));
        float max_p = (weapon_state == 2 || weapon_state == 5) ? 0.3f : 1.0f;
        pitch += pitch_delta;
        if (pitch < -max_p) pitch = -max_p;
        if (pitch > max_p) pitch = max_p;
        write_rdram_f32(rdram, static_cast<int32_t>(state + 0x34u), pitch);
    }
    write_rdram_f32(rdram, static_cast<int32_t>(state + 0x38u), pitch); /* keep auto-level target pitch synced to manual pitch */
}

void twine_hook_split_use_interact(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (!ctx) return;
    if (!is_modern_fps_profile(g_control_profile.load(std::memory_order_relaxed))) return;
    twine_mod_split_use_interact(ctx, g_mkb_use_active ? 1 : 0, g_mkb_reload_active ? 1 : 0);
}

void twine_hook_split_use_reload(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (!ctx) return;
    if (g_control_profile.load(std::memory_order_relaxed) != TWINE_PROFILE_MOUSE_KEYBOARD) return;
    twine_mod_split_use_reload(ctx, g_mkb_use_active ? 1 : 0, g_mkb_reload_active ? 1 : 0);
}

void twine_hook_allow_move_while_aiming(recomp_context* ctx) {
    if (!ctx) return;
    if (is_modern_fps_profile(g_control_profile.load(std::memory_order_relaxed))) {
        twine_mod_allow_move_while_aiming(ctx);
    }
}

void __ll_to_d_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    int64_t a = static_cast<int64_t>((ctx->r4 << 32) | (ctx->r5 & 0xFFFFFFFFu));
    ctx->f0.d = static_cast<double>(a);
}

void __d_to_ll_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    int64_t ret = static_cast<int64_t>(ctx->f12.d);
    ctx->r2 = static_cast<int32_t>(ret >> 32);
    ctx->r3 = static_cast<int32_t>(ret & 0xFFFFFFFFu);
}

void __osViSwapContext_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    (void)ctx;
}

void __osContRamWrite_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

void __osContRamRead_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

void __osPfsGetStatus_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

void __osPfsRWInode_recomp(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = 0;
}

void musyx_dc_inval(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    uint32_t cur = static_cast<uint32_t>(ctx->r4);
    uint32_t end = static_cast<uint32_t>(ctx->r5);
    do {
        cur += 0x10u;
    } while (cur < end);
    ctx->r2 = static_cast<int32_t>(cur);
}

} // extern "C"
