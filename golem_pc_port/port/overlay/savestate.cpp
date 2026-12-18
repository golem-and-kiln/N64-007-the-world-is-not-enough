#include "port/savestate.h"
#include "recomp.h"
#include "ultramodern/ultramodern.hpp"
#include "miniz/miniz.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace twine_audio {
void clear_queue();
}

extern "C" {
void twine_get_active_overlay(uint32_t* out_rom_addr, uint32_t* out_size);
void twine_restore_overlay(uint32_t rom_addr, uint32_t size);
}

namespace {

constexpr char kSaveMagic[4] = {'T', 'W', 'S', '3'};
constexpr uint32_t kSaveVersion = 1u;
constexpr uint32_t kRdramBytes = 0x00800000u;

struct TwineSaveHeader {
    char magic[4];
    uint32_t version;
    uint32_t rdram_raw_size;
    uint32_t rdram_comp_size;
    uint32_t overlay_rom_addr;
    uint32_t overlay_size;
    char rom_id[16];
};

enum PendingOp : int {
    OP_NONE = 0,
    OP_SAVE = 1,
    OP_LOAD = 2,
};

std::mutex g_ss_mutex;
std::string g_quicksaves_dir;
std::string g_rom_id = "NO7E";
std::atomic<int> g_pending_op{OP_NONE};
std::atomic<int> g_pending_slot{0};
std::string g_pending_status;

void set_status(const char* msg) {
    std::lock_guard<std::mutex> lock(g_ss_mutex);
    g_pending_status = msg ? msg : "";
}

std::string build_slot_path(const std::string& dir, int slot) {
    return dir + "\\slot_" + std::to_string(slot) + ".tws";
}

bool execute_save(uint8_t* rdram, int slot) {
    std::string dir;
    std::string rom_id;
    {
        std::lock_guard<std::mutex> lock(g_ss_mutex);
        dir = g_quicksaves_dir;
        rom_id = g_rom_id;
    }
    if (dir.empty()) {
        set_status("Quick Save failed: directory not configured");
        return false;
    }

    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    std::vector<uint8_t> raw_rdram;
    if (!ultramodern::savestate_capture_rdram(rdram, raw_rdram) || raw_rdram.size() != kRdramBytes) {
        set_status("Quick Save failed: RDRAM capture error");
        return false;
    }

    uint32_t ovl_rom = 0;
    uint32_t ovl_size = 0;
    twine_get_active_overlay(&ovl_rom, &ovl_size);

    mz_ulong comp_bound = mz_compressBound(kRdramBytes);
    std::vector<uint8_t> comp_buf(static_cast<size_t>(comp_bound));
    mz_ulong comp_len = comp_bound;
    int zrc = mz_compress2(comp_buf.data(), &comp_len, raw_rdram.data(), kRdramBytes, 1);
    if (zrc != MZ_OK || comp_len == 0) {
        set_status("Quick Save failed: compression error");
        return false;
    }

    TwineSaveHeader hdr{};
    std::memcpy(hdr.magic, kSaveMagic, sizeof(kSaveMagic));
    hdr.version = kSaveVersion;
    hdr.rdram_raw_size = kRdramBytes;
    hdr.rdram_comp_size = static_cast<uint32_t>(comp_len);
    hdr.overlay_rom_addr = ovl_rom;
    hdr.overlay_size = ovl_size;
    std::snprintf(hdr.rom_id, sizeof(hdr.rom_id), "%s", rom_id.c_str());

    const std::string dst_path = build_slot_path(dir, slot);
    const std::string tmp_path = dst_path + ".tmp";
    FILE* fp = std::fopen(tmp_path.c_str(), "wb");
    if (!fp) {
        set_status("Quick Save failed: unable to write slot file");
        return false;
    }
    const bool ok =
        std::fwrite(&hdr, sizeof(hdr), 1, fp) == 1 &&
        std::fwrite(comp_buf.data(), 1, static_cast<size_t>(comp_len), fp) == static_cast<size_t>(comp_len);
    std::fclose(fp);

    if (!ok || !MoveFileExA(tmp_path.c_str(), dst_path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        std::filesystem::remove(tmp_path, ec);
        set_status("Quick Save failed: atomic rename failed");
        return false;
    }

    const double comp_mb = static_cast<double>(comp_len) / (1024.0 * 1024.0);
    std::fprintf(stdout,
                 "[SaveState] Saved slot %d (raw=8.00 MB, compressed=%.2f MB, overlay=0x%08X)\n",
                 slot, comp_mb, ovl_rom);
    std::fflush(stdout);

    char msg[128];
    std::snprintf(msg, sizeof(msg), "Quick Saved slot %d (%.2f MB)", slot, comp_mb);
    set_status(msg);
    return true;
}

bool execute_load(uint8_t* rdram, uint32_t current_sp, int slot) {
    std::string dir;
    std::string rom_id;
    {
        std::lock_guard<std::mutex> lock(g_ss_mutex);
        dir = g_quicksaves_dir;
        rom_id = g_rom_id;
    }
    if (dir.empty()) {
        set_status("Quick Load failed: directory not configured");
        return false;
    }

    const std::string path = build_slot_path(dir, slot);
    FILE* fp = std::fopen(path.c_str(), "rb");
    if (!fp) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), "Quick Load failed: no save in slot %d", slot);
        set_status(msg);
        return false;
    }

    TwineSaveHeader hdr{};
    if (std::fread(&hdr, sizeof(hdr), 1, fp) != 1 ||
        std::memcmp(hdr.magic, kSaveMagic, sizeof(kSaveMagic)) != 0 ||
        hdr.version != kSaveVersion ||
        hdr.rdram_raw_size != kRdramBytes ||
        hdr.rdram_comp_size == 0 ||
        hdr.rdram_comp_size > kRdramBytes * 2u) {
        std::fclose(fp);
        set_status("Quick Load failed: invalid or incompatible save slot");
        return false;
    }
    if (hdr.rom_id[0] != '\0' && rom_id != hdr.rom_id) {
        std::fclose(fp);
        set_status("Quick Load failed: ROM ID mismatch");
        return false;
    }

    std::vector<uint8_t> comp_buf(hdr.rdram_comp_size);
    const bool read_ok = std::fread(comp_buf.data(), 1, hdr.rdram_comp_size, fp) == hdr.rdram_comp_size;
    std::fclose(fp);
    if (!read_ok) {
        set_status("Quick Load failed: truncated save file");
        return false;
    }

    std::vector<uint8_t> raw_rdram(kRdramBytes);
    mz_ulong raw_len = kRdramBytes;
    if (mz_uncompress(raw_rdram.data(), &raw_len, comp_buf.data(), hdr.rdram_comp_size) != MZ_OK ||
        raw_len != kRdramBytes) {
        set_status("Quick Load failed: decompression error");
        return false;
    }

    twine_restore_overlay(hdr.overlay_rom_addr, hdr.overlay_size);

    /* Preserve TWINE's live scheduler/task/retrace handshake state across RDRAM restore */
    constexpr ultramodern::SavestatePreservedRange kTwinePreserve[] = {
        {0x800B1D70u, 4u},   /* gRender_DrawFrameScene_Counter_1 / Counter_2 */
        {0x800DD790u, 24u},  /* gScheduler_TaskThreadMain_Block_1..gInput_SchedActiveFlags */
        {0x800E0710u, 4u},   /* gScheduler_TaskThreadMain_Buffer */
        {0x80112FD0u, 4u},   /* gScheduler_TaskThreadMain_Flag */
    };

    if (!ultramodern::savestate_restore_rdram(
            rdram,
            raw_rdram.data(),
            raw_rdram.size(),
            current_sp,
            kTwinePreserve,
            sizeof(kTwinePreserve) / sizeof(kTwinePreserve[0]))) {
        set_status("Quick Load failed: RDRAM restore error");
        return false;
    }

    twine_audio::clear_queue();
    std::fprintf(stdout, "[SaveState] Loaded slot %d (overlay=0x%08X)\n", slot, hdr.overlay_rom_addr);
    std::fflush(stdout);

    char msg[128];
    std::snprintf(msg, sizeof(msg), "Quick Loaded slot %d", slot);
    set_status(msg);
    return true;
}

} // namespace

extern "C" {

void TwineSaveState_Configure(const char *quicksaves_dir, const char *rom_id) {
    std::lock_guard<std::mutex> lock(g_ss_mutex);
    g_quicksaves_dir = quicksaves_dir ? quicksaves_dir : "";
    if (rom_id && rom_id[0]) {
        g_rom_id = rom_id;
    }
}

bool TwineSaveState_RequestSave(int slot) {
    if (slot < 0 || slot > 9) return false;
    {
        std::lock_guard<std::mutex> lock(g_ss_mutex);
        if (g_quicksaves_dir.empty()) return false;
    }
    g_pending_slot.store(slot, std::memory_order_release);
    g_pending_op.store(OP_SAVE, std::memory_order_release);
    return true;
}

bool TwineSaveState_RequestLoad(int slot) {
    if (slot < 0 || slot > 9) return false;
    if (!TwineSaveState_HasSlot(slot)) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), "No save found in slot %d", slot);
        set_status(msg);
        return false;
    }
    g_pending_slot.store(slot, std::memory_order_release);
    g_pending_op.store(OP_LOAD, std::memory_order_release);
    return true;
}

bool TwineSaveState_HasSlot(int slot) {
    if (slot < 0 || slot > 9) return false;
    std::string dir;
    {
        std::lock_guard<std::mutex> lock(g_ss_mutex);
        dir = g_quicksaves_dir;
    }
    if (dir.empty()) return false;
    std::error_code ec;
    return std::filesystem::exists(build_slot_path(dir, slot), ec);
}

bool TwineSaveState_ConsumeStatus(char *out_msg, size_t cap) {
    std::lock_guard<std::mutex> lock(g_ss_mutex);
    if (g_pending_status.empty()) {
        return false;
    }
    if (out_msg && cap > 0) {
        std::snprintf(out_msg, cap, "%s", g_pending_status.c_str());
    }
    g_pending_status.clear();
    return true;
}

bool TwineSaveState_SaveSlot(const char *savestate_dir, int slot, const TwinePortSettings *settings, const TwineOverlayStats *stats) {
    (void)settings;
    TwineSaveState_Configure(savestate_dir, (stats && stats->rom_id) ? stats->rom_id : nullptr);
    return TwineSaveState_RequestSave(slot);
}

bool TwineSaveState_LoadSlot(const char *savestate_dir, int slot, TwinePortSettings *settings) {
    (void)settings;
    if (savestate_dir && savestate_dir[0]) {
        std::lock_guard<std::mutex> lock(g_ss_mutex);
        if (g_quicksaves_dir.empty()) {
            g_quicksaves_dir = savestate_dir;
        }
    }
    return TwineSaveState_RequestLoad(slot);
}

void twine_hook_poll_savestate(uint8_t* rdram, recomp_context* ctx) {
    const int op = g_pending_op.load(std::memory_order_acquire);
    if (op == OP_NONE) {
        return;
    }
    int expected = op;
    if (!g_pending_op.compare_exchange_strong(expected, OP_NONE, std::memory_order_acq_rel)) {
        return;
    }
    const int slot = g_pending_slot.load(std::memory_order_acquire);
    if (op == OP_SAVE) {
        execute_save(rdram, slot);
    } else if (op == OP_LOAD) {
        execute_load(rdram, ctx ? static_cast<uint32_t>(ctx->r29) : 0u, slot);
    }
}

} // extern "C"
