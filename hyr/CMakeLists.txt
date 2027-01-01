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
option(HYR_ENABLE_SDL2_HOST "Build the optional SDL2 window, input and audio host" OFF)
option(HYR_ENABLE_IMAGE_CODECS "Build the optional PNG, JPEG and WebP decoder adapter" OFF)

include(GNUInstallDirs)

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

# Canonical engine core. Platform, image decoding and audio are separate
# adapters so hosts can consume only the capabilities they actually provide.
add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/render_plus.c
    src/animation.c
    src/collision.c
    src/physics.c
    src/rollback.c
    src/scene.c
    src/techniques.c
    src/texture_import.c
)
add_library(HopeYouRise::Core ALIAS hyr)
target_include_directories(hyr PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
hyr_configure_target(hyr)
if(UNIX)
    target_link_libraries(hyr PUBLIC m)
endif()

add_library(hyr_audio STATIC src/audio.c)
add_library(HopeYouRise::Audio ALIAS hyr_audio)
target_include_directories(hyr_audio PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
hyr_configure_target(hyr_audio)
if(UNIX)
    target_link_libraries(hyr_audio PUBLIC m)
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
    target_link_libraries(hyr-sdl PUBLIC hyr hyr_audio ${_HYR_SDL2_TARGET})
    hyr_configure_target(hyr-sdl)
endif()

if(HYR_ENABLE_TESTS)
    enable_testing()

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
    hyr_add_test(hyr-audio-tests tests/test_audio.c hyr_audio)
    hyr_add_test(hyr-render-plus-tests tests/test_render_plus.c hyr)
    hyr_add_test(hyr-services-tests tests/test_hyr_services.c hyr hyr_audio)
    hyr_add_test(hyr-systems-tests tests/test_hyr_systems.c hyr)
    hyr_add_test(hyr-texture-tests tests/test_hyr_texture.c hyr)
    hyr_add_test(hyr-techniques-tests tests/test_techniques.c hyr)

    if(HYR_ENABLE_IMAGE_CODECS)
        hyr_add_test(hyr-codecs-tests tests/test_hyr_codecs.c hyr-codecs)
    endif()
endif()

set(_HYR_INSTALL_TARGETS hyr hyr_audio)
if(TARGET hyr-codecs)
    list(APPEND _HYR_INSTALL_TARGETS hyr-codecs)
endif()
if(TARGET hyr-sdl)
    list(APPEND _HYR_INSTALL_TARGETS hyr-sdl)
endif()
install(TARGETS ${_HYR_INSTALL_TARGETS}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/hyr/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
    FILES_MATCHING PATTERN "*.h"
)
