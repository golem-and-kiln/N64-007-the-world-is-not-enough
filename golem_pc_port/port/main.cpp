#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <Windows.h>
#include <DbgHelp.h>
#include <mmsystem.h>
#include <SDL.h>
#include <SDL_syswm.h>

#include "funcs.h"
#include "librecomp/game.hpp"
#include "librecomp/rsp.hpp"
#include "mods/twine_gameplay_mods.h"
#include "port/bug_media.h"
#include "port/controls.h"
#include "port/cursor.h"
#include "port/overlay.h"
#include "port/savestate.h"
#include "port/settings.h"
#include "rt64_context.hpp"
#include "ultramodern/config.hpp"
#include "ultramodern/events.hpp"
#include "ultramodern/error_handling.hpp"
#include "ultramodern/threads.hpp"
#include "ultramodern/ultramodern.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <direct.h>
#include <filesystem>
#include <fstream>
#include <vector>

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

extern "C" {
void twine_register_overlays(void);
void twine_unload_ipl3_overlays(void);
void twine_host_set_widescreen(int enabled);
void twine_host_set_enhanced_visuals(int enabled);
void twine_host_set_fov(float fov_y);
int twine_host_is_in_fps_gameplay(void);
int twine_host_is_in_any_menu(void);
int twine_host_is_in_cutscene(void);
}

RspExitReason rsp_musyx(uint8_t* rdram, uint32_t ucode_addr);

namespace twine_audio {
void apply_settings(const TwineAudioSettings* audio_settings);
void set_paused(bool paused);
uint64_t get_callback_count();
uint32_t get_sample_rate();
bool snapshot_last_20s(std::vector<int16_t>& out_stereo_pcm, uint32_t* out_sample_rate);
void shutdown();
ultramodern::audio_callbacks_t make_callbacks();
} // namespace twine_audio

namespace twine_input {
void init(const TwineControlConfig* cfg);
void shutdown();
void update_config(const TwineControlConfig* cfg);
void set_overlay_open(bool open);
void get_snapshot(TwineN64Pad* out_pad);
ultramodern::input::callbacks_t make_callbacks();
} // namespace twine_input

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
void handle_keydown(SDL_Scancode sc, const HotkeyContext& ctx, bool* video_dirty_out);
void update_keyboard_control(SDL_Scancode sc, bool down, const TwineControlConfig* cfg);
} // namespace twine_hotkeys

struct TwineHostState {
    SDL_Window* window = nullptr;
    TwinePortSettings settings{};
    TwineOverlayStats stats{};
    std::string port_root;
    std::string userdata_dir;
    std::string memcard_dir;
    std::string quicksaves_dir;
    std::string reports_dir;
    std::string rt64_dir;
    std::string settings_path;
    std::string rom_title = "007 TWINE";
    std::string rom_id = "NO7E";
    std::string graphics_api_label = "Vulkan";
    char status_msg[512] = {0};
    int desktop_w = 1920;
    int desktop_h = 1080;
    bool fast_forward = false;
    bool game_started = false;
    bool reload_requested = false;
    std::string cli_rom_override;
    int smoke_seconds = -1;
    bool test_bug_report = false;
    bool test_savestate = false;
    int test_ss_stage = 0;
    std::chrono::steady_clock::time_point start_time;
    std::atomic<bool> gfx_ready{false};
};

static TwineHostState g_host;

static std::filesystem::path resolve_exe_dir_path() {
    wchar_t exe_buf[4096] = {0};
    DWORD len = GetModuleFileNameW(nullptr, exe_buf, 4095);
    if (len > 0 && len < 4095) {
        exe_buf[len] = L'\0';
        return std::filesystem::path(exe_buf).parent_path();
    }
    std::error_code ec;
    return std::filesystem::current_path(ec);
}

static std::string resolve_port_root() {
    std::filesystem::path p = resolve_exe_dir_path();
    if (p.filename() == "out" || p.filename() == "OUT") {
        p = p.parent_path();
    }
    return p.string();
}

static void append_drop_rom_here_candidates(const std::filesystem::path& exe_dir,
                                            const std::filesystem::path& port_root,
                                            std::vector<std::filesystem::path>& candidates) {
    namespace fs = std::filesystem;
    std::vector<fs::path> search_dirs;
    auto add_dir = [&](const fs::path& base) {
        if (base.empty()) return;
        std::error_code ec;
        fs::path dir = base / "drop rom here";
        fs::path norm = fs::weakly_canonical(dir, ec);
        if (ec || norm.empty()) {
            norm = dir.lexically_normal();
        }
        for (const fs::path& existing : search_dirs) {
            if (existing == norm) return;
        }
        search_dirs.push_back(std::move(norm));
    };
    add_dir(exe_dir);
    add_dir(port_root);

    for (const fs::path& dir : search_dirs) {
        std::error_code ec;
        if (!fs::exists(dir, ec) || ec || !fs::is_directory(dir, ec) || ec) {
            continue;
        }
        std::vector<fs::path> found;
        for (fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
             !ec && it != fs::directory_iterator();
             it.increment(ec)) {
            std::error_code file_ec;
            const fs::path p = it->path();
            if (!fs::is_regular_file(p, file_ec) || file_ec) {
                continue;
            }
            const auto fname_u8 = p.filename().u8string();
            if (fname_u8.empty() || fname_u8[0] == u8'.') {
                continue;
            }
            const auto ext_u8 = p.extension().u8string();
            std::string ext(reinterpret_cast<const char*>(ext_u8.data()), ext_u8.size());
            for (char& c : ext) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            if (ext == ".z64" || ext == ".v64" || ext == ".n64") {
                found.push_back(p);
            }
        }
        std::sort(found.begin(), found.end(), [](const fs::path& a, const fs::path& b) {
            const auto au8 = a.filename().u8string();
            const auto bu8 = b.filename().u8string();
            std::string sa(reinterpret_cast<const char*>(au8.data()), au8.size());
            std::string sb(reinterpret_cast<const char*>(bu8.data()), bu8.size());
            for (char& c : sa) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            for (char& c : sb) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (sa != sb) return sa < sb;
            return au8 < bu8;
        });
        candidates.insert(candidates.end(), found.begin(), found.end());
    }
}

static bool load_rom_readonly_to_z64(const std::string& path, std::vector<uint8_t>& out_rom) {
    if (path.empty()) return false;
    std::ifstream ifs(std::filesystem::path(reinterpret_cast<const char8_t*>(path.c_str())),
                      std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        ifs.open(std::filesystem::path(path), std::ios::binary | std::ios::ate);
    }
    if (!ifs.is_open()) return false;
    const std::streamsize sz = ifs.tellg();
    if (sz < 0x1000) return false;
    ifs.seekg(0, std::ios::beg);
    out_rom.resize(static_cast<size_t>((sz + 3) & ~3));
    if (!ifs.read(reinterpret_cast<char*>(out_rom.data()), sz)) {
        out_rom.clear();
        return false;
    }

    const uint8_t* h = out_rom.data();
    if (h[0] == 0x80 && h[1] == 0x37 && h[2] == 0x12 && h[3] == 0x40) {
        return true; // .z64 big-endian
    }
    if (h[0] == 0x37 && h[1] == 0x80 && h[2] == 0x40 && h[3] == 0x12) {
        // .v64 byteswapped pairs
        for (size_t i = 0; i < out_rom.size(); i += 2) {
            std::swap(out_rom[i], out_rom[i + 1]);
        }
        return true;
    }
    if (h[0] == 0x40 && h[1] == 0x12 && h[2] == 0x37 && h[3] == 0x80) {
        // .n64 little-endian 32-bit
        for (size_t i = 0; i < out_rom.size(); i += 4) {
            std::swap(out_rom[i + 0], out_rom[i + 3]);
            std::swap(out_rom[i + 1], out_rom[i + 2]);
        }
        return true;
    }

    out_rom.clear();
    return false;
}

static int compute_effective_internal_scale() {
    if (g_host.settings.video.native_res || g_host.settings.video.height <= 0) {
        return std::clamp((g_host.desktop_h + 120) / 240, 1, 4);
    }
    return std::clamp(g_host.settings.video.internal_scale, 1, 4);
}

static bool capture_window_to_jpeg(SDL_Window* win,
                                   const char* jpg_path,
                                   std::vector<uint32_t>* out_rgba = nullptr,
                                   int* out_w = nullptr,
                                   int* out_h = nullptr) {
    if (!win || !jpg_path || !jpg_path[0]) return false;
    SDL_SysWMinfo wm{};
    SDL_VERSION(&wm.version);
    if (!SDL_GetWindowWMInfo(win, &wm) || !wm.info.win.window) return false;

    HWND hwnd = wm.info.win.window;
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) return false;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return false;

    HDC wnd_dc = GetDC(hwnd);
    if (!wnd_dc) return false;
    HDC mem_dc = CreateCompatibleDC(wnd_dc);
    if (!mem_dc) {
        ReleaseDC(hwnd, wnd_dc);
        return false;
    }

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; /* top-down */
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* dib_bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem_dc, &bmi, DIB_RGB_COLORS, &dib_bits, nullptr, 0);
    if (!bmp || !dib_bits) {
        if (bmp) DeleteObject(bmp);
        DeleteDC(mem_dc);
        ReleaseDC(hwnd, wnd_dc);
        return false;
    }

    HGDIOBJ old_obj = SelectObject(mem_dc, bmp);
    BOOL printed = PrintWindow(hwnd, mem_dc, PW_RENDERFULLCONTENT);

    const size_t px_count = static_cast<size_t>(w) * static_cast<size_t>(h);
    const uint32_t* bgra = static_cast<const uint32_t*>(dib_bits);
    bool has_nonzero = false;
    if (printed) {
        const size_t step = std::max<size_t>(1u, px_count / 4096u);
        for (size_t i = 0; i < px_count; i += step) {
            if ((bgra[i] & 0x00FFFFFFu) != 0u) {
                has_nonzero = true;
                break;
            }
        }
    }

    if (!printed || !has_nonzero) {
        POINT origin{0, 0};
        ClientToScreen(hwnd, &origin);
        HDC screen_dc = GetDC(nullptr);
        if (screen_dc) {
            BitBlt(mem_dc, 0, 0, w, h, screen_dc, origin.x, origin.y, SRCCOPY | CAPTUREBLT);
            ReleaseDC(nullptr, screen_dc);
        }
    }

    std::vector<uint32_t> rgba(px_count);
    for (size_t i = 0; i < px_count; i++) {
        uint32_t p = bgra[i];
        rgba[i] = ((p >> 16) & 0xFFu) | (p & 0x0000FF00u) | ((p & 0xFFu) << 16) | 0xFF000000u;
    }

    SelectObject(mem_dc, old_obj);
    DeleteObject(bmp);
    DeleteDC(mem_dc);
    ReleaseDC(hwnd, wnd_dc);

    const bool ok = port_bug_write_jpeg(
        jpg_path, rgba.data(), static_cast<uint32_t>(w), static_cast<uint32_t>(h),
        1600u, 900u, 82, 350u * 1024u) != 0;
    if (out_rgba) {
        *out_rgba = std::move(rgba);
    }
    if (out_w) {
        *out_w = w;
    }
    if (out_h) {
        *out_h = h;
    }
    return ok;
}

static bool g_pending_bug_capture = false;
static uint64_t g_pending_bug_start_frame = 0;
static uint32_t g_pending_bug_start_ms = 0;

static void capture_bug_report_media(bool open_modal) {
    char shot_path[896] = {0};
    char audio_path[896] = {0};
    if (!TwineBugReport_Begin(g_host.reports_dir.c_str(),
                              g_host.settings_path.c_str(),
                              &g_host.settings,
                              &g_host.stats,
                              shot_path,
                              sizeof(shot_path),
                              audio_path,
                              sizeof(audio_path))) {
        return;
    }

    std::vector<uint32_t> thumb_rgba;
    int thumb_w = 0;
    int thumb_h = 0;
    capture_window_to_jpeg(g_host.window, shot_path, &thumb_rgba, &thumb_w, &thumb_h);

    std::vector<int16_t> pcm;
    uint32_t pcm_rate = 22050u;
    if (twine_audio::snapshot_last_20s(pcm, &pcm_rate) && !pcm.empty()) {
        port_bug_write_ima_adpcm_wav_rate(
            audio_path, pcm.data(), static_cast<uint32_t>(pcm.size() / 2u), pcm_rate, 20u);
    }

    if (open_modal) {
        TwineOverlay_OpenBugReportModal();
        if (!thumb_rgba.empty() && thumb_w > 0 && thumb_h > 0) {
            TwineOverlay_SetBugReportThumbRgba(
                reinterpret_cast<const uint8_t*>(thumb_rgba.data()), thumb_w, thumb_h, thumb_w * 4);
        } else {
            TwineOverlay_SetBugReportThumbRgba(nullptr, 0, 0, 0);
        }
    }
}

static void request_deferred_bug_capture(void) {
    if (TwineOverlay_IsOpen()) {
        TwineOverlay_SetOpen(false);
    }
    ultramodern::set_paused(false);
    twine_audio::set_paused(false);
    g_pending_bug_capture = true;
    g_pending_bug_start_frame = twine_rt64::get_frame_count();
    g_pending_bug_start_ms = SDL_GetTicks();
}

static ultramodern::renderer::GraphicsConfig build_ultramodern_gfx_config(const TwineVideoSettings& v, bool fast_forward) {
    ultramodern::renderer::GraphicsConfig cfg{};
    cfg.developer_mode = false;
    if (v.native_res || v.width <= 0 || v.height <= 0) {
        cfg.res_option = ultramodern::renderer::Resolution::Auto;
    } else if (v.internal_scale <= 1) {
        cfg.res_option = ultramodern::renderer::Resolution::Original;
    } else if (v.internal_scale == 2) {
        cfg.res_option = ultramodern::renderer::Resolution::Original2x;
    } else {
        cfg.res_option = ultramodern::renderer::Resolution::Auto;
    }

    cfg.wm_option = (v.display_mode == TWINE_DISPLAY_WINDOWED)
                        ? ultramodern::renderer::WindowMode::Windowed
                        : ultramodern::renderer::WindowMode::Fullscreen;
    cfg.hr_option = ultramodern::renderer::HUDRatioMode::Clamp16x9;

    if (std::strcmp(v.graphics_api, "d3d12") == 0) {
        cfg.api_option = ultramodern::renderer::GraphicsApi::D3D12;
    } else if (std::strcmp(v.graphics_api, "auto") == 0) {
        cfg.api_option = ultramodern::renderer::GraphicsApi::Auto;
    } else {
        cfg.api_option = ultramodern::renderer::GraphicsApi::Vulkan;
    }

    cfg.ar_option = v.widescreen ? ultramodern::renderer::AspectRatio::Expand
                                 : ultramodern::renderer::AspectRatio::Original;

    if (v.msaa >= 8) cfg.msaa_option = ultramodern::renderer::Antialiasing::MSAA8X;
    else if (v.msaa >= 4) cfg.msaa_option = ultramodern::renderer::Antialiasing::MSAA4X;
    else if (v.msaa >= 2) cfg.msaa_option = ultramodern::renderer::Antialiasing::MSAA2X;
    else cfg.msaa_option = ultramodern::renderer::Antialiasing::None;

    if (fast_forward) {
        cfg.rr_option = ultramodern::renderer::RefreshRate::Original;
        cfg.rr_manual_value = 180;
    } else {
        /* Keep RT64 RefreshRate::Original (targetRate = 0) while the game lacks G_EX
         * transform-group IDs so heuristic GameFrame::match() interpolation cannot
         * mismatch dynamic matrix pool indices and vibrate actors or flash geometry. */
        cfg.rr_option = ultramodern::renderer::RefreshRate::Original;
        cfg.rr_manual_value = 60;
    }

    cfg.hpfb_option = ultramodern::renderer::HighPrecisionFramebuffer::Auto;
    cfg.ds_option = 1;
    return cfg;
}

static void sync_video_settings() {
    twine_host_set_widescreen(g_host.settings.video.widescreen ? 1 : 0);
    twine_host_set_enhanced_visuals(g_host.settings.video.enhanced_visuals ? 1 : 0);
    twine_host_set_fov(g_host.settings.video.fov);
    twine_rt64::set_prefer_internal_scale(compute_effective_internal_scale());
    twine_rt64::set_target_fps_cap(g_host.settings.video.fps_cap);
    twine_rt64::set_texture_filter(g_host.settings.video.texture_filter);
    if (g_host.window) {
        if (g_host.settings.video.display_mode == TWINE_DISPLAY_FULLSCREEN) {
            SDL_SetWindowFullscreen(g_host.window, SDL_WINDOW_FULLSCREEN);
        } else if (g_host.settings.video.display_mode == TWINE_DISPLAY_BORDERLESS) {
            SDL_SetWindowFullscreen(g_host.window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        } else {
            SDL_SetWindowFullscreen(g_host.window, 0u);
            const int w = (g_host.settings.video.width > 0) ? g_host.settings.video.width : 1280;
            const int h = (g_host.settings.video.height > 0) ? g_host.settings.video.height : 720;
            SDL_SetWindowSize(g_host.window, w, h);
        }
    }
    ultramodern::renderer::set_graphics_config(build_ultramodern_gfx_config(g_host.settings.video, g_host.fast_forward));
    ultramodern::trigger_config_action();
}

static RspUcodeFunc* get_rsp_microcode_cb(const OSTask* task) {
    if (!task) return nullptr;
    if (task->t.type == M_AUDTASK) {
        return rsp_musyx;
    }
    return nullptr;
}

static void on_gfx_init() {
    g_host.gfx_ready.store(true, std::memory_order_release);
}

static void on_message_box(const char* msg) {
    std::fprintf(stderr, "[ERROR] %s\n", msg ? msg : "(null)");
    std::fflush(stderr);
}

static std::string on_thread_name(const OSThread* t) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "N64Thread_%d", t ? t->id : 0);
    return std::string(buf);
}

static void on_update_gfx(void*) {
    if (!g_host.game_started && g_host.gfx_ready.load(std::memory_order_acquire)) {
        g_host.game_started = true;
        g_host.start_time = std::chrono::steady_clock::now();
        std::fprintf(stdout, "[Port] Starting 007: The World Is Not Enough (N64Recomp + RT64 + MusyX)...\n");
        std::fflush(stdout);
        recomp::start_game(std::u8string(u8"twine_us"), "");
    }

    g_host.stats.dl_count = twine_rt64::get_dl_count();
    g_host.stats.frame_count = twine_rt64::get_frame_count();
    g_host.stats.audio_calls = twine_audio::get_callback_count();
    g_host.stats.sample_rate = twine_audio::get_sample_rate();
    g_host.stats.desktop_w = g_host.desktop_w;
    g_host.stats.desktop_h = g_host.desktop_h;
    g_host.stats.rom_title = g_host.rom_title.c_str();
    g_host.stats.rom_id = g_host.rom_id.c_str();
    g_host.stats.graphics_api = g_host.graphics_api_label.c_str();
    g_host.stats.fast_forward = g_host.fast_forward;
    g_host.stats.rom_loaded = recomp::is_rom_loaded();
    twine_input::get_snapshot(&g_host.stats.pad0);

    TwineControls_SetOverlayOpen(TwineOverlay_IsOpen());

    bool video_dirty = false;
    bool bug_report_req = false;
    SDL_Event ev{};
    bool have_ev = (TwineOverlay_IsOpen() && g_host.smoke_seconds <= 0)
                       ? (SDL_WaitEventTimeout(&ev, 15) != 0)
                       : (SDL_PollEvent(&ev) != 0);
    while (have_ev) {
        if (ev.type == SDL_QUIT) {
            TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
            ultramodern::set_paused(false);
            twine_audio::set_paused(false);
            ultramodern::quit();
            return;
        }
        if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_CLOSE) {
            if (TwineOverlay_IsOverlayWindowId(ev.window.windowID)) {
                TwineOverlay_SetOpen(false);
                have_ev = (SDL_PollEvent(&ev) != 0);
                continue;
            }
            TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
            ultramodern::set_paused(false);
            twine_audio::set_paused(false);
            ultramodern::quit();
            return;
        }
        if (ev.type == SDL_MOUSEMOTION) {
            if (std::abs(ev.motion.xrel) > 1 || std::abs(ev.motion.yrel) > 1) {
                TwineCursor_NoteActivity();
            }
        } else if (ev.type == SDL_MOUSEBUTTONDOWN ||
                   ev.type == SDL_MOUSEBUTTONUP || ev.type == SDL_MOUSEWHEEL) {
            TwineCursor_NoteActivity();
        } else if (ev.type == SDL_WINDOWEVENT &&
                   (ev.window.event == SDL_WINDOWEVENT_ENTER || ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED ||
                    ev.window.event == SDL_WINDOWEVENT_SHOWN || ev.window.event == SDL_WINDOWEVENT_RESIZED)) {
            TwineCursor_Reapply();
        }
        if (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED ||
            ev.type == SDL_JOYDEVICEADDED || ev.type == SDL_JOYDEVICEREMOVED) {
            twine_input::shutdown();
            twine_input::init(&g_host.settings.controls);
        } else if (ev.type == SDL_CONTROLLERBUTTONDOWN || ev.type == SDL_JOYBUTTONDOWN ||
                   (ev.type == SDL_CONTROLLERAXISMOTION && std::abs(ev.caxis.value) > 12000) ||
                   (ev.type == SDL_JOYAXISMOTION && std::abs(ev.jaxis.value) > 16000)) {
            int inst_id = -1;
            if (ev.type == SDL_CONTROLLERBUTTONDOWN) inst_id = ev.cbutton.which;
            else if (ev.type == SDL_JOYBUTTONDOWN) inst_id = ev.jbutton.which;
            else if (ev.type == SDL_CONTROLLERAXISMOTION) inst_id = ev.caxis.which;
            else if (ev.type == SDL_JOYAXISMOTION) inst_id = ev.jaxis.which;
            if (inst_id >= 0) {
                TwineControls_PromoteControllerByInstanceId(inst_id);
            }
            if (!TwineOverlay_IsOpen() && !TwineControls_IsCapturing(nullptr)) {
                TwineControls_NoteControllerActivity();
                TwineCursor_HideImmediate();
            } else if (TwineOverlay_IsOpen()) {
                TwineOverlay_NoteActivity();
            }
        }

        const bool from_ovl = (ev.type == SDL_WINDOWEVENT && TwineOverlay_IsOverlayWindowId(ev.window.windowID)) ||
                              (ev.type == SDL_KEYDOWN && TwineOverlay_IsOverlayWindowId(ev.key.windowID)) ||
                              (ev.type == SDL_KEYUP && TwineOverlay_IsOverlayWindowId(ev.key.windowID)) ||
                              (ev.type == SDL_TEXTINPUT && TwineOverlay_IsOverlayWindowId(ev.text.windowID)) ||
                              (ev.type == SDL_MOUSEBUTTONDOWN && TwineOverlay_IsOverlayWindowId(ev.button.windowID)) ||
                              (ev.type == SDL_MOUSEBUTTONUP && TwineOverlay_IsOverlayWindowId(ev.button.windowID)) ||
                              (ev.type == SDL_MOUSEMOTION && TwineOverlay_IsOverlayWindowId(ev.motion.windowID)) ||
                              (ev.type == SDL_MOUSEWHEEL && TwineOverlay_IsOverlayWindowId(ev.wheel.windowID)) ||
                              (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED);

        if (ev.type == SDL_CONTROLLERDEVICEADDED || ev.type == SDL_CONTROLLERDEVICEREMOVED) {
            TwineOverlay_ProcessSdlEvent(&ev);
        }

        if (TwineOverlay_IsOpen() && from_ovl) {
            TwineOverlay_ProcessSdlEvent(&ev);
        }

        if (!TwineOverlay_IsOpen()) {
            if (ev.type == SDL_MOUSEMOTION && !from_ovl) {
                int ww = 1, wh = 1;
                if (g_host.window) SDL_GetWindowSize(g_host.window, &ww, &wh);
                const float mx = static_cast<float>(ev.motion.x);
                const float my = static_cast<float>(ev.motion.y);
                float nx = (ww > 0) ? std::clamp(mx / static_cast<float>(ww), 0.0f, 1.0f) : 0.5f;
                float ny = (wh > 0) ? std::clamp(my / static_cast<float>(wh), 0.0f, 1.0f) : 0.5f;
                TwineControls_FeedMouseMotion(static_cast<float>(ev.motion.xrel),
                                              static_cast<float>(ev.motion.yrel),
                                              nx, ny);
                TwineControls_FeedMousePosition(mx, my, ww, wh);
            } else if ((ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEBUTTONUP) && !from_ovl) {
                int ww = 1, wh = 1;
                if (g_host.window) SDL_GetWindowSize(g_host.window, &ww, &wh);
                TwineControls_FeedMousePosition(static_cast<float>(ev.button.x),
                                                static_cast<float>(ev.button.y),
                                                ww, wh);
                TwineControls_FeedMouseButton(ev.button.button, ev.type == SDL_MOUSEBUTTONDOWN);
            } else if (ev.type == SDL_MOUSEWHEEL && !from_ovl) {
                TwineControls_FeedMouseWheel(ev.wheel.y);
            }
        }

        if (ev.type == SDL_KEYDOWN) {
            TwineControls_SetKeyScancode(static_cast<int>(ev.key.keysym.scancode), true);
            if (!ev.key.repeat && !TwineControls_IsCapturing(nullptr)) {
                twine_hotkeys::HotkeyContext hctx{
                    .main_window = g_host.window,
                    .settings = &g_host.settings,
                    .stats = &g_host.stats,
                    .settings_path = g_host.settings_path.c_str(),
                    .quicksaves_dir = g_host.quicksaves_dir.c_str(),
                    .reports_dir = g_host.reports_dir.c_str(),
                    .fast_forward = &g_host.fast_forward,
                    .bug_report_req_out = &bug_report_req,
                    .status_msg = g_host.status_msg,
                    .status_cap = sizeof(g_host.status_msg),
                };
                twine_hotkeys::handle_keydown(ev.key.keysym.scancode, hctx, &video_dirty);
            }
            if (!TwineOverlay_IsOpen() && !from_ovl && !TwineControls_IsCapturing(nullptr)) {
                TwineControls_FeedIntroKey(static_cast<int>(ev.key.keysym.scancode), ev.key.repeat != 0);
            }
            if (!TwineOverlay_IsOpen()) {
                twine_hotkeys::update_keyboard_control(ev.key.keysym.scancode, true, &g_host.settings.controls);
            }
        } else if (ev.type == SDL_KEYUP) {
            TwineControls_SetKeyScancode(static_cast<int>(ev.key.keysym.scancode), false);
            twine_hotkeys::update_keyboard_control(ev.key.keysym.scancode, false, &g_host.settings.controls);
        }
        have_ev = (SDL_PollEvent(&ev) != 0);
    }

    if (!TwineControls_IsCapturing(nullptr) && TwineControls_CheckQuickMenuChord()) {
        TwineOverlay_SetOpen(TwineOverlay_IsBugReportOpen() || !TwineOverlay_IsOpen());
    }
    if (!TwineControls_IsCapturing(nullptr) && !TwineOverlay_IsOpen()) {
        if (TwineControls_CheckFastForwardChord()) {
            g_host.fast_forward = !g_host.fast_forward;
            const uint32_t mult = g_host.fast_forward
                ? static_cast<uint32_t>(std::clamp(static_cast<int>(std::lround(g_host.settings.fast_forward_speed)), 2, 8))
                : 1u;
            ultramodern::set_speed_multiplier(mult);
            std::snprintf(g_host.status_msg, sizeof(g_host.status_msg),
                          "Fast-forward: %s (%ux)", g_host.fast_forward ? "ON" : "OFF", mult);
            video_dirty = true;
        }
        if (TwineControls_CheckSaveStateChord()) {
            if (TwineSaveState_RequestSave(0)) {
                std::snprintf(g_host.status_msg, sizeof(g_host.status_msg), "Saving slot 0...");
            } else {
                std::snprintf(g_host.status_msg, sizeof(g_host.status_msg), "Quick Save failed");
            }
        }
        if (TwineControls_CheckLoadStateChord()) {
            if (TwineSaveState_RequestLoad(0)) {
                std::snprintf(g_host.status_msg, sizeof(g_host.status_msg), "Loading slot 0...");
            } else {
                std::snprintf(g_host.status_msg, sizeof(g_host.status_msg), "No quick save in slot 0");
            }
        }
    }

    static bool s_relative_mouse = false;
    static bool s_prev_ovl_open = false;
    static uint32_t s_pad_absorb_until_ms = 0;
    const bool ovl_open = TwineOverlay_IsOpen();
    if (s_prev_ovl_open && !ovl_open) {
        s_pad_absorb_until_ms = SDL_GetTicks() + 240u;
    }
    s_prev_ovl_open = ovl_open;
    const bool absorb_pad = ovl_open || (s_pad_absorb_until_ms != 0u && (int32_t)(s_pad_absorb_until_ms - SDL_GetTicks()) > 0);
    TwineControls_SetOverlayOpen(absorb_pad);
    twine_input::set_overlay_open(absorb_pad);
    const TwineControlProfile active_prof = TwineControls_GetEffectiveProfile(&g_host.settings.controls);
    const Uint32 wflags = g_host.window ? SDL_GetWindowFlags(g_host.window) : 0u;
    const bool window_focused = ((wflags & SDL_WINDOW_INPUT_FOCUS) != 0u) && ((wflags & SDL_WINDOW_MINIMIZED) == 0u);
    const bool want_relative = TwineControls_ShouldCaptureRelativeMouse(
        active_prof,
        TwineOverlay_IsOpen(),
        window_focused,
        twine_host_is_in_fps_gameplay() != 0,
        twine_host_is_in_any_menu() != 0);
    if (want_relative != s_relative_mouse) {
        s_relative_mouse = want_relative;
        SDL_SetRelativeMouseMode(want_relative ? SDL_TRUE : SDL_FALSE);
        if (want_relative) {
            TwineControls_FlushMouseDelta();
            SDL_ShowCursor(SDL_DISABLE);
        } else {
            int mx = 0, my = 0, ww = 1, wh = 1;
            SDL_GetMouseState(&mx, &my);
            if (g_host.window) SDL_GetWindowSize(g_host.window, &ww, &wh);
            TwineControls_FeedMousePosition(static_cast<float>(mx), static_cast<float>(my), ww, wh);
            if (twine_host_is_in_cutscene() == 0 || twine_host_is_in_any_menu() != 0 || TwineOverlay_IsOpen()) {
                TwineCursor_NoteActivity();
            }
        }
    }

    if (!want_relative) {
        TwineCursor_Update();
    }
    TwineSaveState_ConsumeStatus(g_host.status_msg, sizeof(g_host.status_msg));

    if (g_host.test_savestate && g_host.game_started) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - g_host.start_time).count();
        if (g_host.test_ss_stage == 0 && elapsed >= 3) {
            g_host.test_ss_stage = 1;
            TwineSaveState_RequestSave(0);
        } else if (g_host.test_ss_stage == 1 && elapsed >= 5) {
            g_host.test_ss_stage = 2;
            g_host.fast_forward = true;
            ultramodern::set_speed_multiplier(3u);
            std::fprintf(stdout, "[FastForward] ON (3x)\n");
            std::fflush(stdout);
        } else if (g_host.test_ss_stage == 2 && elapsed >= 7) {
            g_host.test_ss_stage = 3;
            g_host.fast_forward = false;
            ultramodern::set_speed_multiplier(1u);
            std::fprintf(stdout, "[FastForward] OFF (1x)\n");
            std::fflush(stdout);
            TwineSaveState_RequestLoad(0);
        }
    }

    if (bug_report_req) {
        if (TwineOverlay_IsBugReportOpen()) {
            TwineOverlay_SetOpen(false);
        } else if (TwineOverlay_IsOpen()) {
            request_deferred_bug_capture();
        } else {
            capture_bug_report_media(true);
        }
    }

    if (TwineOverlay_IsOpen()) {
        unsigned ovl_flags = TwineOverlay_Render(
            &g_host.settings,
            &g_host.stats,
            g_host.settings_path.c_str(),
            g_host.reports_dir.c_str(),
            g_host.status_msg,
            sizeof(g_host.status_msg));

        if (ovl_flags & 1u) {
            twine_host_set_fov(g_host.settings.video.fov);
            twine_input::update_config(&g_host.settings.controls);
            twine_audio::apply_settings(&g_host.settings.audio);
            TwineMods_ApplyConfig(&g_host.settings.gameplay_mods);
            TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
        }
        if (ovl_flags & 2u) {
            video_dirty = true;
        }
        if (ovl_flags & 8u) {
            TwineSaveState_SaveSlot(g_host.quicksaves_dir.c_str(), 0, &g_host.settings, &g_host.stats);
        }
        if (ovl_flags & 16u) {
            if (TwineSaveState_LoadSlot(g_host.quicksaves_dir.c_str(), 0, &g_host.settings)) {
                twine_host_set_fov(g_host.settings.video.fov);
                twine_input::update_config(&g_host.settings.controls);
                TwineMods_ApplyConfig(&g_host.settings.gameplay_mods);
                TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
            }
        }
        if (ovl_flags & 32u) {
            request_deferred_bug_capture();
        }
        if (ovl_flags & 64u) {
            g_host.reload_requested = true;
            TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
            std::fprintf(stdout, "[Port] Resetting / reloading executable...\n");
            std::fflush(stdout);
            TwineOverlay_SetOpen(false);
            ultramodern::set_paused(false);
            twine_audio::set_paused(false);
            ultramodern::quit();
        }
        if (ovl_flags & 128u) {
            g_host.reload_requested = false;
            TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
            TwineOverlay_SetOpen(false);
            ultramodern::set_paused(false);
            twine_audio::set_paused(false);
            ultramodern::quit();
        }
    }

    {
        static bool s_game_paused = false;
        const bool want_paused = TwineOverlay_IsOpen() && g_host.settings.pause_while_open && (g_host.smoke_seconds <= 0);
        if (want_paused != s_game_paused) {
            s_game_paused = want_paused;
            ultramodern::set_paused(want_paused);
            twine_audio::set_paused(want_paused);
        }
    }

    if (g_pending_bug_capture) {
        const uint64_t cur_frame = twine_rt64::get_frame_count();
        const uint32_t cur_ms = SDL_GetTicks();
        if (cur_frame > g_pending_bug_start_frame || (cur_ms - g_pending_bug_start_ms) >= 350u) {
            g_pending_bug_capture = false;
            capture_bug_report_media(true);
        }
    }

    if (video_dirty) {
        sync_video_settings();
    }

    if (g_host.smoke_seconds > 0 && g_host.game_started) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - g_host.start_time).count();
        if (elapsed >= g_host.smoke_seconds) {
            const uint64_t acalls = twine_audio::get_callback_count();
            const uint32_t srate = twine_audio::get_sample_rate();
            const double ahz = (elapsed > 0) ? (static_cast<double>(acalls) / static_cast<double>(elapsed)) : 0.0;
            std::fprintf(stdout,
                         "[SMOKE] seconds=%lld dl_count=%llu frame_count=%llu audio_calls=%llu sample_rate=%u audio_hz=%.1f\n",
                         static_cast<long long>(elapsed),
                         static_cast<unsigned long long>(twine_rt64::get_dl_count()),
                         static_cast<unsigned long long>(twine_rt64::get_frame_count()),
                         static_cast<unsigned long long>(acalls),
                         srate,
                         ahz);
            if (g_host.test_bug_report) {
                capture_bug_report_media(false);
                char zip_out[768] = {0};
                if (TwineBugReport_Save("Automated smoke bug report test", true, true, zip_out, sizeof(zip_out))) {
                    std::error_code ec;
                    const auto sz = std::filesystem::file_size(zip_out, ec);
                    if (!ec && sz > 0) {
                        std::filesystem::remove(zip_out, ec);
                        std::fprintf(stdout, "[TEST_BUG_REPORT] OK (%llu bytes, auto-cleaned)\n",
                                     static_cast<unsigned long long>(sz));
                    } else {
                        std::fprintf(stderr, "[TEST_BUG_REPORT] FAILED (missing/empty ZIP: %s)\n", zip_out);
                    }
                } else {
                    std::fprintf(stderr, "[TEST_BUG_REPORT] FAILED\n");
                }
            }
            std::fflush(stdout);
            ultramodern::quit();
        }
    }
}

static LONG CALLBACK twine_vectored_crash_handler(EXCEPTION_POINTERS* info) {
    if (!info || !info->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION &&
        code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != EXCEPTION_STACK_OVERFLOW) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    static std::atomic<bool> already_dumped{false};
    if (already_dumped.exchange(true)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    HANDLE proc = GetCurrentProcess();
    SymInitialize(proc, nullptr, TRUE);
    std::fprintf(stderr, "\n[CRASH] Code=0x%08lX Addr=%p Info1=0x%llX Thread=%lu\n",
                 code, info->ExceptionRecord->ExceptionAddress,
                 info->ExceptionRecord->NumberParameters >= 2
                     ? static_cast<unsigned long long>(info->ExceptionRecord->ExceptionInformation[1])
                     : 0ULL,
                 GetCurrentThreadId());
    void* stack[32] = {};
    USHORT frames = CaptureStackBackTrace(0, 32, stack, nullptr);
    char sym_buf[sizeof(SYMBOL_INFO) + 256] = {};
    auto* sym = reinterpret_cast<SYMBOL_INFO*>(sym_buf);
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);
    sym->MaxNameLen = 255;
    for (USHORT i = 0; i < frames; i++) {
        DWORD64 disp = 0;
        if (SymFromAddr(proc, reinterpret_cast<DWORD64>(stack[i]), &disp, sym)) {
            std::fprintf(stderr, "  #%02u %s + 0x%llX (%p)\n", i, sym->Name, disp, stack[i]);
        } else {
            std::fprintf(stderr, "  #%02u %p\n", i, stack[i]);
        }
    }
    std::fflush(stderr);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void enable_windows_per_monitor_dpi_v2() {
    if (HMODULE user32 = GetModuleHandleA("user32.dll")) {
        using SetDpiCtxFn = BOOL(WINAPI*)(HANDLE);
        if (auto* fn = reinterpret_cast<SetDpiCtxFn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"))) {
            /* DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 == (DPI_AWARENESS_CONTEXT)-4 */
            if (fn(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) {
                return;
            }
        }
    }
    SetProcessDPIAware();
}

int main(int argc, char** argv) {
    if (const char* verbose_env = std::getenv("GOLEM_VERBOSE_TERMINAL")) {
        if (std::strcmp(verbose_env, "1") == 0) {
            if (AllocConsole()) {
                std::freopen("CONOUT$", "w", stdout);
                std::freopen("CONOUT$", "w", stderr);
                SetConsoleTitleA("007: The World Is Not Enough — Verbose Terminal");
            }
        }
    }
    enable_windows_per_monitor_dpi_v2();
    AddVectoredExceptionHandler(1, twine_vectored_crash_handler);
    const char* cli_rom = nullptr;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
            cli_rom = argv[++i];
            g_host.cli_rom_override = cli_rom;
        } else if (std::strcmp(argv[i], "--smoke-seconds") == 0 && i + 1 < argc) {
            g_host.smoke_seconds = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--smoke-frames") == 0 && i + 1 < argc) {
            int f = std::atoi(argv[++i]);
            g_host.smoke_seconds = (f > 0) ? ((f + 59) / 60) : 5;
        } else if (std::strcmp(argv[i], "--test-bug-report") == 0) {
            g_host.test_bug_report = true;
            if (g_host.smoke_seconds <= 0) g_host.smoke_seconds = 5;
        } else if (std::strcmp(argv[i], "--test-savestate") == 0) {
            g_host.test_savestate = true;
            if (g_host.smoke_seconds < 10) g_host.smoke_seconds = 10;
        }
    }

    g_host.port_root = resolve_port_root();
    g_host.userdata_dir = g_host.port_root + "\\userdata";
    g_host.memcard_dir = g_host.userdata_dir + "\\memcard";
    g_host.quicksaves_dir = g_host.userdata_dir + "\\quicksaves";
    g_host.reports_dir = g_host.userdata_dir + "\\reports";
    g_host.rt64_dir = g_host.userdata_dir + "\\rt64";
    g_host.settings_path = g_host.userdata_dir + "\\settings.json";

    std::filesystem::create_directories(g_host.userdata_dir);
    std::filesystem::create_directories(g_host.memcard_dir);
    std::filesystem::create_directories(g_host.quicksaves_dir);
    std::filesystem::create_directories(g_host.reports_dir);
    std::filesystem::create_directories(g_host.rt64_dir);

    TwineSettings_InitDefaults(&g_host.settings);
    if (!TwineSettings_Load(g_host.settings_path.c_str(), &g_host.settings)) {
        TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
    }
    g_host.settings.gameplay_mods.enabled = true;
    TwineMods_Init(g_host.port_root.c_str(), &g_host.settings.gameplay_mods, 0);

    std::fprintf(stdout, "[Port] Mods: %d/%d mods/ folders active (A->Z)\n",
                 TwineMods_ActiveCount(), TwineMods_TotalCount());
    std::fflush(stdout);

    std::string rom_path = (cli_rom && cli_rom[0])
                               ? std::string(cli_rom)
                               : std::string(g_host.settings.rom_path);

    std::vector<uint8_t> rom_bytes;
    bool rom_loaded = !rom_path.empty() && load_rom_readonly_to_z64(rom_path, rom_bytes);
    if (!rom_loaded && (!cli_rom || !cli_rom[0])) {
        namespace fs = std::filesystem;
        std::vector<fs::path> candidates;
        const fs::path exe_dir = resolve_exe_dir_path();
        fs::path port_root = exe_dir;
        if (port_root.filename() == "out" || port_root.filename() == "OUT") {
            port_root = port_root.parent_path();
        }
        append_drop_rom_here_candidates(exe_dir, port_root, candidates);
        const char* default_rom = port_default_rom_path();
        if (default_rom && default_rom[0] && rom_path != default_rom) {
            candidates.emplace_back(reinterpret_cast<const char8_t*>(default_rom));
        }
        const fs::path rel_n64_dir = port_root / ".." / ".." / "roms" / "n64";
        static const char* const kRomNames[] = {
            "007 The World Is Not Enough.v64",
            "007 The World Is Not Enough.z64",
            "007 The World Is Not Enough.n64",
        };
        for (const char* name : kRomNames) {
            candidates.push_back(rel_n64_dir / name);
        }
        for (const fs::path& raw_cand : candidates) {
            std::error_code ec;
            fs::path norm = fs::weakly_canonical(raw_cand, ec);
            if (ec || norm.empty()) {
                norm = raw_cand.lexically_normal();
            }
            ec.clear();
            if (!fs::exists(norm, ec) || ec) {
                continue;
            }
            const auto cand_u8 = norm.u8string();
            const std::string cand_str(reinterpret_cast<const char*>(cand_u8.data()), cand_u8.size());
            if (cand_str == rom_path) {
                continue;
            }
            if (load_rom_readonly_to_z64(cand_str, rom_bytes)) {
                rom_path = cand_str;
                std::snprintf(g_host.settings.rom_path, sizeof(g_host.settings.rom_path), "%s", cand_str.c_str());
                TwineSettings_Save(g_host.settings_path.c_str(), &g_host.settings);
                std::fprintf(stdout, "[Port] Auto-discovered ROM and updated settings.json: %s\n", cand_str.c_str());
                std::fflush(stdout);
                rom_loaded = true;
                break;
            }
        }
    }
    if (!rom_loaded) {
        std::fprintf(stderr,
                     "[FATAL] Failed to open read-only N64 ROM (%s). Drop your retail N64 ROM (.z64/.v64/.n64) into 'drop rom here', pass --rom <path>, or launch via Golem.\n",
                     rom_path.empty() ? "<none>" : rom_path.c_str());
        return 2;
    }
    if (rom_bytes.size() >= 0x34) {
        char id_buf[5] = {
            static_cast<char>(rom_bytes[0x3B]),
            static_cast<char>(rom_bytes[0x3C]),
            static_cast<char>(rom_bytes[0x3D]),
            static_cast<char>(rom_bytes[0x3E]),
            '\0',
        };
        g_host.rom_id = id_buf;
    }
    std::fprintf(stdout, "[Port] Loaded read-only ROM (%zu bytes, id=%s): %s\n",
                 rom_bytes.size(), g_host.rom_id.c_str(), rom_path.c_str());
    std::fflush(stdout);
    TwineSaveState_Configure(g_host.quicksaves_dir.c_str(), g_host.rom_id.c_str());

    SDL_SetHint(SDL_HINT_VIDEO_MINIMIZE_ON_FOCUS_LOSS, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint("SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD", "1");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "[FATAL] SDL_Init failed: %s\n", SDL_GetError());
        return 3;
    }
    timeBeginPeriod(1);
    SDL_StopTextInput();

    if (const char* dw = std::getenv("GOLEM_DISPLAY_WIDTH")) {
        if (const char* dh = std::getenv("GOLEM_DISPLAY_HEIGHT")) {
            const int ew = std::atoi(dw);
            const int eh = std::atoi(dh);
            if (ew >= 320 && eh >= 240) {
                g_host.desktop_w = ew;
                g_host.desktop_h = eh;
            }
        }
    } else {
        SDL_DisplayMode desktop_mode{};
        if (SDL_GetDesktopDisplayMode(0, &desktop_mode) == 0 && desktop_mode.w > 0 && desktop_mode.h > 0) {
            g_host.desktop_w = desktop_mode.w;
            g_host.desktop_h = desktop_mode.h;
        }
    }

    int win_w = g_host.desktop_w;
    int win_h = g_host.desktop_h;
    if (g_host.settings.video.display_mode == TWINE_DISPLAY_WINDOWED &&
        !g_host.settings.video.native_res &&
        g_host.settings.video.width > 0 && g_host.settings.video.height > 0) {
        win_w = g_host.settings.video.width;
        win_h = g_host.settings.video.height;
    }
    Uint32 win_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN | SDL_WINDOW_VULKAN;
    if (g_host.settings.video.display_mode == TWINE_DISPLAY_FULLSCREEN) {
        win_flags |= SDL_WINDOW_FULLSCREEN;
    } else if (g_host.settings.video.display_mode == TWINE_DISPLAY_BORDERLESS) {
        win_flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }

    const char* win_title = "007: The World Is Not Enough — PC Port";

    g_host.window = SDL_CreateWindow(
        win_title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win_w,
        win_h,
        win_flags);
    if (!g_host.window) {
        std::fprintf(stderr, "[FATAL] SDL_CreateWindow failed: %s\n", SDL_GetError());
        timeEndPeriod(1);
        SDL_Quit();
        return 4;
    }
    TwineOverlay_SetMainWindow(g_host.window);
    TwineCursor_Init(g_host.desktop_h);

    SDL_SysWMinfo wm_info{};
    SDL_VERSION(&wm_info.version);
    if (!SDL_GetWindowWMInfo(g_host.window, &wm_info)) {
        std::fprintf(stderr, "[FATAL] SDL_GetWindowWMInfo failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(g_host.window);
        timeEndPeriod(1);
        SDL_Quit();
        return 5;
    }

    twine_input::init(&g_host.settings.controls);
    twine_audio::apply_settings(&g_host.settings.audio);
    twine_host_set_widescreen(g_host.settings.video.widescreen ? 1 : 0);
    twine_host_set_enhanced_visuals(g_host.settings.video.enhanced_visuals ? 1 : 0);
    twine_rt64::set_data_dir(g_host.rt64_dir);
    twine_rt64::set_prefer_internal_scale(compute_effective_internal_scale());
    twine_rt64::set_target_fps_cap(g_host.settings.video.fps_cap);
    twine_rt64::set_texture_filter(g_host.settings.video.texture_filter);
    ultramodern::renderer::set_graphics_config(build_ultramodern_gfx_config(g_host.settings.video, false));

    recomp::set_rom_contents(std::move(rom_bytes));
    recomp::register_config_path(g_host.memcard_dir);
    twine_register_overlays();

    recomp::GameEntry entry{};
    entry.rom_hash = 0;
    entry.internal_name = "007 TWINE";
    entry.display_name = "007: The World Is Not Enough";
    entry.game_id = std::u8string(u8"twine_us");
    entry.mod_game_id = "twine";
    entry.save_type = recomp::SaveType::AllowAll;
    entry.is_enabled = true;
    entry.entrypoint_address = static_cast<gpr>(static_cast<int32_t>(0x80000400u));
    entry.entrypoint = recomp_entrypoint;
    entry.on_init_callback = [](uint8_t* rdram, recomp_context*) {
        constexpr int32_t osTvType = static_cast<int32_t>(0x80000300u);
        constexpr int32_t osRomBase = static_cast<int32_t>(0x80000308u);
        constexpr int32_t osMemSize = static_cast<int32_t>(0x80000318u);
        MEM_W(osTvType, 0) = 1;           /* OS_TV_NTSC */
        MEM_W(osRomBase, 0) = 0xB0000000u; /* osRomBase */
        MEM_W(osMemSize, 0) = 0x00800000u; /* osMemSize = 8MB */
        twine_unload_ipl3_overlays();
    };
    recomp::register_game(entry);

    recomp::Configuration cfg{};
    cfg.argc = argc;
    cfg.argv = argv;
    cfg.project_version = recomp::Version{1, 0, 0, ""};
    cfg.window_handle = ultramodern::renderer::WindowHandle{
        .window = wm_info.info.win.window,
        .thread_id = GetCurrentThreadId(),
    };
    cfg.rsp_callbacks = recomp::rsp::callbacks_t{
        .get_rsp_microcode = get_rsp_microcode_cb,
    };
    cfg.renderer_callbacks = twine_rt64::make_callbacks();
    cfg.audio_callbacks = twine_audio::make_callbacks();
    cfg.input_callbacks = twine_input::make_callbacks();
    cfg.gfx_callbacks = ultramodern::gfx_callbacks_t{
        .create_gfx = nullptr,
        .create_window = nullptr,
        .update_gfx = on_update_gfx,
    };
    cfg.events_callbacks = ultramodern::events::callbacks_t{
        .vi_callback = nullptr,
        .gfx_init_callback = on_gfx_init,
    };
    cfg.error_handling_callbacks = ultramodern::error_handling::callbacks_t{
        .message_box = on_message_box,
    };
    cfg.threads_callbacks = ultramodern::threads::callbacks_t{
        .get_game_thread_name = on_thread_name,
    };

    recomp::start(cfg);

    TwineOverlay_Shutdown();
    TwineCursor_Shutdown();
    twine_audio::shutdown();
    twine_input::shutdown();
    if (g_host.window) {
        SDL_DestroyWindow(g_host.window);
        g_host.window = nullptr;
    }
    timeEndPeriod(1);
    SDL_Quit();

    if (g_host.reload_requested) {
        char self_exe[MAX_PATH] = {0};
        DWORD len = GetModuleFileNameA(nullptr, self_exe, MAX_PATH - 1);
        if (len > 0) {
            self_exe[len] = '\0';
            std::string cmd = std::string("\"") + self_exe + "\"";
            if (!g_host.cli_rom_override.empty()) {
                cmd += " --rom \"" + g_host.cli_rom_override + "\"";
            }
            STARTUPINFOA si{};
            PROCESS_INFORMATION pi{};
            si.cb = sizeof(si);
            std::vector<char> mut_cmd(cmd.begin(), cmd.end());
            mut_cmd.push_back('\0');
            if (CreateProcessA(self_exe, mut_cmd.data(), nullptr, nullptr, FALSE,
                               0, nullptr, nullptr, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, INFINITE);
                DWORD exit_code = 0;
                GetExitCodeProcess(pi.hProcess, &exit_code);
                CloseHandle(pi.hThread);
                CloseHandle(pi.hProcess);
                return static_cast<int>(exit_code);
            }
        }
    }
    return 0;
}
