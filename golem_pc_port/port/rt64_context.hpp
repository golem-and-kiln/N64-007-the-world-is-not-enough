#ifndef TWINE_PORT_RT64_CONTEXT_HPP
#define TWINE_PORT_RT64_CONTEXT_HPP

#include <ultramodern/renderer_context.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>

namespace twine_rt64 {

void set_data_dir(const std::filesystem::path& dir);
void set_prefer_internal_scale(int scale);
void set_target_fps_cap(int fps_cap);
void set_texture_filter(int filter_mode);

uint64_t get_dl_count();
uint64_t get_frame_count();
std::string get_last_error();

ultramodern::renderer::callbacks_t make_callbacks();

} // namespace twine_rt64

#endif // TWINE_PORT_RT64_CONTEXT_HPP
