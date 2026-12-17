#include "port/controls.h"
#include "port/overlay.h"
#include "port/savestate.h"
#include "port/settings.h"
#include "golem_overlay/golem_overlay.h"
#include "ultramodern/ultramodern.hpp"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace twine_hotkeys {

struct HotkeyContext {
    SDL_Window* main_window = nullptr;
    TwinePortSettings* settings = nullptr;
    const TwineOverlayStats* stats = nullptr;
    const char* settings_path = nullptr;
    const char* quicksaves_dir = nullptr;
    const char* reports_dir = nullptr;
    bool* fast_forward = nullptr;
    bool* bug_report_req_out = nullptr;
    char* status_msg = nullptr;
    size_t status_cap = 0;
};

void handle_keydown(SDL_Scancode sc, const HotkeyContext& ctx, bool* video_dirty_out) {
    if (!ctx.settings) return;
    switch (sc) {
        case SDL_SCANCODE_F1: {
            TwineOverlay_SetOpen(TwineOverlay_IsBugReportOpen() || !TwineOverlay_IsOpen());
            break;
        }
        case SDL_SCANCODE_F5: {
            if (TwineSaveState_RequestSave(0)) {
                if (ctx.status_msg) std::snprintf(ctx.status_msg, ctx.status_cap, "Saving slot 0...");
            } else if (ctx.status_msg) {
                std::snprintf(ctx.status_msg, ctx.status_cap, "Quick Save failed");
            }
            break;
        }
        case SDL_SCANCODE_F9: {
            if (TwineSaveState_RequestLoad(0)) {
                if (ctx.status_msg) std::snprintf(ctx.status_msg, ctx.status_cap, "Loading slot 0...");
            } else if (ctx.status_msg) {
                std::snprintf(ctx.status_msg, ctx.status_cap, "No quick save in slot 0");
            }
            break;
        }
        case SDL_SCANCODE_F8: {
            if (ctx.fast_forward) {
                *ctx.fast_forward = !(*ctx.fast_forward);
                const uint32_t mult = *ctx.fast_forward
                    ? static_cast<uint32_t>(std::clamp(static_cast<int>(std::lround(ctx.settings->fast_forward_speed)), 2, 8))
                    : 1u;
                ultramodern::set_speed_multiplier(mult);
                std::fprintf(stdout, "[FastForward] %s (%ux)\n", *ctx.fast_forward ? "ON" : "OFF", mult);
                std::fflush(stdout);
                if (ctx.status_msg) {
                    std::snprintf(ctx.status_msg, ctx.status_cap, "Fast-forward: %s (%ux)",
                                  *ctx.fast_forward ? "ON" : "OFF", mult);
                }
                if (video_dirty_out) *video_dirty_out = true;
            }
            break;
        }
        case SDL_SCANCODE_F11: {
            const bool is_fs = (ctx.settings->video.display_mode != TWINE_DISPLAY_WINDOWED);
            ctx.settings->video.display_mode = is_fs ? TWINE_DISPLAY_WINDOWED : TWINE_DISPLAY_BORDERLESS;
            if (ctx.main_window) {
                SDL_SetWindowFullscreen(ctx.main_window, is_fs ? 0u : SDL_WINDOW_FULLSCREEN_DESKTOP);
            }
            TwineSettings_Save(ctx.settings_path, ctx.settings);
            if (video_dirty_out) *video_dirty_out = true;
            break;
        }
        case SDL_SCANCODE_F12: {
            if (ctx.bug_report_req_out && GolemOverlay_IsBugReportingEnabled()) {
                *ctx.bug_report_req_out = true;
            }
            break;
        }
        default:
            break;
    }
}

void update_keyboard_control(SDL_Scancode sc, bool down, const TwineControlConfig* cfg) {
    TwineControlProfile prof = cfg ? TwineControls_ParseProfile(cfg->profile_name) : TWINE_PROFILE_RETRO_N64;
    if (prof != TWINE_PROFILE_RETRO_N64 && prof != TWINE_PROFILE_CUSTOM) {
        if (!down) {
            TwineControls_SetKeyboardBit(TWINE_KB_STICK_UP, false);
            TwineControls_SetKeyboardBit(TWINE_KB_STICK_DOWN, false);
            TwineControls_SetKeyboardBit(TWINE_KB_STICK_LEFT, false);
            TwineControls_SetKeyboardBit(TWINE_KB_STICK_RIGHT, false);
            TwineControls_SetKeyboardBit(TWINE_KB_A, false);
            TwineControls_SetKeyboardBit(TWINE_KB_B, false);
            TwineControls_SetKeyboardBit(TWINE_KB_C_UP, false);
            TwineControls_SetKeyboardBit(TWINE_KB_C_DOWN, false);
            TwineControls_SetKeyboardBit(TWINE_KB_C_LEFT, false);
            TwineControls_SetKeyboardBit(TWINE_KB_C_RIGHT, false);
            TwineControls_SetKeyboardBit(TWINE_KB_Z, false);
            TwineControls_SetKeyboardBit(TWINE_KB_R, false);
            TwineControls_SetKeyboardBit(TWINE_KB_L, false);
            TwineControls_SetKeyboardBit(TWINE_KB_START, false);
        }
        return;
    }
    switch (sc) {
        case SDL_SCANCODE_W: TwineControls_SetKeyboardBit(TWINE_KB_STICK_UP, down); break;
        case SDL_SCANCODE_S: TwineControls_SetKeyboardBit(TWINE_KB_STICK_DOWN, down); break;
        case SDL_SCANCODE_A: TwineControls_SetKeyboardBit(TWINE_KB_STICK_LEFT, down); break;
        case SDL_SCANCODE_D: TwineControls_SetKeyboardBit(TWINE_KB_STICK_RIGHT, down); break;
        case SDL_SCANCODE_J:
        case SDL_SCANCODE_SPACE: TwineControls_SetKeyboardBit(TWINE_KB_A, down); break;
        case SDL_SCANCODE_K: TwineControls_SetKeyboardBit(TWINE_KB_B, down); break;
        case SDL_SCANCODE_UP: TwineControls_SetKeyboardBit(TWINE_KB_C_UP, down); break;
        case SDL_SCANCODE_DOWN: TwineControls_SetKeyboardBit(TWINE_KB_C_DOWN, down); break;
        case SDL_SCANCODE_LEFT: TwineControls_SetKeyboardBit(TWINE_KB_C_LEFT, down); break;
        case SDL_SCANCODE_RIGHT: TwineControls_SetKeyboardBit(TWINE_KB_C_RIGHT, down); break;
        case SDL_SCANCODE_Z:
        case SDL_SCANCODE_LCTRL: TwineControls_SetKeyboardBit(TWINE_KB_Z, down); break;
        case SDL_SCANCODE_E: TwineControls_SetKeyboardBit(TWINE_KB_R, down); break;
        case SDL_SCANCODE_Q: TwineControls_SetKeyboardBit(TWINE_KB_L, down); break;
        case SDL_SCANCODE_RETURN: TwineControls_SetKeyboardBit(TWINE_KB_START, down); break;
        case SDL_SCANCODE_1: TwineControls_SetKeyboardBit(TWINE_KB_DPAD_LEFT, down); break;
        case SDL_SCANCODE_2: TwineControls_SetKeyboardBit(TWINE_KB_DPAD_RIGHT, down); break;
        case SDL_SCANCODE_3: TwineControls_SetKeyboardBit(TWINE_KB_DPAD_UP, down); break;
        case SDL_SCANCODE_4: TwineControls_SetKeyboardBit(TWINE_KB_DPAD_DOWN, down); break;
        default: break;
    }
}

} // namespace twine_hotkeys
