cmake_minimum_required(VERSION 3.22)
project(twine_pc_port LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

get_filename_component(_twine_default_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/../../toolchain" ABSOLUTE)
set(TWINE_TOOLCHAIN_DIR "${_twine_default_toolchain}" CACHE PATH "Golem toolchain root")
if(EXISTS "${TWINE_TOOLCHAIN_DIR}/shared/sdl2/x86_64-w64-mingw32/include/SDL2/SDL.h")
    set(_twine_default_sdl2 "${TWINE_TOOLCHAIN_DIR}/shared/sdl2/x86_64-w64-mingw32")
else()
    set(_twine_default_sdl2 "${TWINE_TOOLCHAIN_DIR}/pc/sdl2/x86_64-w64-mingw32")
endif()
set(TWINE_SDL2_ROOT "${_twine_default_sdl2}" CACHE PATH "Path to MinGW SDL2 prefix")
set(TWINE_RUNTIME_DIR "${TWINE_TOOLCHAIN_DIR}/n64/n64modernruntime" CACHE PATH "Path to N64ModernRuntime source")
set(TWINE_RUNTIME_BUILD "${TWINE_RUNTIME_DIR}/build_check" CACHE PATH "Path to prebuilt N64ModernRuntime archives")
set(TWINE_RT64_DIR "${TWINE_TOOLCHAIN_DIR}/n64/rt64" CACHE PATH "Path to RT64 source")
set(TWINE_RT64_BUILD "${TWINE_RT64_DIR}/build_check" CACHE PATH "Path to prebuilt RT64 archives")

# ---- 1. Recompiled N64 Code (N64Recomp + RSPRecomp MusyX audio microcode) -------------------------
file(GLOB TWINE_RECOMP_C_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated/funcs_*.c")
add_library(twine_recomp STATIC
    ${TWINE_RECOMP_C_SOURCES}
    "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated/lookup.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated/rsp_musyx.cpp"
)
target_include_directories(twine_recomp PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated"
    "${TWINE_RUNTIME_DIR}/N64Recomp/include"
    "${TWINE_RUNTIME_DIR}/ultramodern/include"
    "${TWINE_RUNTIME_DIR}/librecomp/include"
    "${TWINE_RUNTIME_DIR}/thirdparty"
)
target_compile_options(twine_recomp PRIVATE
    -O2
    -fno-strict-aliasing
    -Wno-everything
)
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated/rsp_musyx.cpp" PROPERTIES
    COMPILE_OPTIONS "-mssse3;-msse4.1;-O2;-Wno-everything"
)
if(WIN32)
    target_compile_definitions(twine_recomp PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---- 2. Third-party Dependencies (cJSON & Dear ImGui for Secondary F1 Window) -------------------
add_library(cjson STATIC
    third_party/cjson/cJSON.c
)
target_include_directories(cjson PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cjson")

add_library(imgui STATIC
    "${TWINE_RT64_DIR}/src/contrib/imgui/backends/imgui_impl_sdl2.cpp"
    "${TWINE_RT64_DIR}/src/contrib/imgui/backends/imgui_impl_sdlrenderer2.cpp"
)
target_include_directories(imgui PUBLIC
    "${TWINE_RT64_DIR}/src/contrib/imgui"
    "${TWINE_RT64_DIR}/src/contrib/imgui/backends"
    "${TWINE_SDL2_ROOT}/include"
    "${TWINE_SDL2_ROOT}/include/SDL2"
)
target_compile_definitions(imgui PUBLIC SDL_MAIN_HANDLED)
target_compile_options(imgui PRIVATE -Wno-deprecated-declarations)

set(GOLEM_OVERLAY_BUILD_IMGUI OFF CACHE BOOL "" FORCE)
set(GOLEM_OVERLAY_BUILD_PREVIEW OFF CACHE BOOL "" FORCE)
set(GOLEM_IMGUI_DIR "${TWINE_RT64_DIR}/src/contrib/imgui" CACHE PATH "" FORCE)
set(GOLEM_SDL2_ROOT "${TWINE_SDL2_ROOT}" CACHE PATH "" FORCE)
add_subdirectory("${TWINE_TOOLCHAIN_DIR}/bundled/golem-overlay" "${CMAKE_CURRENT_BINARY_DIR}/golem_overlay")

# ---- 3. Main PC Port Executable -> out/TwinePort.exe --------------
set(TWINE_PORT_SOURCES
    port/main.cpp
    port/cursor.cpp
    port/twine_overlays.cpp
    port/twine_libultra_shims.cpp
    port/mods/twine_gameplay_mods.cpp
    port/rt64_context.cpp
    port/audio_sdl.cpp
    port/input_bridge.cpp
    port/hotkeys.cpp
    port/input/controls.c
    port/overlay/settings.c
    port/overlay/savestate.cpp
    port/overlay/bug_media.c
    port/overlay/bug_report.c
    port/overlay/overlay.cpp
)

function(twine_configure_port_target target_name output_name enable_mods)
    add_executable(${target_name} ${TWINE_PORT_SOURCES})

    set_target_properties(${target_name} PROPERTIES
        OUTPUT_NAME "${output_name}"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/out"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/out"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}/out"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/out"
    )

    target_include_directories(${target_name} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/port"
        "${CMAKE_CURRENT_SOURCE_DIR}/port/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/recomp/generated"
        "${TWINE_SDL2_ROOT}/include"
        "${TWINE_SDL2_ROOT}/include/SDL2"
        "${TWINE_RUNTIME_DIR}/N64Recomp/include"
        "${TWINE_RUNTIME_DIR}/ultramodern/include"
        "${TWINE_RUNTIME_DIR}/librecomp/include"
        "${TWINE_RUNTIME_DIR}/thirdparty"
        "${TWINE_RUNTIME_DIR}/thirdparty/miniz"
        "${TWINE_RUNTIME_BUILD}/librecomp/miniz"
        "${TWINE_RUNTIME_DIR}/thirdparty/concurrentqueue"
        "${TWINE_RUNTIME_DIR}/thirdparty/o1heap"
        "${TWINE_RT64_DIR}/src"
        "${TWINE_RT64_DIR}/src/contrib"
        "${TWINE_RT64_DIR}/src/contrib/plume"
        "${TWINE_RT64_DIR}/src/contrib/hlslpp/include"
        "${TWINE_RT64_DIR}/src/contrib/imgui"
        "${TWINE_RT64_DIR}/src/contrib/imgui/backends"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/cjson"
    )

    target_compile_definitions(${target_name} PRIVATE
        SDL_MAIN_HANDLED
        RT64_DISABLE_D3D12
        HLSL_CPU=1
        NOMINMAX
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
        NTDDI_VERSION=0x0A000000
        TWINE_ENABLE_GAMEPLAY_MODS=${enable_mods}
    )

    target_compile_options(${target_name} PRIVATE
        $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra -Wno-unused-parameter -Wno-sign-compare>
        $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers>
    )

    target_link_options(${target_name} PRIVATE
        -mwindows
        -static-libgcc
        -static-libstdc++
    )

    target_link_libraries(${target_name} PRIVATE
        twine_recomp
        cjson
        imgui
        golem_overlay
        "${TWINE_RUNTIME_BUILD}/librecomp/liblibrecomp.a"
        "${TWINE_RUNTIME_BUILD}/ultramodern/libultramodern.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/miniz/libminiz.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/N64Recomp/libN64Recomp.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/N64Recomp/libLiveRecomp.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/N64Recomp/librabbitizer.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/N64Recomp/libSymbolLists.a"
        "${TWINE_RUNTIME_BUILD}/librecomp/N64Recomp/lib/fmt/libfmt.a"
        "${TWINE_RT64_BUILD}/rt64.a"
        "${TWINE_RT64_BUILD}/src/contrib/plume/libplume.a"
        "${TWINE_RT64_BUILD}/src/contrib/re-spirv/libre-spirv.a"
        "${TWINE_RT64_BUILD}/src/contrib/nativefiledialog-extended/src/libnfd.a"
        "${TWINE_RT64_BUILD}/src/contrib/zstd/build/cmake/lib/libzstd.a"
        "${TWINE_SDL2_ROOT}/lib/libSDL2.dll.a"
        shcore
        ole32
        uuid
        dwmapi
        winmm
        ws2_32
        comdlg32
        shell32
        gdi32
        user32
        advapi32
        dxgi
        dbghelp
        m
    )

    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TWINE_SDL2_ROOT}/bin/SDL2.dll"
            "${CMAKE_CURRENT_SOURCE_DIR}/out/SDL2.dll"
        COMMENT "Copying SDL2.dll alongside out/${output_name}.exe"
    )
endfunction()

twine_configure_port_target(TwinePort "TwinePort" 1)

# ---- 4. Standalone Unit Tests -> build/test_controls.exe (never placed in out/) -----------------
enable_testing()
add_executable(test_controls
    tests/test_controls.c
    port/input/controls.c
)
set_target_properties(test_controls PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
)
target_include_directories(test_controls PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/port/include"
)
target_compile_definitions(test_controls PRIVATE TWINE_CONTROLS_NO_SDL=1)
target_compile_options(test_controls PRIVATE -Wall -Wextra -Werror)
target_link_libraries(test_controls PRIVATE m)
add_test(NAME test_controls COMMAND test_controls)
