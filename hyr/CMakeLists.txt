cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.3.0 LANGUAGES C)
    include(CTest)
    set(HYR_ENABLE_TESTS ${BUILD_TESTING})
else()
    set(HYR_ENABLE_TESTS ${REAPER_BUILD_TESTS})
endif()

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(HYR_ENABLE_SDL2_HOST "Build the SDL2 accelerated renderer and native host provider" ON)
option(HYR_ENABLE_IMAGE_CODECS "Build PNG/JPEG/WebP image decoders when dependencies are available" ON)

add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/texture_import.c
    src/physics.c
    src/audio.c
    src/scene.c
    src/rollback.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr PROPERTIES POSITION_INDEPENDENT_CODE ON)
hyr_apply_quality_flags(hyr)

find_package(PkgConfig QUIET)

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 QUIET CONFIG)
    if(TARGET SDL2::SDL2)
        set(HYR_SDL_TARGET SDL2::SDL2)
    elseif(TARGET SDL2::SDL2-static)
        set(HYR_SDL_TARGET SDL2::SDL2-static)
    elseif(PkgConfig_FOUND)
        pkg_check_modules(HYR_SDL2 QUIET IMPORTED_TARGET sdl2)
        if(TARGET PkgConfig::HYR_SDL2)
            set(HYR_SDL_TARGET PkgConfig::HYR_SDL2)
        endif()
    endif()

    if(HYR_SDL_TARGET)
        add_library(hyr-sdl STATIC src/sdl_host.c)
        target_include_directories(hyr-sdl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(hyr-sdl PUBLIC hyr ${HYR_SDL_TARGET})
        set_target_properties(hyr-sdl PROPERTIES POSITION_INDEPENDENT_CODE ON)
        if(MSVC)
            target_compile_options(hyr-sdl PRIVATE /W4 /sdl)
        else()
            target_compile_options(hyr-sdl PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
        message(STATUS "HYR: SDL2 accelerated renderer/window/input/audio provider enabled")
    else()
        message(STATUS "HYR: SDL2 not found; hyr-sdl target is unavailable")
    endif()
endif()

# Optional game-audio runtime. It is separate from the deterministic world tick
# and never acquires a physical audio device or calls host services.
add_library(hyr_audio STATIC src/audio.c)
target_include_directories(hyr_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr_audio PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(hyr_audio PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr_audio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(HYR_ENABLE_TESTS)
    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)
    hyr_apply_quality_flags(hyr-tests)
    add_test(NAME hyr-core COMMAND hyr-tests)

    add_executable(hyr-audio-tests tests/test_audio.c)
    target_link_libraries(hyr-audio-tests PRIVATE hyr_audio)
    if(MSVC)
        target_compile_options(hyr-audio-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(hyr-audio-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME hyr-audio COMMAND hyr-audio-tests)
endif()

include(GNUInstallDirs)
install(TARGETS hyr hyr_audio ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES include/hyr/hyr.h include/hyr/audio.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
