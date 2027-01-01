cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.4.0 LANGUAGES C)
    include(CTest)
    set(HYR_ENABLE_TESTS ${BUILD_TESTING})
else()
    set(HYR_ENABLE_TESTS ${REAPER_BUILD_TESTS})
endif()

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_SDL2_HOST "Build the optional SDL2 window, input and rendering host" OFF)
option(HYR_ENABLE_IMAGE_CODECS "Build the optional PNG, JPEG and WebP decoder adapter" OFF)

function(hyr_enable_sanitizers target)
    if(HYR_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endfunction()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(hyr_configure_target target)
    set_target_properties(${target} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()

    if(HYR_ENABLE_SANITIZERS)
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer
            )
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        else()
            message(FATAL_ERROR
                "HYR_ENABLE_SANITIZERS requires GCC, Clang or AppleClang.")
        endif()
    endif()
endfunction()

# Canonical engine core. Platform and image decoding are separate adapters;
# VentuSample owns game-audio processing and the trusted host owns the device.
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
    src/texture_import.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

# Keep the real-time mixer as a separate leaf library for audio-only hosts.
add_library(hyr_audio STATIC src/audio.c)
target_include_directories(hyr_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr_audio PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(hyr PUBLIC m)
endif()

if(HYR_ENABLE_IMAGE_CODECS)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WEBP REQUIRED IMPORTED_TARGET libwebp)

    add_library(hyr-codecs STATIC src/codecs.c)
    add_library(HopeYouRise::Codecs ALIAS hyr-codecs)
    target_include_directories(hyr-codecs PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_link_libraries(hyr-codecs PUBLIC
        hyr PNG::PNG JPEG::JPEG PkgConfig::WEBP
    )
    hyr_configure_target(hyr-codecs)
endif()
hyr_enable_sanitizers(hyr)
hyr_enable_sanitizers(hyr_audio)

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 QUIET CONFIG)
    if(TARGET SDL2::SDL2)
        set(_HYR_SDL2_TARGET SDL2::SDL2)
    elseif(TARGET SDL2::SDL2-static)
        set(_HYR_SDL2_TARGET SDL2::SDL2-static)
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
        set(_HYR_SDL2_TARGET PkgConfig::SDL2)
    endif()

    add_library(hyr-sdl STATIC src/sdl_host.c)
    add_library(HopeYouRise::SDL ALIAS hyr-sdl)
    target_include_directories(hyr-sdl PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_link_libraries(hyr-sdl PUBLIC hyr ${_HYR_SDL2_TARGET})
    hyr_configure_target(hyr-sdl)
endif()
hyr_enable_sanitizers(hyr_ai)

if(HYR_ENABLE_TESTS)
    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)
    add_executable(hyr-audio-tests tests/test_audio.c)
    target_link_libraries(hyr-audio-tests PRIVATE hyr_audio)
    if(MSVC)
        target_compile_options(hyr-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-audio-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(hyr-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-audio-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME hyr-core COMMAND hyr-tests)
    add_test(NAME hyr-audio COMMAND hyr-audio-tests)

    function(hyr_add_test target source)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE ${ARGN})
        hyr_configure_target(${target})
        if(MSVC)
            target_compile_options(${target} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${target} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${target} COMMAND ${target})
    endfunction()

    hyr_add_test(hyr-tests tests/test_hyr.c hyr)
    hyr_add_test(hyr-render-plus-tests tests/test_render_plus.c hyr)
    hyr_add_test(hyr-services-tests tests/test_hyr_services.c hyr)
    hyr_add_test(hyr-systems-tests tests/test_hyr_systems.c hyr)
    hyr_add_test(hyr-texture-tests tests/test_hyr_texture.c hyr)
    hyr_add_test(hyr-techniques-tests tests/test_techniques.c hyr)

    if(HYR_ENABLE_IMAGE_CODECS)
        add_executable(hyr-codecs-tests tests/test_hyr_codecs.c)
        target_link_libraries(hyr-codecs-tests PRIVATE hyr-codecs)
        hyr_configure_target(hyr-codecs-tests)
        if(MSVC)
            target_compile_options(hyr-codecs-tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(hyr-codecs-tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME hyr-codecs COMMAND hyr-codecs-tests)
    endif()
    add_test(NAME hyr-render-plus COMMAND hyr-render-plus-tests)

    add_executable(hyr-services-tests tests/test_hyr_services.c)
    target_link_libraries(hyr-services-tests PRIVATE hyr hyr_audio)
    add_executable(hyr-systems-tests tests/test_hyr_systems.c)
    target_link_libraries(hyr-systems-tests PRIVATE hyr)
    add_executable(hyr-texture-tests tests/test_hyr_texture.c)
    target_link_libraries(hyr-texture-tests PRIVATE hyr)
    add_executable(hyr-techniques-tests tests/test_techniques.c)
    target_link_libraries(hyr-techniques-tests PRIVATE hyr)
    add_executable(hyr-ai-tests tests/test_ai.c)
    target_link_libraries(hyr-ai-tests PRIVATE hyr_ai)
    if(MSVC)
        target_compile_options(hyr-services-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-systems-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-texture-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-techniques-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-ai-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(hyr-services-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-systems-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-texture-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-techniques-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-ai-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    hyr_enable_sanitizers(hyr-tests)
    hyr_enable_sanitizers(hyr-audio-tests)
    hyr_enable_sanitizers(hyr-render-plus-tests)
    hyr_enable_sanitizers(hyr-services-tests)
    hyr_enable_sanitizers(hyr-systems-tests)
    hyr_enable_sanitizers(hyr-texture-tests)
    hyr_enable_sanitizers(hyr-techniques-tests)
    hyr_enable_sanitizers(hyr-ai-tests)
    add_test(NAME hyr-services COMMAND hyr-services-tests)
    add_test(NAME hyr-systems COMMAND hyr-systems-tests)
    add_test(NAME hyr-texture COMMAND hyr-texture-tests)
    add_test(NAME hyr-techniques COMMAND hyr-techniques-tests)
    add_test(NAME hyr-ai COMMAND hyr-ai-tests)
endif()

set(_HYR_INSTALL_TARGETS hyr)
if(TARGET hyr-codecs)
    list(APPEND _HYR_INSTALL_TARGETS hyr-codecs)
endif()

if(HYR_BUILD_SDL_HOST)
    find_package(SDL2 REQUIRED CONFIG)
    add_library(hyr_sdl_host STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl_host PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl_host PUBLIC hyr hyr_audio SDL2::SDL2)
    target_compile_features(hyr_sdl_host PUBLIC c_std_17)
    if(MSVC)
        target_compile_options(hyr_sdl_host PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_sdl_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    install(TARGETS hyr_sdl_host ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()
install(TARGETS hyr hyr_audio hyr_ai ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/hyr/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
        FILES_MATCHING PATTERN "*.h")
