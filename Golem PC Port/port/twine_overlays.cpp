#include "librecomp/overlays.hpp"
#include "librecomp/sections.h"
#include "recomp.h"

#include "recomp_overlays.inl"

#include <atomic>
#include <cstdint>

#undef osPiStartDma_recomp

static std::atomic<uint32_t> g_active_ovl_rom{0u};
static std::atomic<uint32_t> g_active_ovl_size{0u};

extern "C" {

void osPiStartDma_recomp(uint8_t* rdram, recomp_context* ctx);

void twine_register_overlays(void) {
    recomp::overlays::overlay_section_table_data_t sections_data{};
    sections_data.code_sections = section_table;
    sections_data.num_code_sections = ARRLEN(section_table);
    sections_data.total_num_sections = num_sections;

    recomp::overlays::overlays_by_index_t overlays_data{};
    overlays_data.table = overlay_sections_by_index;
    overlays_data.len = ARRLEN(overlay_sections_by_index);

    recomp::overlays::register_overlays(sections_data, overlays_data);
}

void twine_unload_ipl3_overlays(void) {
    g_active_ovl_rom.store(0u, std::memory_order_relaxed);
    g_active_ovl_size.store(0u, std::memory_order_relaxed);
    unload_overlays((int32_t)0x800C0000u, 0x00060000u);
}

void twine_get_active_overlay(uint32_t* out_rom_addr, uint32_t* out_size) {
    if (out_rom_addr) *out_rom_addr = g_active_ovl_rom.load(std::memory_order_acquire);
    if (out_size) *out_size = g_active_ovl_size.load(std::memory_order_acquire);
}

void twine_restore_overlay(uint32_t rom_addr, uint32_t size) {
    unload_overlays((int32_t)0x80117740u, 0x00020000u);
    if (rom_addr != 0u && size != 0u) {
        load_overlays(rom_addr, (int32_t)0x80117740u, size);
        g_active_ovl_rom.store(rom_addr, std::memory_order_release);
        g_active_ovl_size.store(size, std::memory_order_release);
    } else {
        g_active_ovl_rom.store(0u, std::memory_order_release);
        g_active_ovl_size.store(0u, std::memory_order_release);
    }
}

void twine_osPiStartDma_bridge(uint8_t* rdram, recomp_context* ctx) {
    uint32_t direction = (uint32_t)ctx->r6;
    uint32_t devAddr = (uint32_t)ctx->r7 & 0x0FFFFFFFu;
    uint32_t dramAddr = (uint32_t)MEM_W(0x10, ctx->r29);

    if (direction == 0u && dramAddr == 0x80117740u) {
        for (size_t i = 2; i < ARRLEN(section_table); i++) {
            if (section_table[i].rom_addr == devAddr) {
                unload_overlays((int32_t)0x80117740u, 0x00020000u);
                load_overlays(devAddr, (int32_t)0x80117740u, section_table[i].size);
                g_active_ovl_rom.store(devAddr, std::memory_order_release);
                g_active_ovl_size.store(static_cast<uint32_t>(section_table[i].size), std::memory_order_release);
                break;
            }
        }
    }

    osPiStartDma_recomp(rdram, ctx);
}

} // extern "C"
