cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.3.0 LANGUAGES C)
    include(CTest)
    if(BUILD_TESTING)
        set(HYR_ENABLE_TESTS ON)
    else()
        set(HYR_ENABLE_TESTS OFF)
    endif()
else()
    if(REAPER_BUILD_TESTS)
        set(HYR_ENABLE_TESTS ON)
    else()
        set(HYR_ENABLE_TESTS OFF)
    endif()
endif()

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_IMAGE_CODECS
    "Build optional PNG, JPEG and WebP decoders (requires external codec libraries)" OFF)
option(HYR_ENABLE_SDL2_HOST
    "Build the optional SDL2 window, input and audio-device host" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Keep the authoritative world, renderer, physics, animation, scene, rollback
# and technique implementations in one linkable engine library.
add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/render_plus.c
    src/animation.c
    src/collision.c
    src/physics.c
    src/rollback.c
    src/scene.c
    src/scene_graph.c
    src/techniques.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# The callback mixer is a separately linkable leaf: it has its own public API
# and must not be hidden inside a target that does not compile audio.c.
add_library(hyr_audio STATIC src/audio.c)
target_include_directories(hyr_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr_audio PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

function(hyr_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

hyr_apply_warnings(hyr)
hyr_apply_warnings(hyr_audio)

if(UNIX)
    target_link_libraries(hyr PUBLIC m)
    target_link_libraries(hyr_audio PUBLIC m)
endif()

function(hyr_apply_sanitizers target)
    if(HYR_ENABLE_SANITIZERS AND NOT MSVC
       AND CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined -fno-omit-frame-pointer)
        get_target_property(_hyr_target_type ${target} TYPE)
        if(NOT _hyr_target_type STREQUAL "STATIC_LIBRARY")
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

hyr_apply_sanitizers(hyr)
hyr_apply_sanitizers(hyr_audio)

# SDL2 is a host adapter, not a dependency of the deterministic C17 runtime.
if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 REQUIRED CONFIG)
    if(TARGET SDL2::SDL2)
        set(HYR_SDL2_TARGET SDL2::SDL2)
    elseif(TARGET SDL2::SDL2-static)
        set(HYR_SDL2_TARGET SDL2::SDL2-static)
    else()
        message(FATAL_ERROR
            "SDL2 was found, but it did not export SDL2::SDL2 or SDL2::SDL2-static.")
    endif()

    add_library(hyr_sdl_host STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl_host PUBLIC hyr hyr_audio ${HYR_SDL2_TARGET})
    set_target_properties(hyr_sdl_host PROPERTIES
        C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    hyr_apply_warnings(hyr_sdl_host)
    hyr_apply_sanitizers(hyr_sdl_host)
endif()

# Third-party image codecs stay opt-in. The base game runtime remains dependency-free.
if(HYR_ENABLE_IMAGE_CODECS)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_path(HYR_WEBP_INCLUDE_DIR NAMES webp/decode.h)
    find_library(HYR_WEBP_LIBRARY NAMES webp)
    if(NOT HYR_WEBP_INCLUDE_DIR OR NOT HYR_WEBP_LIBRARY)
        message(FATAL_ERROR
            "HYR_ENABLE_IMAGE_CODECS requires the WebP development headers and library.")
    endif()

    add_library(hyr_codecs STATIC src/codecs.c)
    target_include_directories(hyr_codecs PRIVATE ${HYR_WEBP_INCLUDE_DIR})
    target_link_libraries(hyr_codecs PUBLIC hyr PNG::PNG JPEG::JPEG ${HYR_WEBP_LIBRARY})
    set_target_properties(hyr_codecs PROPERTIES
        C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    hyr_apply_warnings(hyr_codecs)
    hyr_apply_sanitizers(hyr_codecs)
endif()

if(HYR_ENABLE_TESTS)
    enable_testing()

    function(hyr_add_test target source test_name)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE ${ARGN})
        set_target_properties(${target} PROPERTIES
            C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
        hyr_apply_warnings(${target})
        hyr_apply_sanitizers(${target})
        if(MSVC)
            target_compile_options(${target} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${target} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${test_name} COMMAND ${target})
    endfunction()

    hyr_add_test(hyr-tests tests/test_hyr.c hyr-core hyr)
    hyr_add_test(hyr-audio-tests tests/test_audio.c hyr-audio hyr_audio)
    hyr_add_test(hyr-render-plus-tests tests/test_render_plus.c hyr-render-plus hyr)

    # These were already implemented test suites but were not part of CTest.
    hyr_add_test(hyr-services-tests tests/test_hyr_services.c hyr-services hyr hyr_audio)
    hyr_add_test(hyr-systems-tests tests/test_hyr_systems.c hyr-systems hyr)
    hyr_add_test(hyr-texture-tests tests/test_hyr_texture.c hyr-texture hyr)
    hyr_add_test(hyr-techniques-tests tests/test_techniques.c hyr-techniques hyr)

    if(HYR_ENABLE_IMAGE_CODECS)
        hyr_add_test(hyr-codecs-tests tests/test_hyr_codecs.c hyr-codecs hyr_codecs)
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS hyr hyr_audio
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(TARGET hyr_codecs)
    install(TARGETS hyr_codecs ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()
if(TARGET hyr_sdl_host)
    install(TARGETS hyr_sdl_host ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()
install(DIRECTORY include/hyr/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
    FILES_MATCHING PATTERN "*.h")
