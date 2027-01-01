cmake_minimum_required(VERSION 3.16)

project(Reaper VERSION 0.2.0 LANGUAGES C)
# Keep a native test target, its direct links and CTest registration together.
function(reaper_add_native_test target test_name)
  cmake_parse_arguments(TEST "" "" "LINK_LIBRARIES" ${ARGN})
  add_executable(${target} ${TEST_UNPARSED_ARGUMENTS})
  if(TEST_LINK_LIBRARIES)
    target_link_libraries(${target} PRIVATE ${TEST_LINK_LIBRARIES})
  endif()
  add_test(NAME ${test_name} COMMAND ${target})
endfunction()


if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(REAPER_BUILD_FUZZERS "Build Clang libFuzzer targets for native Reaper frontend inputs" OFF)
option(REAPER_ENABLE_ZIG_NATIVE_ABI "Use Zig 0.17.1 checked arithmetic, alignment and slice guards in the C17 memory kernel" OFF)
set(REAPER_ZIG_TARGET "" CACHE STRING "Zig target triple matching the active CMake toolchain (optional)")

# SHA-256 and repository content identity are independent C17 leaf modules.
add_library(reaper_sha256 STATIC src/sha256.c)
target_include_directories(reaper_sha256 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Host-neutral delivery evidence gate. Audio decoding and DSP remain owned by
# VentuSample; this module validates the re-opened file/measurement attestations.
add_library(reaper_ventu_delivery STATIC src/ventu_delivery.c)
target_include_directories(reaper_ventu_delivery PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_ventu_delivery PUBLIC reaper_sha256)
if(UNIX)
    target_link_libraries(reaper_ventu_delivery PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ventu_delivery PRIVATE /W4)
else()
    target_compile_options(reaper_ventu_delivery PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Shared portable Castagnoli CRC32C framing for HARW and Workframe WFRL.
add_library(reaper_crc32c STATIC src/crc32c.c)
target_include_directories(reaper_crc32c PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_crc32c PRIVATE /W4)
else()
    target_compile_options(reaper_crc32c PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_repo_fabric STATIC src/repo_fabric.c)
target_include_directories(reaper_repo_fabric PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_repo_fabric PUBLIC reaper_sha256)

# Runtime-sized automatic arrays make stack consumption input-dependent.
# Reject them in every GNU/Clang-family C target to keep native memory bounds explicit.
if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options(-Wvla -Werror=vla)
endif()

add_library(reaper_ivhs_installer_host STATIC src/ivhs_installer_host.c)
target_include_directories(reaper_ivhs_installer_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_ivhs_installer_host PRIVATE /W4)
else()
    target_compile_options(reaper_ivhs_installer_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_executable(ivhs-installer-host src/ivhs_installer_host_cli.c)
target_link_libraries(ivhs-installer-host PRIVATE reaper_ivhs_installer_host)
add_library(reaper_most_text STATIC src/most_text.c)
target_include_directories(reaper_most_text PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Lossless UTF-8 Markdown structure for Reaper programs and native hosts.
add_library(reaper_markdown STATIC src/markdown.c)
target_include_directories(reaper_markdown PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_markdown PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_markdown PRIVATE /W4)
else()
    target_compile_options(reaper_markdown PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Opt-in scalar ABI consumed by Reaper's checked ffi_open/ffi_bind interface.
add_library(reaper_markdown_ffi SHARED src/markdown_ffi.c)
target_include_directories(reaper_markdown_ffi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_markdown_ffi PRIVATE reaper_markdown)
set_target_properties(reaper_markdown_ffi PROPERTIES OUTPUT_NAME reaper_markdown_ffi WINDOWS_EXPORT_ALL_SYMBOLS ON)
if(MSVC)
    target_compile_options(reaper_markdown_ffi PRIVATE /W4)
else()
    target_compile_options(reaper_markdown_ffi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Reusable C17 nearest-rank primitive; Reaper source remains the application-level implementation.
add_library(reaper_latency_rank STATIC src/latency_rank.c)
target_include_directories(reaper_latency_rank PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_latency_rank PRIVATE /W4)
else()
    target_compile_options(reaper_latency_rank PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(MSVC)
 target_compile_options(reaper_most_text PRIVATE /W4)
else()
 target_compile_options(reaper_most_text PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Portable, deterministic package-tree identity shared with the Python toolchain.
add_library(reaper_package_tree STATIC src/package_tree.c src/sha256.c)
target_include_directories(reaper_package_tree PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
 target_compile_options(reaper_package_tree PRIVATE /W4)
else()
 target_compile_options(reaper_package_tree PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Shared C17 geometry and dimension primitives for Studio interface hosts.
add_library(reaper_memory STATIC src/memory.c)
target_include_directories(reaper_memory PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(REAPER_ENABLE_ZIG_NATIVE_ABI)
    find_program(REAPER_ZIG_EXECUTABLE NAMES zig)
    if(NOT REAPER_ZIG_EXECUTABLE)
        message(FATAL_ERROR "REAPER_ENABLE_ZIG_NATIVE_ABI requires Zig 0.17.1 on PATH")
    endif()
    execute_process(
        COMMAND "${REAPER_ZIG_EXECUTABLE}" version
        RESULT_VARIABLE REAPER_ZIG_VERSION_RESULT
        OUTPUT_VARIABLE REAPER_ZIG_VERSION
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(NOT REAPER_ZIG_VERSION_RESULT EQUAL 0)
        message(FATAL_ERROR "Unable to read the selected Zig compiler version")
    endif()
    if(NOT REAPER_ZIG_VERSION STREQUAL "0.17.1")
        message(FATAL_ERROR "Reaper's Zig native ABI is pinned to Zig 0.17.1; found ${REAPER_ZIG_VERSION}")
    endif()

    set(REAPER_ZIG_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zig-native")
    if(WIN32)
        set(REAPER_ZIG_ARCHIVE "${REAPER_ZIG_PREFIX}/lib/ivhs_reaper_zig.lib")
    else()
        set(REAPER_ZIG_ARCHIVE "${REAPER_ZIG_PREFIX}/lib/libivhs_reaper_zig.a")
    endif()

    set(REAPER_ZIG_BUILD_ARGUMENTS --prefix "${REAPER_ZIG_PREFIX}")
    if(NOT REAPER_ZIG_TARGET STREQUAL "")
        list(APPEND REAPER_ZIG_BUILD_ARGUMENTS "-Dtarget=${REAPER_ZIG_TARGET}")
    endif()

    add_custom_command(
        OUTPUT "${REAPER_ZIG_ARCHIVE}"
        COMMAND "${REAPER_ZIG_EXECUTABLE}" build ${REAPER_ZIG_BUILD_ARGUMENTS} --summary all
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/zig"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/build.zig"
            "${CMAKE_CURRENT_SOURCE_DIR}/zig/src/root.zig"
        VERBATIM
    )
    add_custom_target(reaper_zig_native_abi_build DEPENDS "${REAPER_ZIG_ARCHIVE}")
    add_library(reaper_zig_native_abi STATIC IMPORTED GLOBAL)
    set_target_properties(reaper_zig_native_abi PROPERTIES
        IMPORTED_LOCATION "${REAPER_ZIG_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/zig/include"
    )
    add_dependencies(reaper_memory reaper_zig_native_abi_build)
    target_include_directories(reaper_memory PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/zig/include")
    target_compile_definitions(reaper_memory PRIVATE REAPER_USE_ZIG_NATIVE_ABI=1)
    target_link_libraries(reaper_memory PUBLIC reaper_zig_native_abi)
endif()
if(MSVC)
    target_compile_options(reaper_memory PRIVATE /W4)
else()
    target_compile_options(reaper_memory PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_ui_extent STATIC src/ui_extent.c)

# Reaper-owned spatial geometry and the native Studio spatial surface renderer.
# The renderer is a bounded C17 CPU path; a later GPU adapter may consume the same mesh ABI.
add_library(reaper_ui_spatial STATIC
    src/ui_spatial.c
    src/studio_spatial_manifest.c
    src/studio_spatial_renderer.c
)
target_include_directories(reaper_ui_spatial PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_ui_spatial PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ui_spatial PRIVATE /W4)
else()
    target_compile_options(reaper_ui_spatial PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Retained-mode UI scene runtime and advanced vector compositor.
add_library(reaper_ui_runtime STATIC
    src/ui_runtime.c
    src/ui_compositor_v2.c
)
if(UNIX)
    target_link_libraries(reaper_ui_spatial PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ui_spatial PRIVATE /W4)
else()
    target_compile_options(reaper_ui_spatial PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded high-fidelity vector paint and deterministic SVG export.
add_library(reaper_ui_paint STATIC src/ui_paint.c)
target_include_directories(reaper_ui_paint PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_ui_paint PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ui_paint PRIVATE /W4)
else()
    target_compile_options(reaper_ui_paint PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Advanced bounded vector compositor: gradients, paths, clipping, transforms, shadows and blend modes.
add_library(reaper_ui_compositor STATIC src/ui_compositor.c)
target_include_directories(reaper_ui_compositor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_ui_compositor PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ui_compositor PRIVATE /W4)
else()
    target_compile_options(reaper_ui_compositor PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Host-neutral vector drawing and creative module bridge.
add_library(reaper_vector_canvas STATIC src/vector_canvas.c)
target_include_directories(reaper_vector_canvas PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_library(reaper_creative_bridge STATIC src/creative_bridge.c)
target_include_directories(reaper_creative_bridge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_ui_runtime PUBLIC m)
    target_link_libraries(reaper_vector_canvas PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_ui_runtime PRIVATE /W4)
    target_compile_options(reaper_vector_canvas PRIVATE /W4)
    target_compile_options(reaper_creative_bridge PRIVATE /W4)
else()
    target_compile_options(reaper_ui_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(reaper_vector_canvas PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(reaper_creative_bridge PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Typed, bounded host-neutral web render plan and browser event mailbox.
add_library(reaper_web_frontend STATIC
    src/web_frontend.c
    src/web_render_plan.c
)
target_include_directories(reaper_web_frontend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_web_frontend PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(UNIX)
    target_link_libraries(reaper_web_frontend PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_web_frontend PRIVATE /W4)
else()
    target_compile_options(reaper_web_frontend PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

option(REAPER_BUILD_WEB_PACKAGE "Generate the Reaper browser host package" OFF)
option(REAPER_BUILD_WEB_WASM "Build the Reaper web render-plan WASM module (requires WASI SDK)" OFF)
if(REAPER_BUILD_WEB_PACKAGE OR REAPER_BUILD_WEB_WASM)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
endif()
if(REAPER_BUILD_WEB_PACKAGE)
    add_custom_target(reaper-web-package
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_web_host.py
                --output-dir ${CMAKE_BINARY_DIR}/web
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating the Reaper browser host package"
        VERBATIM
    )
    add_custom_target(reaper-web-app
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_web_app.py
                ${CMAKE_CURRENT_SOURCE_DIR}/examples/web_browser_conformance.rpr
                --output-dir ${CMAKE_BINARY_DIR}/web
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Compiling the Reaper browser conformance application"
        VERBATIM
    )
    add_dependencies(reaper-web-app reaper-web-package)
endif()
if(REAPER_BUILD_WEB_WASM)
    add_custom_target(reaper-web-wasm
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/build_web_wasm.py
                --output-dir ${CMAKE_BINARY_DIR}/web
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Building the Reaper WebAssembly render-plan backend"
        VERBATIM
    )
    if(REAPER_BUILD_WEB_PACKAGE)
        add_dependencies(reaper-web-wasm reaper-web-app)
    endif()
endif()

# Bounded, allocation-free HTTP/1.1 request-line parsing for native adapters.
add_library(reaper_http_request STATIC src/http_request.c)
target_include_directories(reaper_http_request PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_http_request PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_http_request PRIVATE /W4)
else()
    target_compile_options(reaper_http_request PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
target_include_directories(reaper_ui_extent PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_ui_extent PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_fixed_q16 PRIVATE /W4)
else()
    target_compile_options(reaper_fixed_q16 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Reaper GUI Builder: immutable component catalogue, typed design tree and native layouts.
add_library(reaper_gui_builder STATIC src/gui_builder.c)
target_include_directories(reaper_gui_builder PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_gui_builder PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX)
    target_link_libraries(reaper_gui_builder PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_gui_builder PRIVATE /W4)
else()
    target_compile_options(reaper_gui_builder PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Platform-neutral native desktop-provider contract and event dispatcher.
add_library(reaper_gui_builder_native STATIC src/gui_builder_native.c)
target_include_directories(reaper_gui_builder_native PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_gui_builder_native PUBLIC reaper_gui_builder)
if(MSVC)
    target_compile_options(reaper_gui_builder_native PRIVATE /W4)
else()
    target_compile_options(reaper_gui_builder_native PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Direct Win32/GDI renderer. The symbol exists only on Windows builds.
if(WIN32)
    add_library(reaper_gui_builder_win32 STATIC src/gui_builder_win32.c)
    target_include_directories(reaper_gui_builder_win32 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(reaper_gui_builder_win32 PUBLIC reaper_gui_builder user32 gdi32)
    if(MSVC)
        target_compile_options(reaper_gui_builder_win32 PRIVATE /W4)
    else()
        target_compile_options(reaper_gui_builder_win32 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()

# Independent C17 leaf modules with explicit public ownership boundaries.
add_library(reaper_hardware STATIC src/hardware.c)
target_include_directories(reaper_hardware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Adapter-driven firmware transaction service; physical mechanisms stay in the trusted host adapter.
add_library(reaper_firmware STATIC src/firmware.c)
target_include_directories(reaper_firmware PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_locale_tag STATIC src/locale_tag.c)
target_include_directories(reaper_locale_tag PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_neko STATIC src/neko.c)
target_include_directories(reaper_neko PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_neko PRIVATE /W4)
else()
    target_compile_options(reaper_neko PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Reaper source-role and module composition adapters share the NEKO extension core.
add_library(reaper_source_extension STATIC src/source_extension.c)
target_include_directories(reaper_source_extension PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_source_extension PUBLIC reaper_neko)
add_library(reaper_file_composition STATIC src/file_composition.c)
target_include_directories(reaper_file_composition PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_file_composition PUBLIC reaper_neko)
if(MSVC)
    target_compile_options(reaper_file_composition PRIVATE /W4)
else()
    target_compile_options(reaper_file_composition PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
set_target_properties(reaper_neko reaper_source_extension reaper_file_composition PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_source_extension PRIVATE /W4)
else()
    target_compile_options(reaper_source_extension PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()


add_library(reaper_evolution STATIC src/evolution.c)
target_include_directories(reaper_evolution PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Immutable native discovery metadata for the Reaper Next10 source framework family.
add_library(reaper_next10_frameworks STATIC src/framework_next10.c)
target_include_directories(reaper_next10_frameworks PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_next10_frameworks PRIVATE /W4)
else()
    target_compile_options(reaper_next10_frameworks PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_token_catalog STATIC src/token_catalog.c)
target_include_directories(reaper_token_catalog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ZDMO's bounded C17 value contracts and Obscura scratch allocator.
add_library(reaper_zdmo STATIC src/zdmo.c)
target_include_directories(reaper_zdmo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_zdmo PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
 target_compile_options(reaper_zdmo PRIVATE /W4)
else()
 target_compile_options(reaper_zdmo PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_capability_suite STATIC src/capability_suite.c)
add_library(reaper_vhs_agent_github_fabric STATIC src/vhs_agent_github_fabric_policy.c)
target_include_directories(reaper_vhs_agent_github_fabric PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_vhs_agent_github_fabric PRIVATE /W4)
else()
    target_compile_options(reaper_vhs_agent_github_fabric PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
target_include_directories(reaper_capability_suite PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
 target_link_libraries(reaper_capability_suite PUBLIC m)
endif()

add_library(reaper_execution_trace STATIC src/execution_trace.c)
target_include_directories(reaper_execution_trace PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Native UTF-8 / UTF-16 coordinate index shared by editor and LSP adapters.
add_library(reaper_ide_source STATIC src/ide_source.c)
target_include_directories(reaper_ide_source PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_ide_source PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_ide_source PRIVATE /W4)
else()
    target_compile_options(reaper_ide_source PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(MSVC)
    target_compile_options(reaper_execution_trace PRIVATE /W4)
else()
    target_compile_options(reaper_execution_trace PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Seadlow owns bit-parallel primitives and abstract raster bitplane encoding.
add_library(reaper_seadlow STATIC
    src/seadlow.c
    src/seadlow_abstract.c
)
target_include_directories(reaper_seadlow PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_seadlow PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_seadlow PRIVATE /W4)
else()
    target_compile_options(reaper_seadlow PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Portable C17 CPU renderer. Surfaces and raster scratch buffers are caller-owned.
add_library(reaper_graphics_renderer STATIC src/graphics_renderer.c src/graphics_bootstrap.c)
target_include_directories(reaper_graphics_renderer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_graphics_renderer PUBLIC reaper_memory)
set_target_properties(reaper_graphics_renderer PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_graphics_renderer PRIVATE /W4)
else()
    target_compile_options(reaper_graphics_renderer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    if(UNIX)
        target_link_libraries(reaper_graphics_renderer PUBLIC m)
    endif()
endif()

# Native VOLT//15 execution engine and compiler-facing intrinsic catalogue.
add_library(reaper_volt15 STATIC src/volt15.c)
target_include_directories(reaper_volt15 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_volt15 PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX)
    target_link_libraries(reaper_volt15 PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_volt15 PRIVATE /W4)
else()
    target_compile_options(reaper_volt15 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()


# Bounded native adapters for structured data, safe markup, read-only SQL plans,
# and the explicitly isolated Malbolge reference VM.
add_library(reaper_format_fabric STATIC src/format_fabric.c)
target_include_directories(reaper_format_fabric PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_format_fabric PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(reaper_format_fabric PRIVATE /W4)
else()
    target_compile_options(reaper_format_fabric PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded caller-owned runtime primitives adopted from the 15-construct proposal.
add_library(reaper_constructs_runtime STATIC src/constructs_runtime.c)
target_include_directories(reaper_constructs_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_constructs_runtime PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(reaper_constructs_runtime PRIVATE /W4)
else()
    target_compile_options(reaper_constructs_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_intrinsics STATIC src/intrinsics.c src/volt15_intrinsic.c)
target_include_directories(reaper_intrinsics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_intrinsics PUBLIC reaper_volt15 reaper_system reaper_constructs_runtime)
set_target_properties(reaper_intrinsics PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_intrinsics PRIVATE /W4)
else()
    target_compile_options(reaper_intrinsics PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

function(reaper_add_source_module target)
    add_library(${target} OBJECT ${ARGN})
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

# The division leaf owns its public C17 API and remains independent of compiler internals.
add_subdirectory(modules/division)
add_subdirectory(modules/polyglot)

# Reaper-owned bounded tensor/graph reference runtime and autodiff core.
add_subdirectory(native/compute)

reaper_add_source_module(reaper_frontend_objects
    src/lexer.c
    src/source_audit.c
    src/parser.c
    src/typed_expression.c
    src/token_catalog.c
    src/ast_json.c
    src/music_genre.c
)

reaper_add_source_module(reaper_ir_objects
    src/ir.c
    src/optimizer.c
    src/lower.c
)

# Keep the standalone compiler-IR implementation in the native core object graph.
# Canonical HIR/MIR/LIR verification and native AST-to-HIR frontend.
reaper_add_source_module(reaper_compiler_ir_objects
    src/compiler_ir.c
    src/compiler_frontend.c
)

# Bounded caller-workspace CFG dominance analysis for canonical SSA verification.
add_library(reaper_cfg_dominance STATIC src/cfg_dominance.c)
target_sources(reaper_cfg_dominance PRIVATE src/universum_ir_v1.c)
target_include_directories(reaper_cfg_dominance PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_cfg_dominance PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_cfg_dominance PRIVATE /W4)
else()
    target_compile_options(reaper_cfg_dominance PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Independently buildable Canonical Typed IR verifier and bounded C17 source emitter.
add_library(reaper_typed_ir STATIC
    src/typed_ir.c
)
target_include_directories(reaper_typed_ir PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Preserve the established target name while making it own only C17 lowering.
add_library(reaper_typed_ir_backend STATIC
    src/typed_ir_backend.c
)
target_include_directories(reaper_typed_ir_backend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_typed_ir_backend PUBLIC reaper_typed_ir)

foreach(target reaper_typed_ir reaper_typed_ir_backend)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(reaper_typed_ir_v2 STATIC src/typed_ir_v2.c)
target_include_directories(reaper_typed_ir_v2 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_typed_ir_v2 PUBLIC reaper_typed_ir_backend)
if(MSVC)
    target_compile_options(reaper_typed_ir_v2 PRIVATE /W4)
else()
    target_compile_options(reaper_typed_ir_v2 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Direct machine-code emission from verified Canonical Typed IR.
# The serializer and x86-64 target backend are independent static leaves.
add_library(reaper_elf64_writer STATIC src/elf64.c)
target_include_directories(reaper_elf64_writer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_elf64_writer PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_elf64_writer PRIVATE /W4)
else()
    target_compile_options(reaper_elf64_writer PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Reaper-owned static ELF64 linker: ET_REL objects -> ET_EXEC image.
add_library(reaper_elf64_linker STATIC src/elf64_link.c src/elf64_limine_link.c)
target_include_directories(reaper_elf64_linker PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_elf64_linker PUBLIC reaper_elf64_writer)
set_target_properties(reaper_elf64_linker PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_elf64_linker PRIVATE /W4)
else()
    target_compile_options(reaper_elf64_linker PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# ELF64 loader plan and DAK-specific ET_EXEC artifact admission.
add_library(reaper_elf64_loader STATIC src/elf64_loader.c)
target_include_directories(reaper_elf64_loader PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_elf64_loader PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_elf64_loader PRIVATE /W4)
else()
    target_compile_options(reaper_elf64_loader PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_dak_kernel_artifact STATIC src/dak_kernel_artifact.c)
target_include_directories(reaper_dak_kernel_artifact PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_dak_kernel_artifact PUBLIC
    reaper_elf64_linker
    reaper_elf64_loader
)
set_target_properties(reaper_dak_kernel_artifact PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_dak_kernel_artifact PRIVATE /W4)
else()
    target_compile_options(reaper_dak_kernel_artifact PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(reaper-dak-kernel-image tools/dak_kernel_image.c)
target_link_libraries(reaper-dak-kernel-image PRIVATE reaper_dak_kernel_artifact)
if(MSVC)
    target_compile_options(reaper-dak-kernel-image PRIVATE /W4)
else()
    target_compile_options(reaper-dak-kernel-image PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(reaper-dak-elf-mark-osabi tools/dak_elf_mark_osabi.c)
if(MSVC)
    target_compile_options(reaper-dak-elf-mark-osabi PRIVATE /W4)
else()
    target_compile_options(reaper-dak-elf-mark-osabi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_native_x86_64_backend STATIC
    src/native_x86_64_backend.c
    src/machine_ir_x86_64.c
)
target_include_directories(reaper_native_x86_64_backend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_native_x86_64_backend PUBLIC
    reaper_typed_ir
    reaper_elf64_writer
)
set_target_properties(reaper_native_x86_64_backend PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_native_x86_64_backend PRIVATE /W4)
else()
    target_compile_options(reaper_native_x86_64_backend PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Independent v1 semantic admission verifier for effects, ownership and budgets.
add_library(reaper_semantic_obligations STATIC src/semantic_obligations.c)
target_include_directories(reaper_semantic_obligations PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_semantic_obligations PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(reaper_snapshot_audit STATIC src/snapshot_audit.c)
target_include_directories(reaper_snapshot_audit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Typed C17 preflight for explicit Reaper repository-rule host requests.
add_library(reaper_repo_rule_host_contract STATIC src/repo_rule_host_contract.c)
target_include_directories(reaper_repo_rule_host_contract PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_repo_rule_host_contract PRIVATE /W4)
else()
    target_compile_options(reaper_repo_rule_host_contract PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Strict, statically typed C17 representations for fixed domain contracts.
add_library(reaper_strict_types_v1 STATIC src/strict_types_v1.c)
target_include_directories(reaper_strict_types_v1 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_strict_types_v1 PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_strict_types_v1 PRIVATE /W4)
else()
    target_compile_options(reaper_strict_types_v1 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Typed, capability-gated operation registry and explicit mutual-saturation binding layer.
add_library(reaper_typed_registry STATIC src/typed_registry.c src/saturation.c)
target_include_directories(reaper_typed_registry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_typed_registry PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_typed_registry PRIVATE /W4)
else()
    target_compile_options(reaper_typed_registry PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

reaper_add_source_module(reaper_data_objects
    src/harw.c
    src/harw_value.c
    src/harw_context.c
)

reaper_add_source_module(reaper_language_services_objects
    src/ka_profile.c
    src/godra.c
    src/linguistic_system.c
    src/linguistic_pragmatics.c
)

reaper_add_source_module(reaper_architecture_services_objects
    src/command_palette.c
)

# Keep the historical public target while compiling each responsibility group
# as an independent CMake object target. This preserves link semantics during
# the first decomposition increment; static-library extraction follows symbol
# dependency verification.
# Static leaves extracted from the broader object groups after verifying their
# public-header and symbol dependencies. The aggregate remains a compatibility target.
add_library(reaper_system_features STATIC src/system_features.c)
target_include_directories(reaper_system_features PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Admission policy for evidence-qualified cross-repository adapters.
add_library(reaper_federation_gate STATIC src/federation_gate.c)
target_include_directories(reaper_federation_gate PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_lineage STATIC src/lineage.c)
target_include_directories(reaper_lineage PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(reaper_architecture STATIC src/architecture.c)
target_include_directories(reaper_architecture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Bounded deterministic intent ranking and preview preparation for the global builder.
add_library(reaper_global_builder_neuro STATIC src/global_builder_neuro.c)
target_include_directories(reaper_global_builder_neuro PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_global_builder_neuro PRIVATE /W4)
else()
    target_compile_options(reaper_global_builder_neuro PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

set(_reaper_static_leaf_targets
    reaper_varint reaper_semantic_gate reaper_locale_tag reaper_capability_suite reaper_vhs_agent_github_fabric reaper_hardware
    reaper_system_features reaper_evolution reaper_lineage
    reaper_architecture reaper_snapshot_audit reaper_repo_rule_host_contract
)
set_target_properties(${_reaper_static_leaf_targets} PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    foreach(target IN LISTS _reaper_static_leaf_targets)
        target_compile_options(${target} PRIVATE /W4)
    endforeach()
else()
    foreach(target IN LISTS _reaper_static_leaf_targets)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endforeach()
endif()


# Portable C17 tensor reference operations used by Reaper neural and GPU contracts.
add_library(reaper_tensor_compute STATIC src/tensor_compute.c)
target_include_directories(reaper_tensor_compute PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(UNIX)
    target_link_libraries(reaper_tensor_compute PUBLIC m)
endif()
if(MSVC)
    target_compile_options(reaper_tensor_compute PRIVATE /W4)
else()
    target_compile_options(reaper_tensor_compute PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Durable, bounded level-3 compensation journal for composed Workframes.
add_library(reaper_workframe_rollback STATIC src/workframe_rollback.c)
target_include_directories(reaper_workframe_rollback PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_workframe_rollback PUBLIC reaper_crc32c reaper_sha256)
if(MSVC)
    target_compile_options(reaper_workframe_rollback PRIVATE /W4)
else()
    target_compile_options(reaper_workframe_rollback PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_core STATIC
    $<TARGET_OBJECTS:reaper_frontend_objects>
    $<TARGET_OBJECTS:reaper_ir_objects>
    $<TARGET_OBJECTS:reaper_compiler_ir_objects>
    $<TARGET_OBJECTS:reaper_data_objects>
    $<TARGET_OBJECTS:reaper_language_services_objects>
    $<TARGET_OBJECTS:reaper_architecture_services_objects>
)
target_include_directories(reaper_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_core PUBLIC reaper_cfg_dominance reaper_typed_ir_backend reaper_division reaper_locale_tag reaper_capability_suite reaper_hardware reaper_system_features reaper_evolution reaper_lineage reaper_architecture reaper_snapshot_audit reaper_volt15 reaper_intrinsics reaper_polyglot reaper_varint reaper_semantic_gate reaper_markdown)
if(UNIX)
 target_link_libraries(reaper_core PUBLIC m)
endif()

# The static core is also linked into the optional shared ABI bridge.
set_target_properties(
    reaper_hardware reaper_locale_tag reaper_evolution reaper_token_catalog
    reaper_capability_suite reaper_lineage reaper_architecture
    reaper_snapshot_audit reaper_system_features reaper_core
    PROPERTIES POSITION_INDEPENDENT_CODE ON
)

# Complete-source frontend and target-independent HIR/MIR/LIR pipeline.
add_library(reaper_native_backend STATIC
    src/parser_recovery.c
    src/program_parser.c
    src/hir.c
    src/mir.c
    src/lir.c
    src/codegen_dak_lir.c
)
target_include_directories(reaper_native_backend PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(reaper_native_backend PUBLIC reaper_core reaper_dabi64_runtime reaper_source_extension)
set_target_properties(reaper_native_backend PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_native_backend PRIVATE /W4)
else()
    target_compile_options(reaper_native_backend PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# All concrete static leaves linked by the shared ABI bridge are position independent.
set_target_properties(
    reaper_hardware reaper_locale_tag reaper_evolution reaper_token_catalog
    reaper_capability_suite reaper_lineage reaper_architecture
    reaper_snapshot_audit reaper_system_features reaper_core
    PROPERTIES POSITION_INDEPENDENT_CODE ON
)

# Bounded DABI64 value/runtime-call and verified program executor.
# Keep this as a reusable leaf over the canonical IR; native backends and hosts
# consume it instead of embedding independent runtime implementations.
add_library(reaper_dabi64_runtime STATIC
    src/dabi64_runtime.c
    src/dabi64_program.c
)
target_include_directories(reaper_dabi64_runtime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(reaper_dabi64_runtime PUBLIC reaper_core)
if(MSVC)
    target_compile_options(reaper_dabi64_runtime PRIVATE /W4)
else()
    target_compile_options(reaper_dabi64_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# Existing DABI64 value/runtime ABI used by the native backend and host adapters.
add_library(reaper_dabi64_runtime STATIC src/dabi64_runtime.c)
target_include_directories(reaper_dabi64_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_dabi64_runtime PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
if(MSVC)
    target_compile_options(reaper_dabi64_runtime PRIVATE /W4)
else()
    target_compile_options(reaper_dabi64_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Bounded C17 DABI64 value runtime and scalar runtime-program executor.
add_library(reaper_dabi64_runtime STATIC
    src/dabi64_runtime.c
    src/dabi64_program.c
)
target_include_directories(reaper_dabi64_runtime PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(reaper_dabi64_runtime PUBLIC reaper_core)
set_target_properties(reaper_dabi64_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_dabi64_runtime PRIVATE /W4)
else()
    target_compile_options(reaper_dabi64_runtime PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# Reaper's native DABI64 LIR module path is part of the Python-absent C17 build.
# Keep the source-to-runtime compiler slice in this target; no host-language fallback.
# Complete-source frontend, verified HIR/MIR/LIR pipeline and DABI64 module lowering.
add_library(reaper_native_backend STATIC
    src/parser_recovery.c
    src/program_parser.c
    src/hir.c
    src/mir.c
    src/lir.c
    src/codegen_dak_lir.c
    src/dabi64_lir.c
)
target_include_directories(reaper_native_backend PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(reaper_native_backend PUBLIC reaper_core reaper_dabi64_runtime)

# One supported facade over the existing C17 lexer, parser, typed-IR verifier
# and bounded expression compiler. The prior source pipeline is now built.
add_library(reaper_compiler_pipeline STATIC src/compiler_pipeline.c)
target_include_directories(reaper_compiler_pipeline PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_compiler_pipeline PUBLIC reaper_core)

# Full bounded source-to-process-executable route for Reaper i64 expressions.
# All source semantics stay in Reaper's verified frontend/IR contracts;
# x86-64 encoding and ELF64 writing/linking are explicit target components.
add_library(reaper_native_expression_elf64 STATIC src/native_expression_elf64.c)
target_include_directories(reaper_native_expression_elf64 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(reaper_native_expression_elf64 PUBLIC
    reaper_core
    reaper_native_x86_64_backend
    reaper_elf64_linker
)
set_target_properties(reaper_native_expression_elf64 PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_native_expression_elf64 PRIVATE /W4)
else()
    target_compile_options(reaper_native_expression_elf64 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# User-facing driver for the qualified Reaper source -> static ELF64 AOT slice.
add_executable(reaper-native-aot src/native_expression_elf64_cli.c)
target_link_libraries(reaper-native-aot PRIVATE reaper_native_expression_elf64)
if(MSVC)
    target_compile_options(reaper-native-aot PRIVATE /W4)
else()
    target_compile_options(reaper-native-aot PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_library(reaper_facade STATIC src/facade.c)
target_include_directories(reaper_facade PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_facade PUBLIC reaper_core reaper_compiler_pipeline)
if(MSVC)
    target_compile_options(reaper_compiler_pipeline PRIVATE /W4)
    target_compile_options(reaper_facade PRIVATE /W4)
else()
    target_compile_options(reaper_compiler_pipeline PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(reaper_facade PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
set_target_properties(reaper_native_backend PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(reaper_native_backend PRIVATE /W4)
else()
    target_compile_options(reaper_native_backend PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

# The optional libFuzzer build instruments the real C17 frontend objects.
# Keep this out of ordinary builds and require upstream Clang's libFuzzer runtime.
if(REAPER_BUILD_FUZZERS)
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
        message(FATAL_ERROR "REAPER_BUILD_FUZZERS requires upstream Clang with libFuzzer support")
    endif()

    foreach(target reaper_frontend_objects reaper_native_backend)
        target_compile_options(${target} PRIVATE
            -fsanitize=fuzzer-no-link,address,undefined
            -fno-omit-frame-pointer
        )
    endforeach()

    add_executable(reaper-native-frontend-fuzz tests/fuzz_native_frontend.c)
    target_link_libraries(reaper-native-frontend-fuzz PRIVATE reaper_native_backend)
    target_compile_options(reaper-native-frontend-fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
        -fno-omit-frame-pointer
    )
    target_link_options(reaper-native-frontend-fuzz PRIVATE
        -fsanitize=fuzzer,address,undefined
    )
endif()


# The static core is also linked into the optional shared ABI bridge.
set_target_properties(reaper_hardware reaper_locale_tag reaper_evolution reaper_token_catalog reaper_capability_suite reaper_lineage reaper_architecture reaper_snapshot_audit reaper_system_features reaper_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# The static core is also linked into the optional shared ABI bridge.
set_target_properties(reaper_hardware reaper_locale_tag reaper_evolution reaper_token_catalog reaper_capability_suite reaper_lineage reaper_architecture reaper_snapshot_audit reaper_system_features reaper_core PROPERTIES POSITION_INDEPENDENT_CODE ON)


# Bounded, capability-gated host platform ABI; OS-specific work stays in adapters.
add_library(reaper_platform_runtime STATIC src/platform_runtime.c)
target_include_directories(reaper_platform_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(reaper_platform_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
 target_compile_options(reaper_platform_runtime PRIVATE /W4)
else()
 target_compile_options(reaper_platform_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper2_catalog STATIC src/reaper2_catalog.c)
target_include_directories(reaper2_catalog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper2_catalog PRIVATE /W4)
else()
    target_compile_options(reaper2_catalog PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(REAPER_BUILD_TESTS)
 function(reaper_enable_native_test_assertions target)
  # Keep assert-based checks active in Windows Release and all other configurations.
  if(MSVC)
   target_compile_options(${target} PRIVATE /UNDEBUG)
  else()
   target_compile_options(${target} PRIVATE -UNDEBUG)
  endif()
 endfunction()

    add_executable(reaper-dabi64-runtime-tests tests/test_dabi64_runtime.c)
    target_link_libraries(reaper-dabi64-runtime-tests PRIVATE reaper_dabi64_runtime)
    reaper_enable_native_test_assertions(reaper-dabi64-runtime-tests)
    add_test(NAME native-reaper-dabi64-runtime-v1 COMMAND reaper-dabi64-runtime-tests)

    add_executable(reaper2-catalog-tests tests/test_reaper2_catalog.c)
    target_link_libraries(reaper2-catalog-tests PRIVATE reaper2_catalog)
    reaper_enable_native_test_assertions(reaper2-catalog-tests)
    add_test(NAME native-reaper2-catalog-selection COMMAND reaper2-catalog-tests)

    add_executable(reaper-varint-tests tests/test_varint.c)
    target_link_libraries(reaper-varint-tests PRIVATE reaper_varint)
    reaper_enable_native_test_assertions(reaper-varint-tests)
    add_test(NAME native-reaper-varint-canonical-codec COMMAND reaper-varint-tests)

    add_executable(reaper-semantic-gate-tests tests/test_semantic_gate.c)
    target_link_libraries(reaper-semantic-gate-tests PRIVATE reaper_semantic_gate)
    reaper_enable_native_test_assertions(reaper-semantic-gate-tests)
    add_test(NAME native-reaper-semantic-security-gate COMMAND reaper-semantic-gate-tests)

    if(REAPER_ENABLE_ZIG_NATIVE_ABI)
        add_executable(reaper-zig-abi-tests zig/tests/c_abi_smoke.c)
        add_dependencies(reaper-zig-abi-tests reaper_zig_native_abi_build)
        target_include_directories(reaper-zig-abi-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/zig/include)
        target_link_libraries(reaper-zig-abi-tests PRIVATE reaper_zig_native_abi)
        reaper_enable_native_test_assertions(reaper-zig-abi-tests)
        add_test(NAME native-reaper-zig-c-abi COMMAND reaper-zig-abi-tests)
    endif()
endif()

add_library(reaper_system STATIC src/system.c)
target_include_directories(reaper_system PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
 target_compile_options(reaper_system PRIVATE /W4)
else()
 target_compile_options(reaper_system PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_toolforge STATIC
    src/toolforge_plan.c
    src/toolforge_host.c
)
target_include_directories(reaper_toolforge PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_toolforge PUBLIC reaper_system)
if(MSVC)
 target_compile_options(reaper_toolforge PRIVATE /W4)
else()
 target_compile_options(reaper_toolforge PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_dabi64_desktop STATIC src/dabi64_desktop.c)
target_include_directories(reaper_dabi64_desktop PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_dabi64_desktop PUBLIC reaper_system)
if(MSVC)
 target_compile_options(reaper_dabi64_desktop PRIVATE /W4)
else()
 target_compile_options(reaper_dabi64_desktop PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_dabi64_process STATIC src/dabi64_process.c)
target_include_directories(reaper_dabi64_process PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_dabi64_process PUBLIC reaper_system)
if(MSVC)
 target_compile_options(reaper_dabi64_process PRIVATE /W4)
else()
 target_compile_options(reaper_dabi64_process PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Versioned extension-module ABI: deliberately separate from runtime values.
add_library(reaper_dabi64_module_abi STATIC src/dabi64.c)
target_include_directories(reaper_dabi64_module_abi PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
if(MSVC)
 target_compile_options(reaper_dabi64_module_abi PRIVATE /W4)
else()
 target_compile_options(reaper_dabi64_module_abi PRIVATE
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow
 )
endif()

add_library(reaper_ffi STATIC src/ffi.c)
target_include_directories(reaper_ffi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_ffi PUBLIC reaper_core)
if(MSVC)
 target_compile_options(reaper_ffi PRIVATE /W4)
else()
 target_compile_options(reaper_ffi PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Shared ABI for opt-in host bridges such as OPlague's explicit-path ctypes adapter.
# Bounded processor backends. Keep ISA encoding, linking, emulation and
# combinational RTL/formal services as independently testable static leaves.
function(reaper_add_processor_leaf target)
    add_library(${target} STATIC ${ARGN})
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
                                  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

reaper_add_processor_leaf(reaper_processor_assembler
    src/processor_backend_status.c
    src/processor_rv32_assembler.c
    src/processor_rv32_source.c
)
reaper_add_processor_leaf(reaper_processor_linker src/processor_rv32_linker.c)
target_link_libraries(reaper_processor_linker PUBLIC reaper_processor_assembler)
reaper_add_processor_leaf(reaper_processor_emulator src/processor_rv32_emulator.c)
target_link_libraries(reaper_processor_emulator PUBLIC reaper_processor_assembler)

reaper_add_processor_leaf(reaper_processor_logic src/processor_logic_net.c)
reaper_add_processor_leaf(reaper_processor_rtl src/processor_rtl_backend.c)
target_link_libraries(reaper_processor_rtl PUBLIC reaper_processor_logic)
reaper_add_processor_leaf(reaper_processor_formal src/processor_formal_backend.c)
target_link_libraries(reaper_processor_formal PUBLIC reaper_processor_logic)

add_library(reaper_ffi_shared SHARED src/ffi.c)
target_include_directories(reaper_ffi_shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_ffi_shared PRIVATE reaper_core)

# BUA is the consumer-facing aggregate for the canonical language/runtime base.
add_library(reaper_bua INTERFACE)
target_link_libraries(reaper_bua INTERFACE
    reaper_core
    reaper_system
    reaper_dabi64_runtime
    reaper_dabi64_desktop
    reaper_dabi64_process
    reaper_ffi
    reaper_strict_types_v1
    reaper_typed_registry
    reaper_execution_trace
    reaper_most_text
    reaper_markdown
    reaper_ui_extent
)
set_target_properties(reaper_ffi_shared PROPERTIES
 OUTPUT_NAME reaper_ffi
 WINDOWS_EXPORT_ALL_SYMBOLS ON
)
if(MSVC)
 target_compile_options(reaper_ffi_shared PRIVATE /W4)
else()
 target_compile_options(reaper_ffi_shared PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_library(reaper_ecosystem_index STATIC src/ecosystem_index.c)
target_include_directories(reaper_ecosystem_index PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(_reaper_native_leaf_targets
 reaper_hardware reaper_locale_tag reaper_evolution reaper_prism_plan reaper_token_catalog
 reaper_capability_suite reaper_lineage reaper_architecture
 reaper_snapshot_audit reaper_system_features reaper_volt15 reaper_constructs_runtime reaper_intrinsics reaper_seadlow reaper_core
)
if(MSVC)
 foreach(target IN LISTS _reaper_native_leaf_targets)
  target_compile_options(${target} PRIVATE /W4)
 endforeach()
else()
 foreach(target IN LISTS _reaper_native_leaf_targets)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
 endforeach()
endif()
add_library(reaper_compiler_runtime STATIC src/compiler_runtime.c)
target_include_directories(reaper_compiler_runtime PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
 target_compile_options(reaper_compiler_runtime PRIVATE /W4)
else()
 target_compile_options(reaper_compiler_runtime PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
# Aggregate the existing native language subsystems into the public librpr_core artifact.
# This is a foundation facade, not a general-purpose interpreter implementation.
add_library(reaper_rpr_core STATIC src/rpr_core.c)
set_target_properties(reaper_rpr_core PROPERTIES
    OUTPUT_NAME rpr_core
    POSITION_INDEPENDENT_CODE ON
)
target_include_directories(reaper_rpr_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_rpr_core PUBLIC
    reaper_memory
    reaper_typed_ir
    reaper_typed_ir_v2
    reaper_strict_types_v1
    reaper_compiler_runtime
    reaper_facade
    reaper_native_backend
)
add_library(librpr_core ALIAS reaper_rpr_core)
if(MSVC)
    target_compile_options(reaper_rpr_core PRIVATE /W4)
else()
    target_compile_options(reaper_rpr_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(reaper-c src/main.c)
target_link_libraries(reaper-c PRIVATE reaper_native_backend)
add_executable(reaper-compose src/file_composition_cli.c)
target_link_libraries(reaper-compose PRIVATE reaper_file_composition)
add_executable(reaper-godra src/godra_cli.c)
target_link_libraries(reaper-godra PRIVATE reaper_core)
add_executable(reaper-harw src/harw_cli.c)
target_link_libraries(reaper-harw PRIVATE reaper_core)
add_executable(wf-cli src/workframe_cli.c)
target_link_libraries(wf-cli PRIVATE reaper_workframe_rollback)
if(REAPER_BUILD_TESTS)
 enable_testing()
 add_executable(reaper-markdown-tests tests/test_markdown.c)
 target_link_libraries(reaper-markdown-tests PRIVATE reaper_markdown)
 reaper_enable_native_test_assertions(reaper-markdown-tests)
 add_test(NAME native-markdown-document-core COMMAND reaper-markdown-tests)

 add_executable(reaper-facade-tests tests/test_facade.c)
 target_link_libraries(reaper-facade-tests PRIVATE reaper_facade)
 add_test(NAME native-reaper-facade-contract COMMAND reaper-facade-tests)

  add_executable(reaper-workframe-rollback-tests tests/test_workframe_rollback.c)
  target_link_libraries(reaper-workframe-rollback-tests PRIVATE reaper_workframe_rollback)
  reaper_enable_native_test_assertions(reaper-workframe-rollback-tests)
  add_test(NAME native-workframe-rollback-v1 COMMAND reaper-workframe-rollback-tests)
 add_test(NAME native-reaper-c-program-check
  COMMAND $<TARGET_FILE:reaper-c> --check-program
   "${CMAKE_CURRENT_SOURCE_DIR}/examples/native/program.rpr")
 add_test(NAME native-reaper-c-program-rejects-unknown-symbol
  COMMAND $<TARGET_FILE:reaper-c> --check-program
   "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/native_program_unknown_symbol.rpr")
 set_tests_properties(native-reaper-c-program-rejects-unknown-symbol
  PROPERTIES WILL_FAIL TRUE)
 add_test(NAME native-reaper-c-dabi64-assembly
  COMMAND $<TARGET_FILE:reaper-c> --emit-asm --target dak-dabi64-v1
   "${CMAKE_CURRENT_SOURCE_DIR}/examples/native/program.rpr"
   -o "${CMAKE_CURRENT_BINARY_DIR}/native-program.s")

 if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
  add_test(NAME native-c17-vla-policy
   COMMAND ${CMAKE_COMMAND}
    "-DREAPER_C_COMPILER=${CMAKE_C_COMPILER}"
    "-DREAPER_VLA_POLICY_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/c17_vla_forbidden.c"
    "-DREAPER_VLA_POLICY_OBJECT=${CMAKE_CURRENT_BINARY_DIR}/c17-vla-policy-probe.o"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_c17_vla_policy.cmake")
 endif()
 add_executable(reaper-constructs-runtime-tests tests/test_constructs_runtime.c)
 target_link_libraries(reaper-constructs-runtime-tests PRIVATE reaper_constructs_runtime)
 reaper_enable_native_test_assertions(reaper-constructs-runtime-tests)
 add_test(NAME native-constructs-runtime-v1 COMMAND reaper-constructs-runtime-tests)

 add_executable(reaper-compiler-runtime-tests tests/test_compiler_runtime.c)
 target_link_libraries(reaper-compiler-runtime-tests PRIVATE reaper_compiler_runtime)
 reaper_enable_native_test_assertions(reaper-compiler-runtime-tests)
 add_test(NAME native-compiler-runtime-i64 COMMAND reaper-compiler-runtime-tests)

 add_executable(reaper-resource-runtime-abi-tests tests/test_resource_runtime_abi.c)
 target_link_libraries(reaper-resource-runtime-abi-tests PRIVATE reaper_resource_runtime)
 reaper_enable_native_test_assertions(reaper-resource-runtime-abi-tests)
 add_test(NAME native-resource-runtime-abi-v1 COMMAND reaper-resource-runtime-abi-tests)
 add_executable(reaper-tensor-compute-tests tests/test_tensor_compute.c)
 target_link_libraries(reaper-tensor-compute-tests PRIVATE reaper_tensor_compute)
 reaper_enable_native_test_assertions(reaper-tensor-compute-tests)
 add_test(NAME native-tensor-compute COMMAND reaper-tensor-compute-tests)

 add_executable(reaper-memory-tests tests/test_memory.c)
 target_link_libraries(reaper-memory-tests PRIVATE reaper_memory)
 reaper_enable_native_test_assertions(reaper-memory-tests)
 add_test(NAME native-memory-kernel-v1 COMMAND reaper-memory-tests)

 add_executable(reaper-sovereign-bootstrap-tests tests/test_sovereign_bootstrap.c)
 target_link_libraries(reaper-sovereign-bootstrap-tests PRIVATE reaper_graphics_renderer)
 reaper_enable_native_test_assertions(reaper-sovereign-bootstrap-tests)
 add_test(NAME native-sovereign-api-bootstrap-v1 COMMAND reaper-sovereign-bootstrap-tests)

 add_executable(reaper-federation-gate-tests tests/test_federation_gate.c)
 target_link_libraries(reaper-federation-gate-tests PRIVATE reaper_federation_gate)
 reaper_enable_native_test_assertions(reaper-federation-gate-tests)
 add_test(NAME native-federation-admission-gate COMMAND reaper-federation-gate-tests)

 add_executable(reaper-strict-types-v1-tests tests/test_strict_types_v1.c)
 target_link_libraries(reaper-strict-types-v1-tests PRIVATE reaper_strict_types_v1)
 reaper_enable_native_test_assertions(reaper-strict-types-v1-tests)
 add_test(NAME native-strict-domain-types-v1 COMMAND reaper-strict-types-v1-tests)
 add_executable(reaper-polyglot-tests modules/polyglot/tests/test_polyglot.c)
 target_link_libraries(reaper-polyglot-tests PRIVATE reaper_polyglot)
 reaper_enable_native_test_assertions(reaper-polyglot-tests)
 add_test(NAME native-polyglot-runtime-bridge-v1 COMMAND reaper-polyglot-tests)

 add_executable(reaper-language-foundations-tests tests/test_language_foundations.c)
 target_link_libraries(reaper-language-foundations-tests PRIVATE reaper_language_foundations)
 reaper_enable_native_test_assertions(reaper-language-foundations-tests)
 add_test(NAME native-language-foundations-v1 COMMAND reaper-language-foundations-tests)

 add_executable(reaper-zdmo-tests tests/test_zdmo.c)
 target_link_libraries(reaper-zdmo-tests PRIVATE reaper_zdmo)
 reaper_enable_native_test_assertions(reaper-zdmo-tests)
 add_test(NAME native-zdmo-contract COMMAND reaper-zdmo-tests)

 add_executable(reaper-package-tree-tests tests/test_package_tree.c)
 target_link_libraries(reaper-package-tree-tests PRIVATE reaper_package_tree)
 reaper_enable_native_test_assertions(reaper-package-tree-tests)
 add_test(NAME native-package-tree-v1 COMMAND reaper-package-tree-tests)

 add_executable(reaper-ka-profile-tests tests/test_ka_profile.c)
 target_link_libraries(reaper-ka-profile-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-ka-profile-tests)
 add_test(NAME native-ka-profile COMMAND reaper-ka-profile-tests)

 add_executable(reaper-file-format-tests tests/test_file_format.c)
 target_link_libraries(reaper-file-format-tests PRIVATE reaper_file_format)
 reaper_enable_native_test_assertions(reaper-file-format-tests)
 add_test(NAME native-file-format-registry COMMAND reaper-file-format-tests)
 add_executable(reaper-frontend-diagnostics-tests tests/test_frontend_diagnostics.c)
 target_link_libraries(reaper-frontend-diagnostics-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-frontend-diagnostics-tests)
 add_test(NAME native-frontend-diagnostic-registry COMMAND reaper-frontend-diagnostics-tests)
 add_executable(reaper-lexer-tests tests/test_lexer.c)
 target_link_libraries(reaper-lexer-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-lexer-tests)
 add_test(NAME native-lexer COMMAND reaper-lexer-tests)
 add_executable(reaper-archive-migration-tests tests/test_archive_migration.c)
 target_link_libraries(reaper-archive-migration-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-archive-migration-tests)
 add_test(NAME native-archive-migration-audit COMMAND reaper-archive-migration-tests)
 add_executable(reaper-music-genre-tests tests/test_music_genre.c)
 target_link_libraries(reaper-music-genre-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-music-genre-tests)
 add_test(NAME native-music-genre-v1 COMMAND reaper-music-genre-tests)
 add_executable(reaper-typed-expression-tests tests/test_typed_expression.c)
 target_link_libraries(reaper-typed-expression-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-typed-expression-tests)
 add_test(NAME native-typed-expression COMMAND reaper-typed-expression-tests)
 add_executable(reaper-ka-ukrainian-alias-tests tests/test_ka_ukrainian_aliases.c)
 target_link_libraries(reaper-ka-ukrainian-alias-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-ka-ukrainian-alias-tests)
 add_test(NAME native-ka-ukrainian-aliases COMMAND reaper-ka-ukrainian-alias-tests)
 add_executable(reaper-locale-tag-tests tests/test_locale_tag.c)
 target_link_libraries(reaper-locale-tag-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-locale-tag-tests)
 add_test(NAME native-locale-tag COMMAND reaper-locale-tag-tests)

 add_executable(reaper-source-extension-tests tests/test_source_extension.c)
 target_link_libraries(reaper-source-extension-tests PRIVATE reaper_source_extension)
 reaper_enable_native_test_assertions(reaper-source-extension-tests)
 add_test(NAME native-source-extension-composition COMMAND reaper-source-extension-tests)
 add_executable(reaper-neko-tests tests/test_neko.c)
 target_link_libraries(reaper-neko-tests PRIVATE reaper_neko)
 reaper_enable_native_test_assertions(reaper-neko-tests)
 add_test(NAME native-neko-extension-core COMMAND reaper-neko-tests)
 add_executable(reaper-file-composition-tests tests/test_file_composition.c)
 target_link_libraries(reaper-file-composition-tests PRIVATE reaper_file_composition)
 reaper_enable_native_test_assertions(reaper-file-composition-tests)
 add_test(NAME native-file-composition COMMAND reaper-file-composition-tests)
 add_test(NAME native-source-extension-cli
  COMMAND reaper-c --compose-extension ne ka)
 set_tests_properties(native-source-extension-cli PROPERTIES
  PASS_REGULAR_EXPRESSION "neka")
 add_executable(reaper-ir-tests tests/test_ir.c)
 target_link_libraries(reaper-ir-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-ir-tests)
 add_test(NAME native-ir COMMAND reaper-ir-tests)
 add_executable(reaper-godra-tests tests/test_godra.c)
 target_link_libraries(reaper-godra-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-godra-tests)
 add_test(NAME native-godra-language COMMAND reaper-godra-tests)
 add_executable(reaper-parser-tests tests/test_parser.c)
 target_link_libraries(reaper-parser-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-parser-tests)
 add_test(NAME native-parser COMMAND reaper-parser-tests)

 add_executable(reaper-program-parser-tests tests/test_program_parser.c)
 target_link_libraries(reaper-program-parser-tests PRIVATE reaper_native_backend)
 reaper_enable_native_test_assertions(reaper-program-parser-tests)
 add_test(NAME native-program-parser COMMAND reaper-program-parser-tests)

 add_executable(reaper-parser-recovery-tests tests/test_parser_recovery.c)
 target_link_libraries(reaper-parser-recovery-tests PRIVATE reaper_native_backend)
 reaper_enable_native_test_assertions(reaper-parser-recovery-tests)
 add_test(NAME native-parser-recovery COMMAND reaper-parser-recovery-tests)

 add_executable(reaper-frontend-golden-tests tests/golden_runner.c)
 target_link_libraries(reaper-frontend-golden-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-frontend-golden-tests)
 add_test(NAME native-frontend-golden COMMAND reaper-frontend-golden-tests)
 add_test(NAME native-frontend-golden-json COMMAND reaper-frontend-golden-tests --json)

 # Complete-source parser coverage complements the expression Pratt runner.
 add_executable(reaper-program-parser-tests tests/test_program_parser.c)
 target_link_libraries(reaper-program-parser-tests PRIVATE reaper_native_backend)
 reaper_enable_native_test_assertions(reaper-program-parser-tests)
 add_test(NAME native-program-parser COMMAND reaper-program-parser-tests)

 add_executable(reaper-program-golden-tests tests/program_golden_runner.c)
 target_link_libraries(reaper-program-golden-tests PRIVATE reaper_native_backend)
 target_compile_definitions(reaper-program-golden-tests PRIVATE
  REAPER_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
 reaper_enable_native_test_assertions(reaper-program-golden-tests)
 add_test(NAME native-program-frontend-golden COMMAND reaper-program-golden-tests)
 add_test(NAME native-program-frontend-golden-json COMMAND reaper-program-golden-tests --json)

 add_executable(reaper-elf64-linker-tests tests/test_elf64_link.c)
 target_link_libraries(reaper-elf64-linker-tests PRIVATE reaper_elf64_linker)
 reaper_enable_native_test_assertions(reaper-elf64-linker-tests)
 add_test(NAME native-elf64-linker COMMAND reaper-elf64-linker-tests)

 add_executable(reaper-elf64-limine-linker-tests tests/test_elf64_limine_link.c)
 target_link_libraries(reaper-elf64-limine-linker-tests PRIVATE reaper_elf64_linker)
 reaper_enable_native_test_assertions(reaper-elf64-limine-linker-tests)
 add_test(NAME native-elf64-limine-linker COMMAND reaper-elf64-limine-linker-tests)

 add_test(NAME native-reaper-freestanding-backend
    COMMAND ${CMAKE_COMMAND}
        -DREAPER_C=$<TARGET_FILE:reaper-c>
        -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/targets/dak/freestanding_stage0.rpr
        -DCC=${CMAKE_C_COMPILER}
        -DNM=${CMAKE_NM}
        -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/freestanding-backend-smoke
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/freestanding_backend_smoke.cmake)

 add_executable(reaper-dak-kernel-artifact-tests tests/test_dak_kernel_artifact.c)
 target_link_libraries(reaper-dak-kernel-artifact-tests PRIVATE reaper_dak_kernel_artifact)
 reaper_enable_native_test_assertions(reaper-dak-kernel-artifact-tests)
 add_test(NAME native-dak-kernel-artifact COMMAND reaper-dak-kernel-artifact-tests)

 add_test(NAME native-dak-kernel-image-help COMMAND reaper-dak-kernel-image --help)
 set_tests_properties(native-dak-kernel-image-help PROPERTIES
    PASS_REGULAR_EXPRESSION "DAK kernel image tool")

 add_test(NAME native-dak-kernel-image-roundtrip
    COMMAND ${CMAKE_COMMAND}
        -DARTIFACT_TEST=$<TARGET_FILE:reaper-dak-kernel-artifact-tests>
        -DCLI=$<TARGET_FILE:reaper-dak-kernel-image>
        -DOSABI_MARKER=$<TARGET_FILE:reaper-dak-elf-mark-osabi>
        -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/dak-kernel-cli-smoke
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/dak_kernel_image_cli_smoke.cmake)

 add_executable(reaper-style-fabric-tests tests/test_style_fabric.c)
 target_link_libraries(reaper-style-fabric-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-style-fabric-tests)
 add_test(NAME native-style-fabric COMMAND reaper-style-fabric-tests)
reaper_add_native_test("reaper-harw-tests" "native-harw-stream" "tests/test_harw.c" LINK_LIBRARIES "reaper_core")
 add_test(NAME native-harw-example COMMAND reaper-harw verify ${CMAKE_CURRENT_SOURCE_DIR}/examples/cpu_telemetry.harw)
 add_test(NAME native-harw-example-values COMMAND reaper-harw verify-values ${CMAKE_CURRENT_SOURCE_DIR}/examples/cpu_telemetry.harw)
 add_test(NAME native-harw-typed-value-example COMMAND reaper-harw value-check ${CMAKE_CURRENT_SOURCE_DIR}/examples/typed_values.harw)
 add_test(NAME native-harw-jsonl-roundtrip
     COMMAND ${CMAKE_COMMAND}
         -DREAPER_HARW=$<TARGET_FILE:reaper-harw>
         -DHARW_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/sample.jsonl
         -DHARW_JSON_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/sample.json
         -DHARW_WORK_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/harw-jsonl-test
         -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/harw_jsonl_roundtrip.cmake)
reaper_add_native_test("reaper-harw-value-tests" "native-harw-values" "tests/test_harw_value.c" LINK_LIBRARIES "reaper_core")
reaper_add_native_test("reaper-harw-context-tests" "native-harw-context" "tests/test_harw_context.c" LINK_LIBRARIES "reaper_core")
 add_executable(reaper-optimizer-tests tests/test_optimizer.c)
 target_link_libraries(reaper-optimizer-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-optimizer-tests)
 add_test(NAME native-optimizer COMMAND reaper-optimizer-tests)
 add_executable(reaper-lower-tests tests/test_lower.c)
 target_link_libraries(reaper-lower-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-lower-tests)
 add_test(NAME native-lowering COMMAND reaper-lower-tests)
 add_executable(reaper-token-catalog-tests tests/test_token_catalog.c)
 target_link_libraries(reaper-token-catalog-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-token-catalog-tests)
 add_test(NAME native-token-catalog COMMAND reaper-token-catalog-tests)
 add_executable(reaper-linguistic-system-tests tests/test_linguistic_system.c)
 target_link_libraries(reaper-linguistic-system-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-linguistic-system-tests)
 add_test(NAME native-linguistic-system COMMAND reaper-linguistic-system-tests)
 add_executable(reaper-linguistic-pragmatics-tests
     tests/test_linguistic_pragmatics.c
     src/linguistic_pragmatics.c
 )
 target_include_directories(reaper-linguistic-pragmatics-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
 reaper_enable_native_test_assertions(reaper-linguistic-pragmatics-tests)
 add_test(NAME native-linguistic-pragmatics COMMAND reaper-linguistic-pragmatics-tests)
reaper_add_native_test("reaper-project-quality-tests" "native-project-quality" "tests/test_project_quality.c" LINK_LIBRARIES "reaper_core")
 add_executable(reaper-evolution-tests tests/test_evolution.c)
 target_link_libraries(reaper-evolution-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-evolution-tests)
 add_test(NAME native-evolution COMMAND reaper-evolution-tests)

 add_executable(reaper-github-auto-forge-tests tests/test_github_auto_forge.c)
 target_link_libraries(reaper-github-auto-forge-tests PRIVATE reaper_github_auto_forge)
 reaper_enable_native_test_assertions(reaper-github-auto-forge-tests)
 add_test(NAME native-github-auto-forge-release-gate COMMAND reaper-github-auto-forge-tests)
reaper_add_native_test("reaper-framework-tests" "native-framework-family" "tests/test_frameworks.c" LINK_LIBRARIES "reaper_core")
reaper_add_native_test("reaper-next10-framework-tests" "native-next10-framework-registry" "tests/test_framework_next10.c" LINK_LIBRARIES "reaper_next10_frameworks")
 add_executable(reaper-runtime-policy-tests tests/test_runtime_policy.c)
 target_link_libraries(reaper-runtime-policy-tests PRIVATE reaper_runtime_policy)
 reaper_enable_native_test_assertions(reaper-runtime-policy-tests)
 add_test(NAME native-runtime-evolution-policy COMMAND reaper-runtime-policy-tests)
 add_executable(reaper-division-tests tests/test_division.c)
 target_link_libraries(reaper-division-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-division-tests)
 add_test(NAME native-division COMMAND reaper-division-tests)

 add_executable(reaper-seadlow-tests tests/test_seadlow.c)
 target_link_libraries(reaper-seadlow-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-seadlow-tests)
 add_test(NAME native-seadlow-bit-parallel COMMAND reaper-seadlow-tests)

 add_executable(reaper-seadlow-abstract-tests tests/test_seadlow_abstract.c)
 target_link_libraries(reaper-seadlow-abstract-tests PRIVATE reaper_seadlow)
 reaper_enable_native_test_assertions(reaper-seadlow-abstract-tests)
 add_test(NAME native-seadlow-abstract-image COMMAND reaper-seadlow-abstract-tests)

 add_executable(reaper-seadlow-span-tests tests/test_seadlow_spans.c)
 target_link_libraries(reaper-seadlow-span-tests PRIVATE reaper_seadlow)
 reaper_enable_native_test_assertions(reaper-seadlow-span-tests)
 add_test(NAME native-seadlow-scanline-spans COMMAND reaper-seadlow-span-tests)
reaper_add_native_test("reaper-typed-registry-tests" "native-typed-registry" "tests/test_typed_registry.c" LINK_LIBRARIES "reaper_typed_registry")
 add_executable(reaper-chatgpt-github-fabric-tests tests/test_chatgpt_github_fabric.c)
 target_link_libraries(reaper-chatgpt-github-fabric-tests PRIVATE reaper_chatgpt_github_fabric)
 reaper_enable_native_test_assertions(reaper-chatgpt-github-fabric-tests)
 add_test(NAME native-chatgpt-github-fabric-policy COMMAND reaper-chatgpt-github-fabric-tests)

 add_executable(reaper-capability-tests tests/test_capability_suite.c)
 target_link_libraries(reaper-capability-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-capability-tests)
 add_test(NAME native-capabilities COMMAND reaper-capability-tests)
 add_executable(reaper-akira-world-tests tests/test_akira_world.c)
 target_link_libraries(reaper-akira-world-tests PRIVATE reaper_akira_world)
 target_compile_definitions(reaper-akira-world-tests PRIVATE
  REAPER_AKIRA_WORLD_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/domains/akira/world.v1.json"
 )
 reaper_enable_native_test_assertions(reaper-akira-world-tests)
 add_test(NAME native-akira-world-ir COMMAND reaper-akira-world-tests)
 add_test(NAME native-akira-world-cli
  COMMAND reaper-akira-check ${CMAKE_CURRENT_SOURCE_DIR}/domains/akira/world.v1.json
 )

 add_executable(reaper-typed-ir-tests tests/test_typed_ir.c)
 target_link_libraries(reaper-typed-ir-tests PRIVATE reaper_typed_ir)
 reaper_enable_native_test_assertions(reaper-typed-ir-tests)
 add_test(NAME native-typed-ir COMMAND reaper-typed-ir-tests)
 add_executable(reaper-semantic-obligations-tests tests/test_semantic_obligations.c)
 target_link_libraries(reaper-semantic-obligations-tests PRIVATE reaper_semantic_obligations)
 reaper_enable_native_test_assertions(reaper-semantic-obligations-tests)
 add_test(NAME native-semantic-obligations-v1 COMMAND reaper-semantic-obligations-tests)

 add_executable(reaper-typed-ir-v2-tests tests/test_typed_ir_v2.c)
 target_link_libraries(reaper-typed-ir-v2-tests PRIVATE reaper_typed_ir_v2)
 reaper_enable_native_test_assertions(reaper-typed-ir-v2-tests)
 add_test(NAME native-typed-ir-v2-effects-capabilities COMMAND reaper-typed-ir-v2-tests)

 add_executable(reaper-cfg-dominance-tests tests/test_cfg_dominance.c)
 target_link_libraries(reaper-cfg-dominance-tests PRIVATE reaper_cfg_dominance)
 reaper_enable_native_test_assertions(reaper-cfg-dominance-tests)
 add_test(NAME native-cfg-dominance COMMAND reaper-cfg-dominance-tests)

 add_executable(reaper-typed-ir-backend-tests
  tests/test_typed_ir_backend.c
  tests/fixtures/host_typed_ir_backend_fixture.c
 )
 target_link_libraries(reaper-typed-ir-backend-tests PRIVATE reaper_typed_ir_backend)
 target_compile_definitions(reaper-typed-ir-backend-tests PRIVATE
  REAPER_TYPED_IR_BACKEND_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_typed_ir_backend_fixture.c"
 )
 reaper_enable_native_test_assertions(reaper-typed-ir-backend-tests)
 add_test(NAME native-typed-ir-c17-backend COMMAND reaper-typed-ir-backend-tests)

 add_executable(reaper-typed-ir-parameter-backend-tests
  tests/test_typed_ir_parameter_backend.c
  tests/fixtures/host_typed_ir_parameter_backend_fixture.c
 )
 target_link_libraries(reaper-typed-ir-parameter-backend-tests PRIVATE reaper_typed_ir_backend)
 target_compile_definitions(reaper-typed-ir-parameter-backend-tests PRIVATE
  REAPER_TYPED_IR_PARAMETER_BACKEND_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_typed_ir_parameter_backend_fixture.c"
 )
 reaper_enable_native_test_assertions(reaper-typed-ir-parameter-backend-tests)
 add_test(NAME native-typed-ir-parameterized-c17-backend COMMAND reaper-typed-ir-parameter-backend-tests)

 add_executable(reaper-typed-ir-u32-parameter-backend-tests
  tests/test_typed_ir_u32_parameter_backend.c
  tests/fixtures/host_typed_ir_u32_parameter_backend_fixture.c
 )
 target_link_libraries(reaper-typed-ir-u32-parameter-backend-tests PRIVATE reaper_typed_ir_backend)
 target_compile_definitions(reaper-typed-ir-u32-parameter-backend-tests PRIVATE
  REAPER_TYPED_IR_U32_PARAMETER_BACKEND_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_typed_ir_u32_parameter_backend_fixture.c"
 )
 reaper_enable_native_test_assertions(reaper-typed-ir-u32-parameter-backend-tests)
 add_test(NAME native-typed-ir-u32-parameterized-c17-backend COMMAND reaper-typed-ir-u32-parameter-backend-tests)

 add_executable(reaper-typed-ir-u32-backend-tests
  tests/test_typed_ir_u32_backend.c
 )
 target_link_libraries(reaper-typed-ir-u32-backend-tests PRIVATE reaper_typed_ir_backend)
 target_compile_definitions(reaper-typed-ir-u32-backend-tests PRIVATE
  REAPER_TYPED_IR_U32_BACKEND_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_typed_ir_u32_backend_fixture.c"
 )
 reaper_enable_native_test_assertions(reaper-typed-ir-u32-backend-tests)
 add_test(NAME native-typed-ir-u32-c17-backend COMMAND reaper-typed-ir-u32-backend-tests)

 add_executable(reaper-import-backend-tests
  tests/test_import_backend.c
  tests/fixtures/host_backend_fixture.c
 )
 target_link_libraries(reaper-import-backend-tests PRIVATE reaper_core)
 target_compile_definitions(reaper-import-backend-tests PRIVATE
  REAPER_HOST_BACKEND_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_backend_fixture.c"
 )
 add_test(NAME native-import-backend-qualification COMMAND reaper-import-backend-tests)

 add_executable(reaper-backend-arithmetic-tests
  tests/test_backend_arithmetic.c
  tests/fixtures/host_backend_arithmetic_fixture.c
 )
 target_link_libraries(reaper-backend-arithmetic-tests PRIVATE reaper_core)
 target_compile_definitions(reaper-backend-arithmetic-tests PRIVATE
  REAPER_HOST_BACKEND_ARITHMETIC_FIXTURE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/host_backend_arithmetic_fixture.c"
 )
 add_test(NAME native-backend-arithmetic-qualification COMMAND reaper-backend-arithmetic-tests)

 add_executable(reaper-hardware-tests tests/test_hardware.c)
 target_link_libraries(reaper-hardware-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-hardware-tests)
 add_test(NAME native-hardware COMMAND reaper-hardware-tests)
 if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(reaper-hardware-uio-tests tests/test_hardware_uio.c src/hardware_uio.c)
  target_include_directories(reaper-hardware-uio-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_compile_definitions(reaper-hardware-uio-tests PRIVATE REAPER_HW_UIO_TESTING=1)
  target_link_libraries(reaper-hardware-uio-tests PRIVATE reaper_hardware)
  target_compile_options(reaper-hardware-uio-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  reaper_enable_native_test_assertions(reaper-hardware-uio-tests)
  add_test(NAME native-hardware-uio COMMAND reaper-hardware-uio-tests)
 endif()
reaper_add_native_test("reaper-hw-graph-tests" "native-hardware-graph" "tests/test_hw_graph.c" LINK_LIBRARIES "reaper_core")

 add_executable(reaper-firmware-tests tests/test_firmware.c)
 target_link_libraries(reaper-firmware-tests PRIVATE reaper_firmware)
 reaper_enable_native_test_assertions(reaper-firmware-tests)
 add_test(NAME native-firmware-backend COMMAND reaper-firmware-tests)

 add_executable(reaper-system-tests tests/test_system.c)
 target_link_libraries(reaper-system-tests PRIVATE reaper_system)
 reaper_enable_native_test_assertions(reaper-system-tests)
 add_test(NAME native-system-abi COMMAND reaper-system-tests)

  add_executable(reaper-toolforge-plan-tests tests/test_toolforge_plan.c)
  target_link_libraries(reaper-toolforge-plan-tests PRIVATE reaper_toolforge)
  reaper_enable_native_test_assertions(reaper-toolforge-plan-tests)
  add_test(NAME native-toolforge-plan COMMAND reaper-toolforge-plan-tests)

  add_executable(reaper-toolforge-host-tests tests/test_toolforge_host.c)
  target_link_libraries(reaper-toolforge-host-tests PRIVATE reaper_toolforge)
  reaper_enable_native_test_assertions(reaper-toolforge-host-tests)
  add_test(NAME native-toolforge-host-bridge COMMAND reaper-toolforge-host-tests)


 add_executable(reaper-volt15-backend-tests tests/test_volt15_native.c)
 target_link_libraries(reaper-volt15-backend-tests PRIVATE reaper_intrinsics)
 reaper_enable_native_test_assertions(reaper-volt15-backend-tests)
 add_test(NAME native-volt15-backend COMMAND reaper-volt15-backend-tests)

 add_executable(reaper-intrinsic-host-dispatch-tests tests/test_intrinsic_host_dispatch.c)
 target_link_libraries(reaper-intrinsic-host-dispatch-tests PRIVATE reaper_intrinsics)
 reaper_enable_native_test_assertions(reaper-intrinsic-host-dispatch-tests)
 add_test(NAME native-intrinsic-host-dispatch COMMAND reaper-intrinsic-host-dispatch-tests)

 add_executable(reaper-intrinsic-tests tests/test_intrinsics.c)
 target_link_libraries(reaper-intrinsic-tests PRIVATE reaper_intrinsics)
 reaper_enable_native_test_assertions(reaper-intrinsic-tests)
 add_test(NAME native-intrinsic-backend COMMAND reaper-intrinsic-tests)

 add_executable(reaper-dabi64-desktop-tests tests/test_dabi64_desktop.c)
 target_link_libraries(reaper-dabi64-desktop-tests PRIVATE reaper_dabi64_desktop)
 reaper_enable_native_test_assertions(reaper-dabi64-desktop-tests)
 add_test(NAME native-dabi64-desktop-abi COMMAND reaper-dabi64-desktop-tests)
reaper_add_native_test("reaper-dabi64-process-tests" "native-dabi64-process-abi" "tests/test_dabi64_process.c" LINK_LIBRARIES "reaper_dabi64_process")

 add_executable(reaper-dabi64-lir-tests tests/test_dabi64_lir.c)
 target_link_libraries(reaper-dabi64-lir-tests PRIVATE reaper_native_backend)
 reaper_enable_native_test_assertions(reaper-dabi64-lir-tests)
 add_test(NAME native-dabi64-lir-runtime-v1 COMMAND reaper-dabi64-lir-tests)

 add_test(NAME native-dabi64-lir-cli-smoke
  COMMAND ${CMAKE_COMMAND}
   -DREAPER_COMPILER=$<TARGET_FILE:reaper-c>
   -DREAPER_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/dabi64_lir_smoke.rpr
   -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_dabi64_lir_cli.cmake
 )

 foreach(unsupported_fixture IN ITEMS
     dabi64_lir_unsupported_f64.rpr
     dabi64_lir_unsupported_division.rpr
     dabi64_lir_unsupported_lazy_logic.rpr
 )
  add_test(NAME native-dabi64-lir-rejects-${unsupported_fixture}
   COMMAND ${CMAKE_COMMAND}
    -DREAPER_COMPILER=$<TARGET_FILE:reaper-c>
    -DREAPER_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/${unsupported_fixture}
    -DREAPER_EXPECT_FAILURE=ON
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_dabi64_lir_cli.cmake
  )
 endforeach()

 add_executable(reaper-command-palette-tests tests/test_command_palette.c)
 target_link_libraries(reaper-command-palette-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-command-palette-tests)
 add_test(NAME native-command-palette COMMAND reaper-command-palette-tests)

 add_executable(reaper-global-builder-neuro-tests tests/test_global_builder_neuro.c)
 target_link_libraries(reaper-global-builder-neuro-tests PRIVATE reaper_global_builder_neuro)
 reaper_enable_native_test_assertions(reaper-global-builder-neuro-tests)
 add_test(NAME native-global-builder-neuroforge COMMAND reaper-global-builder-neuro-tests)
 add_executable(reaper-lineage-tests tests/test_lineage.c)
 target_link_libraries(reaper-lineage-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-lineage-tests)
 add_test(NAME native-data-lineage COMMAND reaper-lineage-tests)
reaper_add_native_test("reaper-execution-trace-tests" "native-execution-trace" "tests/test_execution_trace.c" LINK_LIBRARIES "reaper_execution_trace")


 add_executable(reaper-architecture-tests tests/test_architecture.c)
 target_link_libraries(reaper-architecture-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-architecture-tests)
 add_test(NAME native-architecture-registry COMMAND reaper-architecture-tests)

 add_executable(reaper-snapshot-audit-tests tests/test_snapshot_audit.c)
 target_link_libraries(reaper-snapshot-audit-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-snapshot-audit-tests)
 add_test(NAME native-snapshot-audit COMMAND reaper-snapshot-audit-tests)

 add_executable(reaper-repo-rule-host-contract-tests tests/test_repo_rule_host_contract.c)
 target_link_libraries(reaper-repo-rule-host-contract-tests PRIVATE reaper_repo_rule_host_contract)
 reaper_enable_native_test_assertions(reaper-repo-rule-host-contract-tests)
 add_test(NAME native-repo-rule-host-contract COMMAND reaper-repo-rule-host-contract-tests)
reaper_add_native_test("reaper-processor-control-tests" "native-processor-control" "tests/test_processor_control.c" LINK_LIBRARIES "reaper_core")

 add_executable(reaper-aether-power-tests tests/test_aether_power.c)
 target_link_libraries(reaper-aether-power-tests PRIVATE reaper_aether_power)
 reaper_enable_native_test_assertions(reaper-aether-power-tests)
 add_test(NAME native-aether-power-policy COMMAND reaper-aether-power-tests)
if(MSVC)
    target_compile_options(reaper-processor-control-tests PRIVATE /UNDEBUG)
else()
    target_compile_options(reaper-processor-control-tests PRIVATE -UNDEBUG)
endif()

 add_executable(reaper-system-feature-tests tests/test_system_features.c)
 target_link_libraries(reaper-system-feature-tests PRIVATE reaper_core)
 reaper_enable_native_test_assertions(reaper-system-feature-tests)
 add_test(NAME native-system-features COMMAND reaper-system-feature-tests)
reaper_add_native_test("reaper-processor-assembler-tests" "processor-native-assembler-rv32i" "tests/test_processor_assembler.c" LINK_LIBRARIES "reaper_processor_assembler")
reaper_add_native_test("reaper-processor-linker-tests" "processor-native-linker-flat-image" "tests/test_processor_linker.c" LINK_LIBRARIES "reaper_processor_assembler" "reaper_processor_linker")
reaper_add_native_test("reaper-processor-emulator-tests" "processor-bounded-rv32i-emulator" "tests/test_processor_emulator.c" LINK_LIBRARIES "reaper_processor_assembler" "reaper_processor_linker" "reaper_processor_emulator")

 add_executable(reaper-retro-tests tests/test_retro_chip8.c)
 target_link_libraries(reaper-retro-tests PRIVATE reaper_retro)
 reaper_enable_native_test_assertions(reaper-retro-tests)
 add_test(NAME native-retro-chip8 COMMAND reaper-retro-tests)
reaper_add_native_test("reaper-processor-rtl-tests" "processor-systemverilog-rtl-emitter" "tests/test_processor_rtl.c" LINK_LIBRARIES "reaper_processor_rtl")
reaper_add_native_test("reaper-processor-formal-tests" "processor-bounded-formal-equivalence" "tests/test_processor_formal.c" LINK_LIBRARIES "reaper_processor_formal")

 add_executable(reaper-platform-runtime-tests tests/test_platform_runtime.c)
target_link_libraries(reaper-platform-runtime-tests PRIVATE reaper_platform_runtime)
reaper_enable_native_test_assertions(reaper-platform-runtime-tests)
add_test(NAME native-platform-runtime-v1 COMMAND reaper-platform-runtime-tests)

add_test(NAME native-ui-runtime-v1 COMMAND reaper-ui-runtime-tests)


add_executable(reaper-ui-filters-tests tests/test_ui_filters.c)
target_link_libraries(reaper-ui-filters-tests PRIVATE reaper_ui_filters)
reaper_enable_native_test_assertions(reaper-ui-filters-tests)
add_test(NAME native-ui-filters-v1 COMMAND reaper-ui-filters-tests)

add_executable(reaper-ui-svg-filter-tests tests/test_ui_svg_filter.c)
target_link_libraries(reaper-ui-svg-filter-tests PRIVATE reaper_ui_filters)
reaper_enable_native_test_assertions(reaper-ui-svg-filter-tests)
add_test(NAME native-ui-svg-filter-v1 COMMAND reaper-ui-svg-filter-tests)

add_executable(reaper-ui-gpu-tests tests/test_ui_gpu.c)
target_link_libraries(reaper-ui-gpu-tests PRIVATE reaper_ui_gpu)
reaper_enable_native_test_assertions(reaper-ui-gpu-tests)
add_test(NAME native-ui-gpu-device-bootstrap COMMAND reaper-ui-gpu-tests)

add_executable(reaper-ui-text-tests tests/test_ui_text_harfbuzz.c)
target_link_libraries(reaper-ui-text-tests PRIVATE reaper_ui_text_harfbuzz)
reaper_enable_native_test_assertions(reaper-ui-text-tests)
add_test(NAME native-ui-harfbuzz-optional-contract COMMAND reaper-ui-text-tests)

if(X11_FOUND)
    add_executable(reaper-ui-host-x11-tests tests/test_ui_host_x11.c)
    target_link_libraries(reaper-ui-host-x11-tests PRIVATE reaper_ui_host_x11)
    reaper_enable_native_test_assertions(reaper-ui-host-x11-tests)
    add_test(NAME native-ui-host-x11-unavailable-path COMMAND reaper-ui-host-x11-tests)
endif()


add_executable(reaper-ffi-tests tests/test_ffi.c)
 target_link_libraries(reaper-ffi-tests PRIVATE reaper_ffi)
 reaper_enable_native_test_assertions(reaper-ffi-tests)
 add_test(NAME native-ffi-abi COMMAND reaper-ffi-tests)
reaper_add_native_test("reaper-framework-suite-tests" "native-framework-registry" "tests/test_framework_suite.c" LINK_LIBRARIES "reaper_frameworks")

 add_executable(reaper-repo-forge-tests tests/test_repo_forge.c)
 target_link_libraries(reaper-repo-forge-tests PRIVATE reaper_repo_forge)
 reaper_enable_native_test_assertions(reaper-repo-forge-tests)
 add_test(NAME native-repo-forge-registry COMMAND reaper-repo-forge-tests)
 find_package(Python3 COMPONENTS Interpreter)
  add_test(NAME python-seven-scenario-backend-parity COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_backend_parity_seven)
  add_test(NAME python-bua-contract COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_bua)
  add_test(NAME python-bua-source-integration COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_bua_integration)
  set_tests_properties(python-seven-scenario-backend-parity PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
 if(Python3_Interpreter_FOUND)
  add_test(NAME python-package-manager-v1 COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_package_manager)
  add_test(NAME python-dabi64-lir-differential
   COMMAND ${CMAKE_COMMAND} -E env
    "REAPER_NATIVE_COMPILER=$<TARGET_FILE:reaper-c>"
    ${Python3_EXECUTABLE} -m unittest tests.test_dabi64_differential -v
  )
  set_tests_properties(python-dabi64-lir-differential PROPERTIES
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  )
   set_tests_properties(python-package-manager-v1 PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
   add_test(NAME python-processor-fabric-typed-ir COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_processor_fabric.py)
  add_test(NAME python-token-catalog COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_token_catalog.py)
  add_test(NAME reaper-diagnostic-catalog-v1 COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_diagnostics.py)
  add_test(NAME reaper-language-service-v1 COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_language_service.py)
  add_test(NAME reaper-debug-adapter-v1 COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_dap.py)
  add_test(NAME python-source-span-contract COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_source_spans.py)
  add_test(NAME python-atomic-quantum COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_atomic_quantum.py)
  add_test(NAME python-skeleton-frameworks COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_skeleton_frameworks)
  add_test(NAME python-framework-programme COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_framework_programme)
  add_test(NAME python-studio-dimension-constructors COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_studio_dimension_constructors.py)
  add_test(NAME python-graphics-minimums COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_graphics_minimums.py)
  add_test(NAME python-system-graphics-minimums COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_system_graphics_minimums.py)
  add_test(NAME python-self-hosting-bootstrap COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_self_hosting.py)
  add_test(NAME python-discourse-semantics COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_discourse_semantics)
  add_test(NAME generated-token-catalog COMMAND ${Python3_EXECUTABLE} tools/generate_token_catalog.py --check)
  add_test(NAME python-patch-pipeline COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_patch_pipeline.py)
  add_test(NAME python-feature-registry COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_feature_registry.py)
  add_test(NAME python-workframe-autoscaling COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_workframe_autoscaling.py)
  add_test(NAME python-hyter-framework-unifier COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_hyter.py -v)
  add_test(NAME most-feature-registry COMMAND ${Python3_EXECUTABLE} tools/validate_features.py language/features.json)
  add_test(NAME most-combinatorial-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_most_matrix.py)
  add_test(NAME most-combinatorial-matrix-data COMMAND ${Python3_EXECUTABLE} tools/validate_most_matrix.py language/most_matrix_20x20.json)
  add_test(NAME systems-language-matrix COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_systems_languages.py)
  add_test(NAME python-extended-runtime COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_extended_runtime.py)
  add_test(NAME python-prism-runtime COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_prism_runtime.py)
  add_test(NAME python-prism-example COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_prism_example.py)
  add_test(NAME python-maza-runtime COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_maza.py)
  add_test(NAME python-extended-metrics COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_metric_extensions.py)
  add_test(NAME python-native-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_native.py)
  add_test(NAME python-embedded-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_embedded_ffi.py)
  add_test(NAME python-dak-target-profile COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_dak_target.py)
  add_test(NAME dak-target-profile-contract COMMAND ${Python3_EXECUTABLE} tools/validate_system_target.py)
  if(UNIX AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|amd64")
    add_test(
      NAME native-dak-systems-elf
      COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/native_dak_systems_smoke.py
        --compiler $<TARGET_FILE:reaper-c>
        --cc ${CMAKE_C_COMPILER}
    )
    set_tests_properties(native-dak-systems-elf PROPERTIES
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
  endif()
  add_test(NAME python-noo-tah-bridge COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_noo_tah.py)
  add_test(NAME python-neko-runtime COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_neko tests.test_neko_runtime tests.test_neko_profiles)
  set_tests_properties(python-neko-runtime PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
  add_test(NAME python-rfs01 COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_rfs01.py)
  add_test(NAME python-rfs01-ffi COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_rfs01_ffi.py)
  foreach(_reaper_test IN ITEMS
      python-processor-fabric-typed-ir
      python-bua-contract
      python-bua-source-integration
      python-hyter-framework-unifier
      python-studio-dimension-constructors
      python-token-catalog
      python-atomic-quantum
      generated-token-catalog
      python-self-hosting-bootstrap
      python-patch-pipeline
      python-feature-registry
      most-feature-registry
      most-combinatorial-matrix
      most-combinatorial-matrix-data
      systems-language-matrix
      python-extended-runtime
      python-extended-metrics
      python-native-ffi
      python-embedded-ffi
      python-noo-tah-bridge
      bootstrap-reproducibility-preflight
  )
    if(TEST ${_reaper_test})
      set_tests_properties(${_reaper_test} PROPERTIES
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    endif()
  endforeach()
 endif()
endif()

add_library(vhs_language_gate STATIC tools/vhs_language_gate/vhs_language_gate.c)
target_include_directories(vhs_language_gate PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/tools/vhs_language_gate)
if(MSVC)
    target_compile_options(vhs_language_gate PRIVATE /W4)
else()
    target_compile_options(vhs_language_gate PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(vhs-language-gate tools/vhs_language_gate/main.c)
target_link_libraries(vhs-language-gate PRIVATE vhs_language_gate)
if(MSVC)
    target_compile_options(vhs-language-gate PRIVATE /W4)
else()
    target_compile_options(vhs-language-gate PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-most-text-tests tests/test_most_text.c src/most_text.c)
    target_include_directories(reaper-most-text-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    if(MSVC)
        target_compile_options(reaper-most-text-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(reaper-most-text-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME most-core-text COMMAND reaper-most-text-tests)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(vhs-language-gate-tests tests/test_vhs_language_gate.c)
    target_link_libraries(vhs-language-gate-tests PRIVATE vhs_language_gate)
    if(MSVC)
        target_compile_options(vhs-language-gate-tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(vhs-language-gate-tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME vhs-c-github-language-gate COMMAND vhs-language-gate-tests)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-ui-extent-tests tests/test_ui_extent.c)
    target_link_libraries(reaper-ui-extent-tests PRIVATE reaper_ui_extent)
    reaper_enable_native_test_assertions(reaper-ui-extent-tests)
    add_test(NAME native-ui-extent-geometry COMMAND reaper-ui-extent-tests)

    add_executable(reaper-ui-spatial-tests tests/test_ui_spatial.c)
    target_link_libraries(reaper-ui-spatial-tests PRIVATE reaper_ui_spatial)
    reaper_enable_native_test_assertions(reaper-ui-spatial-tests)
    add_test(NAME native-ui-spatial-mesh-material-plan COMMAND reaper-ui-spatial-tests)

    add_executable(reaper-web-frontend-tests tests/test_web_frontend.c)
    target_link_libraries(reaper-web-frontend-tests PRIVATE reaper_web_frontend)
    reaper_enable_native_test_assertions(reaper-web-frontend-tests)
    add_test(NAME native-web-frontend-event-queue COMMAND reaper-web-frontend-tests)

    add_executable(reaper-web-render-plan-tests tests/test_web_plan.c)
    target_link_libraries(reaper-web-render-plan-tests PRIVATE reaper_web_frontend)
    reaper_enable_native_test_assertions(reaper-web-render-plan-tests)
    add_test(NAME native-web-render-plan COMMAND reaper-web-render-plan-tests)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-gui-builder-tests tests/test_gui_builder.c)
    target_link_libraries(reaper-gui-builder-tests PRIVATE reaper_gui_builder)
    reaper_enable_native_test_assertions(reaper-gui-builder-tests)
    add_test(NAME native-gui-builder-core COMMAND reaper-gui-builder-tests)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-gui-builder-native-tests tests/test_gui_builder_native.c)
    target_link_libraries(reaper-gui-builder-native-tests PRIVATE reaper_gui_builder_native)
    reaper_enable_native_test_assertions(reaper-gui-builder-native-tests)
    add_test(NAME native-gui-builder-host COMMAND reaper-gui-builder-native-tests)
endif()


# HopeYouRise is an independently buildable engine; Reaper owns language-level
# combat policy and the deterministic application adapters.
add_subdirectory(hyr)

add_library(reaper_hope_you_rise_combat STATIC src/hope_you_rise_combat.c)
target_include_directories(reaper_hope_you_rise_combat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_hope_you_rise_combat PUBLIC hyr)
if(MSVC)
    target_compile_options(reaper_hope_you_rise_combat PRIVATE /W4 /UNDEBUG)
else()
    target_compile_options(reaper_hope_you_rise_combat PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_hope_you_rise_presentation STATIC src/hope_you_rise_presentation.c)
target_include_directories(reaper_hope_you_rise_presentation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_hope_you_rise_presentation PUBLIC reaper_hope_you_rise_combat hyr)
if(MSVC)
    target_compile_options(reaper_hope_you_rise_presentation PRIVATE /W4 /UNDEBUG)
else()
    target_compile_options(reaper_hope_you_rise_presentation PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(reaper_hope_you_rise_architecture STATIC src/hope_you_rise_architecture.c)
target_include_directories(reaper_hope_you_rise_architecture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_hope_you_rise_architecture PRIVATE /W4 /UNDEBUG)
else()
    target_compile_options(reaper_hope_you_rise_architecture PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# One consumer-facing product target composes the existing HYR engine and
# Reaper-owned combat, presentation and architecture contracts. No duplicate
# runtime implementation is introduced at this integration boundary.
add_library(hope_you_rise_runtime INTERFACE)
add_library(HopeYouRise::Runtime ALIAS hope_you_rise_runtime)
target_link_libraries(hope_you_rise_runtime INTERFACE
    hyr
    reaper_hope_you_rise_combat
    reaper_hope_you_rise_presentation
    reaper_hope_you_rise_architecture
)
target_compile_features(hope_you_rise_runtime INTERFACE c_std_17)

if(REAPER_BUILD_TESTS)
    add_executable(reaper-hyr-combat-tests tests/test_hope_you_rise_combat.c)
    target_link_libraries(reaper-hyr-combat-tests PRIVATE HopeYouRise::Runtime)
    reaper_enable_native_test_assertions(reaper-hyr-combat-tests)
    add_test(NAME hope-you-rise-combat-policy COMMAND reaper-hyr-combat-tests)

    add_executable(reaper-hyr-presentation-tests tests/test_hope_you_rise_presentation.c)
    target_link_libraries(reaper-hyr-presentation-tests PRIVATE HopeYouRise::Runtime)
    reaper_enable_native_test_assertions(reaper-hyr-presentation-tests)
    add_test(NAME hope-you-rise-sprite-presentation COMMAND reaper-hyr-presentation-tests)

    add_executable(reaper-hyr-architecture-tests tests/test_hope_you_rise_architecture.c)
    target_link_libraries(reaper-hyr-architecture-tests PRIVATE HopeYouRise::Runtime)
    reaper_enable_native_test_assertions(reaper-hyr-architecture-tests)
    add_test(NAME hope-you-rise-architecture-policy COMMAND reaper-hyr-architecture-tests)
endif()

add_library(reaper_fundamental_atoms STATIC src/fundamental_atoms.c)
target_include_directories(reaper_fundamental_atoms PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_fundamental_atoms PRIVATE /W4)
else()
    target_compile_options(reaper_fundamental_atoms PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-fundamental-atoms-tests tests/test_fundamental_atoms.c)
    target_link_libraries(reaper-fundamental-atoms-tests PRIVATE reaper_fundamental_atoms)
    reaper_enable_native_test_assertions(reaper-fundamental-atoms-tests)
    add_test(NAME reaper-fundamental-atoms-v1 COMMAND reaper-fundamental-atoms-tests)
endif()

if(REAPER_BUILD_TESTS)
    add_executable(reaper-ventu-delivery-tests tests/test_ventu_delivery.c)
    target_link_libraries(reaper-ventu-delivery-tests PRIVATE reaper_ventu_delivery)
    reaper_enable_native_test_assertions(reaper-ventu-delivery-tests)
    add_test(NAME native-ventusample-delivery-assurance-v1 COMMAND reaper-ventu-delivery-tests)
endif()

install(TARGETS reaper_ventu_delivery ARCHIVE DESTINATION lib)
install(FILES include/reaper/ventu_delivery.h DESTINATION include/reaper)
install(TARGETS reaper_fundamental_atoms ARCHIVE DESTINATION lib)
install(TARGETS reaper_win32_fabric ARCHIVE DESTINATION lib)
install(FILES include/reaper/win32_fabric.h DESTINATION include/reaper)
install(FILES include/reaper/fundamental_atoms.h DESTINATION include/reaper)

install(TARGETS reaper-c reaper-godra reaper-harw vhs-language-gate RUNTIME DESTINATION bin)
install(TARGETS reaper_hyter ARCHIVE DESTINATION lib)
install(FILES include/reaper/hyter.h DESTINATION include/reaper)
install(TARGETS reaper_most_text reaper_markdown reaper_volt15 reaper_intrinsics hyr reaper_hope_you_rise_combat reaper_hope_you_rise_presentation ARCHIVE DESTINATION lib)
install(TARGETS reaper_markdown_ffi LIBRARY DESTINATION lib RUNTIME DESTINATION bin ARCHIVE DESTINATION lib)
install(FILES include/reaper/markdown.h DESTINATION include/reaper)
install(TARGETS reaper_kaskad_cascade ARCHIVE DESTINATION lib)
install(FILES include/reaper/kaskad_cascade.h DESTINATION include/reaper)
install(TARGETS reaper_typed_ir_backend ARCHIVE DESTINATION lib)
install(TARGETS reaper_compiler_runtime ARCHIVE DESTINATION lib)
install(FILES include/reaper/compiler_runtime.h DESTINATION include/reaper)

# Bounded C17 stdlib host bindings: file I/O, JSON, subprocess, test runner.
add_library(reaper_stdlib_host STATIC src/stdlib_host.c)
target_include_directories(reaper_stdlib_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(MSVC)
    target_compile_options(reaper_stdlib_host PRIVATE /W4)
else()
    target_compile_options(reaper_stdlib_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(REAPER_BUILD_TESTS)
    reaper_add_native_test(
        reaper-stdlib-host-tests
        native-stdlib-host-v1
        tests/test_stdlib_host.c
        LINK_LIBRARIES reaper_stdlib_host
    )
    if(MSVC)
        target_compile_options(reaper-stdlib-host-tests PRIVATE /W4)
    else()
        target_compile_options(reaper-stdlib-host-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()
install(TARGETS reaper_stdlib_host ARCHIVE DESTINATION lib)

# Standalone Reaper self-execution bridge and reaper-exec CLI launcher.
add_library(reaper_self_exec STATIC src/self_exec.c)
target_include_directories(reaper_self_exec PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(reaper_self_exec PUBLIC reaper_stdlib_host)
if(MSVC)
    target_compile_options(reaper_self_exec PRIVATE /W4)
else()
    target_compile_options(reaper_self_exec PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
add_executable(reaper-exec src/self_exec_cli.c)
target_link_libraries(reaper-exec PRIVATE reaper_self_exec reaper_stdlib_host)
if(MSVC)
    target_compile_options(reaper-exec PRIVATE /W4)
else()
    target_compile_options(reaper-exec PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()
if(REAPER_BUILD_TESTS)
    reaper_add_native_test(
        reaper-self-exec-tests
        native-self-exec-v1
        tests/test_self_exec.c
        LINK_LIBRARIES reaper_self_exec reaper_stdlib_host
    )
endif()
install(TARGETS reaper_self_exec ARCHIVE DESTINATION lib)
install(TARGETS reaper-exec RUNTIME DESTINATION bin)
install(FILES include/reaper/self_exec.h DESTINATION include/reaper)

install(FILES include/reaper/stdlib_host.h DESTINATION include/reaper)
install(TARGETS reaper_strict_types_v1 ARCHIVE DESTINATION lib)
install(TARGETS reaper_ffi ARCHIVE DESTINATION lib)
install(TARGETS reaper_dabi64_runtime ARCHIVE DESTINATION lib)
install(TARGETS reaper_native_backend ARCHIVE DESTINATION lib)
install(FILES
    include/reaper/dabi64_runtime.h
    include/reaper/dabi64_program.h
    include/reaper/dabi64_lir.h
    DESTINATION include/reaper
)
install(TARGETS reaper_ffi_shared
 LIBRARY DESTINATION lib
 RUNTIME DESTINATION bin
 ARCHIVE DESTINATION lib
)
install(TARGETS reaper_hope_you_rise_combat ARCHIVE DESTINATION lib)
install(FILES include/reaper/hope_you_rise_combat.h DESTINATION include/reaper)
install(TARGETS reaper_hope_you_rise_presentation ARCHIVE DESTINATION lib)
install(FILES include/reaper/hope_you_rise_presentation.h DESTINATION include/reaper)
install(TARGETS reaper_hope_you_rise_architecture ARCHIVE DESTINATION lib)
install(FILES include/reaper/hope_you_rise_architecture.h DESTINATION include/reaper)
install(TARGETS reaper_dabi64_runtime ARCHIVE DESTINATION lib)
install(FILES include/reaper/dabi64_runtime.h include/reaper/dabi64_program.h
    DESTINATION include/reaper
)
install(TARGETS reaper_system ARCHIVE DESTINATION lib)
install(TARGETS reaper_toolforge ARCHIVE DESTINATION lib)
install(TARGETS reaper_dabi64_desktop ARCHIVE DESTINATION lib)
install(TARGETS reaper_ui_extent reaper_ui_spatial ARCHIVE DESTINATION lib)
install(FILES include/reaper/ui_spatial.h include/reaper/studio_spatial_renderer.h DESTINATION include/reaper)
install(TARGETS reaper_ui_runtime reaper_vector_canvas reaper_creative_bridge ARCHIVE DESTINATION lib)
install(FILES include/reaper/ui_runtime.h include/reaper/vector_canvas.h include/reaper/creative_bridge.h DESTINATION include/reaper)
install(TARGETS reaper_web_frontend ARCHIVE DESTINATION lib)
install(FILES include/reaper/web_frontend.h include/reaper/web_render_plan.h include/reaper/web_wasm.h DESTINATION include/reaper)
install(FILES include/reaper/most_text.h include/reaper/ffi.h include/reaper/system.h include/reaper/intrinsics.h include/reaper/dabi64_desktop.h include/reaper/architecture.h include/reaper/snapshot_audit.h include/reaper/system_features.h include/reaper/godra.h include/reaper/locale_tag.h include/reaper/linguistic_system.h include/reaper/harw.h include/reaper/harw_value.h include/reaper/harw_context.h include/reaper/volt15.h include/reaper/constructs_runtime.h include/reaper/strict_types_v1.h include/reaper/ui_extent.h include/reaper/hope_you_rise_combat.h include/reaper/hope_you_rise_presentation.h DESTINATION include/reaper)
