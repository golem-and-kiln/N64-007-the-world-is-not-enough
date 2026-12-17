#include "rt64_context.hpp"

#include "hle/rt64_application.h"
#include "librecomp/game.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace twine_rt64 {

static std::mutex g_cfg_mutex;
static std::filesystem::path g_data_dir = "userdata/rt64";
static int g_internal_scale = 2;
static int g_fps_cap = 60;
static int g_texture_filter = 0;

static std::atomic<uint64_t> g_dl_count{0};
static std::atomic<uint64_t> g_frame_count{0};
static std::string g_last_error;

void set_data_dir(const std::filesystem::path& dir) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_data_dir = dir;
}

void set_prefer_internal_scale(int scale) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_internal_scale = std::clamp(scale, 1, 4);
}

void set_target_fps_cap(int fps_cap) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_fps_cap = fps_cap;
}

void set_texture_filter(int filter_mode) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_texture_filter = filter_mode;
}

uint64_t get_dl_count() {
    return g_dl_count.load(std::memory_order_relaxed);
}

uint64_t get_frame_count() {
    return g_frame_count.load(std::memory_order_relaxed);
}

std::string get_last_error() {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    return g_last_error;
}

static void record_error(const std::string& msg) {
    std::lock_guard<std::mutex> lock(g_cfg_mutex);
    g_last_error = msg;
}

static RT64::UserConfiguration::Antialiasing map_aa(ultramodern::renderer::Antialiasing aa) {
    switch (aa) {
        case ultramodern::renderer::Antialiasing::MSAA2X: return RT64::UserConfiguration::Antialiasing::MSAA2X;
        case ultramodern::renderer::Antialiasing::MSAA4X: return RT64::UserConfiguration::Antialiasing::MSAA4X;
        case ultramodern::renderer::Antialiasing::MSAA8X: return RT64::UserConfiguration::Antialiasing::MSAA8X;
        default: return RT64::UserConfiguration::Antialiasing::None;
    }
}

static void apply_graphics_config(RT64::UserConfiguration& cfg, const ultramodern::renderer::GraphicsConfig& src) {
    int pref_scale = 2;
    int pref_fps = 60;
    int tex_filter = 0;
    {
        std::lock_guard<std::mutex> lock(g_cfg_mutex);
        pref_scale = g_internal_scale;
        pref_fps = g_fps_cap;
        tex_filter = g_texture_filter;
    }

    /* This RT64 build targets Vulkan + SPIR-V cleanly under MinGW */
    cfg.graphicsAPI = RT64::UserConfiguration::GraphicsAPI::Vulkan;
    cfg.developerMode = false;
    cfg.internalColorFormat = RT64::UserConfiguration::InternalColorFormat::High;
    cfg.upscale2D = RT64::UserConfiguration::Upscale2D::ScaledOnly;
    cfg.filtering = (tex_filter == 1) ? RT64::UserConfiguration::Filtering::Nearest
                                      : RT64::UserConfiguration::Filtering::Linear;
    cfg.threePointFiltering = (tex_filter == 0);

    switch (src.res_option) {
        case ultramodern::renderer::Resolution::Original:
            cfg.resolution = RT64::UserConfiguration::Resolution::Original;
            cfg.resolutionMultiplier = 1.0;
            cfg.downsampleMultiplier = 1;
            break;
        case ultramodern::renderer::Resolution::Original2x:
            cfg.resolution = RT64::UserConfiguration::Resolution::Manual;
            cfg.resolutionMultiplier = static_cast<double>(std::max(pref_scale, 2));
            cfg.downsampleMultiplier = 1;
            break;
        case ultramodern::renderer::Resolution::Auto:
        default:
            cfg.resolution = RT64::UserConfiguration::Resolution::WindowIntegerScale;
            cfg.resolutionMultiplier = static_cast<double>(pref_scale);
            cfg.downsampleMultiplier = 1;
            break;
    }

    cfg.aspectRatio = (src.ar_option == ultramodern::renderer::AspectRatio::Expand)
                          ? RT64::UserConfiguration::AspectRatio::Expand
                          : RT64::UserConfiguration::AspectRatio::Original;
    cfg.extAspectRatio = cfg.aspectRatio;
    cfg.antialiasing = map_aa(src.msaa_option);

    if (src.rr_option == ultramodern::renderer::RefreshRate::Manual) {
        cfg.refreshRate = RT64::UserConfiguration::RefreshRate::Manual;
        cfg.refreshRateTarget = (src.rr_manual_value > 0) ? src.rr_manual_value : std::max(60, pref_fps);
    } else if (src.rr_option == ultramodern::renderer::RefreshRate::Display) {
        cfg.refreshRate = RT64::UserConfiguration::RefreshRate::Display;
    } else {
        cfg.refreshRate = RT64::UserConfiguration::RefreshRate::Original;
    }

    cfg.displayBuffering = RT64::UserConfiguration::DisplayBuffering::Triple;
}

static ultramodern::renderer::SetupResult map_setup_result(RT64::Application::SetupResult r) {
    switch (r) {
        case RT64::Application::SetupResult::Success:
            return ultramodern::renderer::SetupResult::Success;
        case RT64::Application::SetupResult::DynamicLibrariesNotFound:
            return ultramodern::renderer::SetupResult::DynamicLibrariesNotFound;
        case RT64::Application::SetupResult::InvalidGraphicsAPI:
            return ultramodern::renderer::SetupResult::InvalidGraphicsAPI;
        case RT64::Application::SetupResult::GraphicsAPINotFound:
            return ultramodern::renderer::SetupResult::GraphicsAPINotFound;
        case RT64::Application::SetupResult::GraphicsDeviceNotFound:
        default:
            return ultramodern::renderer::SetupResult::GraphicsDeviceNotFound;
    }
}

static void noop_check_interrupts() {
}

class TwineRt64Context final : public ultramodern::renderer::RendererContext {
public:
    TwineRt64Context(uint8_t* rdram, ultramodern::renderer::WindowHandle window_handle, bool developer_mode)
        : rdram_(rdram) {
        setup_result = ultramodern::renderer::SetupResult::GraphicsDeviceNotFound;
        chosen_api = ultramodern::renderer::GraphicsApi::Vulkan;

        std::span<const uint8_t> rom = recomp::get_rom();
        if (rom.size() >= rom_header_.size()) {
            std::memcpy(rom_header_.data(), rom.data(), rom_header_.size());
        }

        auto* vi = ultramodern::renderer::get_vi_regs();

        RT64::Application::Core core{};
        core.window = window_handle.window;
        core.HEADER = rom_header_.data();
        core.RDRAM = rdram_;
        core.DMEM = dmem_.data();
        core.IMEM = imem_.data();
        core.MI_INTR_REG = &mi_intr_reg_;
        core.DPC_START_REG = &dpc_regs_[0];
        core.DPC_END_REG = &dpc_regs_[1];
        core.DPC_CURRENT_REG = &dpc_regs_[2];
        core.DPC_STATUS_REG = &dpc_regs_[3];
        core.DPC_CLOCK_REG = &dpc_regs_[4];
        core.DPC_BUFBUSY_REG = &dpc_regs_[5];
        core.DPC_PIPEBUSY_REG = &dpc_regs_[6];
        core.DPC_TMEM_REG = &dpc_regs_[7];
        core.VI_STATUS_REG = reinterpret_cast<uint32_t*>(&vi->VI_STATUS_REG);
        core.VI_ORIGIN_REG = reinterpret_cast<uint32_t*>(&vi->VI_ORIGIN_REG);
        core.VI_WIDTH_REG = reinterpret_cast<uint32_t*>(&vi->VI_WIDTH_REG);
        core.VI_INTR_REG = reinterpret_cast<uint32_t*>(&vi->VI_INTR_REG);
        core.VI_V_CURRENT_LINE_REG = reinterpret_cast<uint32_t*>(&vi->VI_V_CURRENT_LINE_REG);
        core.VI_TIMING_REG = reinterpret_cast<uint32_t*>(&vi->VI_TIMING_REG);
        core.VI_V_SYNC_REG = reinterpret_cast<uint32_t*>(&vi->VI_V_SYNC_REG);
        core.VI_H_SYNC_REG = reinterpret_cast<uint32_t*>(&vi->VI_H_SYNC_REG);
        core.VI_LEAP_REG = reinterpret_cast<uint32_t*>(&vi->VI_LEAP_REG);
        core.VI_H_START_REG = reinterpret_cast<uint32_t*>(&vi->VI_H_START_REG);
        core.VI_V_START_REG = reinterpret_cast<uint32_t*>(&vi->VI_V_START_REG);
        core.VI_V_BURST_REG = reinterpret_cast<uint32_t*>(&vi->VI_V_BURST_REG);
        core.VI_X_SCALE_REG = reinterpret_cast<uint32_t*>(&vi->VI_X_SCALE_REG);
        core.VI_Y_SCALE_REG = reinterpret_cast<uint32_t*>(&vi->VI_Y_SCALE_REG);
        core.checkInterrupts = noop_check_interrupts;

        RT64::ApplicationConfiguration app_cfg{};
        {
            std::lock_guard<std::mutex> lock(g_cfg_mutex);
            app_cfg.dataPath = g_data_dir;
        }
        app_cfg.appId = "twine_rt64";
        app_cfg.detectDataPath = false;
        app_cfg.useConfigurationFile = false;

        std::error_code ec;
        std::filesystem::create_directories(app_cfg.dataPath, ec);

        app_ = std::make_unique<RT64::Application>(core, app_cfg);
        app_->emulatorConfig.framebuffer.renderToRAM = false;
        app_->emulatorConfig.framebuffer.copyWithGPU = true;
        app_->enhancementConfig.textureLOD.scale = false;
        const auto& gfx_cfg = ultramodern::renderer::get_graphics_config();
        apply_graphics_config(app_->userConfig, gfx_cfg);
        app_->userConfig.developerMode = developer_mode;

        if (gfx_cfg.api_option == ultramodern::renderer::GraphicsApi::D3D12) {
            std::fprintf(stderr, "[RT64] Requested D3D12; MinGW build uses Vulkan + SPIR-V.\n");
        }

        const uint32_t thread_id = static_cast<uint32_t>(window_handle.thread_id);
        RT64::Application::SetupResult res = app_->setup(thread_id);
        setup_result = map_setup_result(res);

        if (res == RT64::Application::SetupResult::Success) {
            app_->updateEmulatorConfig();
            app_->updateEnhancementConfig();
            valid_ = true;
            chosen_api = ultramodern::renderer::GraphicsApi::Vulkan;
            std::fprintf(stdout, "[RT64] Initialized Vulkan device cleanly.\n");
            std::fflush(stdout);
        } else {
            char err_buf[128];
            std::snprintf(err_buf, sizeof(err_buf), "RT64::Application::setup failed (code=%d)", static_cast<int>(res));
            record_error(err_buf);
            std::fprintf(stderr, "[RT64] %s\n", err_buf);
            std::fflush(stderr);
            app_.reset();
            valid_ = false;
        }
    }

    ~TwineRt64Context() override {
        shutdown();
    }

    bool valid() override {
        return valid_ && app_ != nullptr;
    }

    bool update_config(const ultramodern::renderer::GraphicsConfig& old_config,
                       const ultramodern::renderer::GraphicsConfig& new_config) override {
        if (!valid()) return false;
        const bool msaa_changed = (old_config.msaa_option != new_config.msaa_option);
        apply_graphics_config(app_->userConfig, new_config);
        app_->updateUserConfig(false);
        if (msaa_changed) {
            app_->updateMultisampling();
        }
        return true;
    }

    void enable_instant_present() override {
        if (!valid()) return;
        app_->enhancementConfig.presentation.mode = RT64::EnhancementConfiguration::Presentation::Mode::PresentEarly;
        app_->updateEnhancementConfig();
    }

    void send_dl(const OSTask* task) override {
        if (!valid() || !task) return;
        g_dl_count.fetch_add(1, std::memory_order_relaxed);
        const uint32_t ucode_text = static_cast<uint32_t>(task->t.ucode) & 0xFFFFFFu;
        const uint32_t ucode_data = static_cast<uint32_t>(task->t.ucode_data) & 0xFFFFFFu;
        const uint32_t dl_addr = static_cast<uint32_t>(task->t.data_ptr) & 0xFFFFFFu;
        app_->interpreter->loadUCodeGBI(ucode_text, ucode_data, true);
        app_->processDisplayLists(rdram_, dl_addr, 0, true);
    }

    void send_dummy_workload(uint32_t fb_address) override {
        (void)fb_address;
    }

    void update_screen() override {
        if (!valid()) return;
        g_frame_count.fetch_add(1, std::memory_order_relaxed);
        app_->updateScreen();
    }

    void shutdown() override {
        if (app_) {
            app_->end();
            app_.reset();
        }
        valid_ = false;
    }

    uint32_t get_display_framerate() const override {
        if (!valid_ || !app_->appWindow) return 60u;
        uint32_t rate = app_->appWindow->getRefreshRate();
        return rate > 0u ? rate : 60u;
    }

    float get_resolution_scale() const override {
        if (!valid_) return 1.0f;
        double mult = app_->userConfig.resolutionMultiplier;
        return mult > 0.0 ? static_cast<float>(mult) : 1.0f;
    }

private:
    uint8_t* rdram_ = nullptr;
    bool valid_ = false;
    std::unique_ptr<RT64::Application> app_;
    std::array<uint8_t, 64> rom_header_{};
    std::array<uint8_t, 0x1000> dmem_{};
    std::array<uint8_t, 0x1000> imem_{};
    uint32_t mi_intr_reg_ = 0;
    std::array<uint32_t, 8> dpc_regs_{};
};

static std::unique_ptr<ultramodern::renderer::RendererContext> create_render_context(
    uint8_t* rdram,
    ultramodern::renderer::WindowHandle window_handle,
    bool developer_mode) {
    return std::make_unique<TwineRt64Context>(rdram, window_handle, developer_mode);
}

static std::string get_graphics_api_name(ultramodern::renderer::GraphicsApi api) {
    switch (api) {
        case ultramodern::renderer::GraphicsApi::D3D12: return "Direct3D 12";
        case ultramodern::renderer::GraphicsApi::Vulkan: return "Vulkan";
        case ultramodern::renderer::GraphicsApi::Metal: return "Metal";
        default: return "Auto";
    }
}

ultramodern::renderer::callbacks_t make_callbacks() {
    return ultramodern::renderer::callbacks_t{
        .create_render_context = create_render_context,
        .get_graphics_api_name = get_graphics_api_name,
    };
}

} // namespace twine_rt64
