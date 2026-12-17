#include "port/controls.h"

#include <ultramodern/input.hpp>

#include <atomic>
#include <mutex>

extern "C" {
void twine_host_set_control_config(int profile, float mouse_sens, float twin_stick_sens, int invert_x, int invert_y);
int twine_host_is_in_fps_gameplay(void);
int twine_host_is_in_any_menu(void);
int twine_host_is_in_demo(void);
}

namespace twine_input {

static std::mutex g_input_mutex;
static TwineControlConfig g_config{};
static TwineN64Pad g_last_pad{};
static bool g_prev_demo_lmb = false;
static bool g_prev_demo_rmb = false;
static std::atomic<bool> g_overlay_open{false};

void set_overlay_open(bool open) {
    g_overlay_open.store(open, std::memory_order_release);
}

static void sync_host_controls(const TwineControlConfig& cfg) {
    twine_host_set_control_config(
        static_cast<int>(TwineControls_GetEffectiveProfile(&cfg)),
        cfg.mouse_sensitivity,
        cfg.twin_stick_sensitivity,
        cfg.invert_look_x ? 1 : 0,
        cfg.invert_look_y ? 1 : 0);
}

void init(const TwineControlConfig* cfg) {
    std::lock_guard<std::mutex> lock(g_input_mutex);
    if (cfg) {
        g_config = *cfg;
    } else {
        TwineControls_InitDefaultConfig(&g_config);
    }
    TwineControls_Init();
    sync_host_controls(g_config);
    g_last_pad = {};
    g_prev_demo_lmb = false;
    g_prev_demo_rmb = false;
}

void shutdown() {
    std::lock_guard<std::mutex> lock(g_input_mutex);
    TwineControls_Shutdown();
}

void update_config(const TwineControlConfig* cfg) {
    if (!cfg) return;
    std::lock_guard<std::mutex> lock(g_input_mutex);
    g_config = *cfg;
    sync_host_controls(g_config);
}

void get_snapshot(TwineN64Pad* out_pad) {
    if (!out_pad) return;
    std::lock_guard<std::mutex> lock(g_input_mutex);
    *out_pad = g_last_pad;
}

void poll_input() {
    std::lock_guard<std::mutex> lock(g_input_mutex);
    TwineControls_Poll(&g_config);
    sync_host_controls(g_config);
    TwineControls_GetN64Pad(0, &g_last_pad);

    TwineModernInputState mod{};
    TwineControls_PeekModernInput(&mod);
    const bool lmb_edge = mod.mouse_lmb_held && !g_prev_demo_lmb;
    const bool rmb_edge = mod.mouse_rmb_held && !g_prev_demo_rmb;
    g_prev_demo_lmb = mod.mouse_lmb_held;
    g_prev_demo_rmb = mod.mouse_rmb_held;

    if (TwineControls_GetEffectiveProfile(&g_config) == TWINE_PROFILE_MKB &&
        twine_host_is_in_demo() != 0 &&
        twine_host_is_in_any_menu() == 0) {
        if (lmb_edge) {
            g_last_pad.buttons |= (TWINE_N64_START | TWINE_N64_A);
        } else if (rmb_edge) {
            g_last_pad.buttons |= TWINE_N64_B;
        }
    }
}

bool get_input(int controller_num, uint16_t* buttons, float* x, float* y) {
    if (controller_num != 0 || !buttons || !x || !y) {
        return false;
    }
    if (g_overlay_open.load(std::memory_order_acquire)) {
        *buttons = 0;
        *x = 0.0f;
        *y = 0.0f;
        return true;
    }
    std::lock_guard<std::mutex> lock(g_input_mutex);
    *buttons = g_last_pad.buttons;
    *x = static_cast<float>(g_last_pad.stick_x) / static_cast<float>(TWINE_N64_STICK_MAX);
    *y = static_cast<float>(g_last_pad.stick_y) / static_cast<float>(TWINE_N64_STICK_MAX);
    return true;
}

void set_rumble(int controller_num, bool rumble) {
    if (controller_num != 0) return;
    std::lock_guard<std::mutex> lock(g_input_mutex);
    if (g_config.rumble_enabled) {
        const float amp = rumble ? 0.75f : 0.0f;
        TwineControls_SetRumble(0, amp, amp, rumble ? 500u : 0u);
    }
}

ultramodern::input::connected_device_info_t get_connected_device_info(int controller_num) {
    if (controller_num == 0) {
        return ultramodern::input::connected_device_info_t{
            .connected_device = ultramodern::input::Device::Controller,
            .connected_pak = ultramodern::input::Pak::ControllerAndRumblePak,
        };
    }
    return ultramodern::input::connected_device_info_t{
        .connected_device = ultramodern::input::Device::None,
        .connected_pak = ultramodern::input::Pak::None,
    };
}

ultramodern::input::callbacks_t make_callbacks() {
    return ultramodern::input::callbacks_t{
        .poll_input = poll_input,
        .get_input = get_input,
        .set_rumble = set_rumble,
        .get_connected_device_info = get_connected_device_info,
    };
}

} // namespace twine_input
