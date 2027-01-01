cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.4.0 LANGUAGES C)
    include(CTest)
    set(HYR_ENABLE_TESTS ${BUILD_TESTING})
else()
    set(HYR_ENABLE_TESTS ${REAPER_BUILD_TESTS})
endif()

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_SDL2_HOST "Build the optional SDL2 window, input and 2D presentation host" OFF)
option(HYR_ENABLE_IMAGE_CODECS "Build optional PNG, JPEG and WebP image import" OFF)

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
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        if(UNIX)
            target_link_libraries(${target} PUBLIC m)
        endif()
        if(HYR_ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

# The deterministic runtime is a single owner for simulation, physics, scene
# state, rollback, asset handles and renderer-neutral draw commands.
add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/render_plus.c
    src/texture_import.c
    src/collision.c
    src/physics.c
    src/scene.c
    src/rollback.c
    src/animation.c
    src/techniques.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
hyr_configure_target(hyr)

# Device output remains a host service. The optional SDL host is presentation
# and input only; it deliberately does not own an audio callback or mixer.
if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 REQUIRED)
    if(TARGET SDL2::SDL2)
        set(HYR_SDL2_TARGET SDL2::SDL2)
    elseif(TARGET SDL2::SDL2-static)
        set(HYR_SDL2_TARGET SDL2::SDL2-static)
    else()
        message(FATAL_ERROR "SDL2 was found without an SDL2::SDL2 imported target")
    endif()
    add_library(hyr-sdl STATIC src/sdl_host.c)
    target_include_directories(hyr-sdl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr-sdl PUBLIC hyr ${HYR_SDL2_TARGET})
    hyr_configure_target(hyr-sdl)
endif()

# Image codecs are optional adapters. The core library remains dependency-free.
if(HYR_ENABLE_IMAGE_CODECS)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_path(HYR_WEBP_INCLUDE_DIR NAMES webp/decode.h)
    find_library(HYR_WEBP_LIBRARY NAMES webp)
    if(NOT HYR_WEBP_INCLUDE_DIR OR NOT HYR_WEBP_LIBRARY)
        message(FATAL_ERROR "HYR_ENABLE_IMAGE_CODECS requires libwebp headers and library")
    endif()
    add_library(hyr-codecs STATIC src/codecs.c)
    target_include_directories(hyr-codecs
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE ${HYR_WEBP_INCLUDE_DIR}
    )
    target_link_libraries(hyr-codecs PUBLIC hyr PNG::PNG JPEG::JPEG ${HYR_WEBP_LIBRARY})
    hyr_configure_target(hyr-codecs)
endif()

if(HYR_ENABLE_TESTS)
    function(hyr_add_test target source test_name)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE hyr)
        hyr_configure_target(${target})
        if(MSVC)
            target_compile_options(${target} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${target} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${test_name} COMMAND ${target})
    endfunction()

    hyr_add_test(hyr-tests tests/test_hyr.c hyr-core)
    hyr_add_test(hyr-render-plus-tests tests/test_render_plus.c hyr-render-plus)
    hyr_add_test(hyr-services-tests tests/test_hyr_services.c hyr-services)
    hyr_add_test(hyr-systems-tests tests/test_hyr_systems.c hyr-systems)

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
endif()

include(GNUInstallDirs)
install(TARGETS hyr ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
if(TARGET hyr-sdl)
    install(TARGETS hyr-sdl ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()
if(TARGET hyr-codecs)
    install(TARGETS hyr-codecs ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
endif()
install(DIRECTORY include/hyr/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "audio.h" EXCLUDE
        PATTERN "hyr_audio.h" EXCLUDE
)
