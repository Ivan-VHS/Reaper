cmake_minimum_required(VERSION 3.16)

include(GNUInstallDirs)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.4.0 LANGUAGES C)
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
option(HYR_ENABLE_SDL2_HOST "Build the optional SDL2 window/input/audio host" OFF)
option(HYR_ENABLE_IMAGE_CODECS "Build optional PNG/JPEG/WebP decoders" OFF)
option(HYR_ENABLE_ZIG_CONFORMANCE "Run optional Zig numerical/geometry conformance tests" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(hyr_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /sdl)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endfunction()

# The core remains allocation-bounded and independent of platform SDKs.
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
target_include_directories(hyr PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
set_target_properties(hyr PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
hyr_apply_warnings(hyr)
if(UNIX)
    target_link_libraries(hyr PUBLIC m)
endif()

# These two audio APIs have overlapping C entry-point names. They are deliberately
# separate targets: select one API family per final executable.
add_library(hyr_audio STATIC src/hyr_audio.c)
target_include_directories(hyr_audio PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
set_target_properties(hyr_audio PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
hyr_apply_warnings(hyr_audio)

add_library(hyr_audio_engine STATIC src/audio.c)
target_include_directories(hyr_audio_engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
set_target_properties(hyr_audio_engine PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)
hyr_apply_warnings(hyr_audio_engine)
if(UNIX)
    target_link_libraries(hyr_audio_engine PUBLIC m)
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    foreach(target hyr hyr_audio hyr_audio_engine)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endforeach()
endif()

if(HYR_ENABLE_IMAGE_CODECS)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(WEBP REQUIRED IMPORTED_TARGET libwebp)

    add_library(hyr_codecs STATIC src/codecs.c)
    target_include_directories(hyr_codecs PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_link_libraries(hyr_codecs PUBLIC hyr PNG::PNG JPEG::JPEG PkgConfig::WEBP)
    hyr_apply_warnings(hyr_codecs)
    if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
        target_compile_options(hyr_codecs PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(hyr_codecs PUBLIC -fsanitize=address,undefined)
    endif()
endif()

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 REQUIRED)
    if(NOT TARGET SDL2::SDL2)
        add_library(SDL2::SDL2 INTERFACE IMPORTED)
        set_target_properties(SDL2::SDL2 PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${SDL2_INCLUDE_DIRS}"
            INTERFACE_LINK_LIBRARIES "${SDL2_LIBRARIES}"
        )
    endif()
    add_library(hyr_sdl_host STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl_host PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    target_link_libraries(hyr_sdl_host PUBLIC hyr hyr_audio SDL2::SDL2)
    hyr_apply_warnings(hyr_sdl_host)
endif()

if(HYR_ENABLE_TESTS)
    foreach(test_name IN ITEMS
        test_hyr
        test_hyr_systems
        test_hyr_texture
        test_render_plus
        test_techniques
        test_hyr_services
    )
        add_executable(${test_name} tests/${test_name}.c)
        target_link_libraries(${test_name} PRIVATE hyr hyr_audio)
        set_target_properties(${test_name} PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        hyr_apply_warnings(${test_name})
        if(MSVC)
            target_compile_options(${test_name} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${test_name} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()

    add_executable(test_audio tests/test_audio.c)
    target_link_libraries(test_audio PRIVATE hyr_audio_engine)
    set_target_properties(test_audio PROPERTIES
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    hyr_apply_warnings(test_audio)
    if(MSVC)
        target_compile_options(test_audio PRIVATE /UNDEBUG)
    else()
        target_compile_options(test_audio PRIVATE -UNDEBUG)
    endif()
    add_test(NAME test_audio COMMAND test_audio)

    if(HYR_ENABLE_IMAGE_CODECS)
        add_executable(test_hyr_codecs tests/test_hyr_codecs.c)
        target_link_libraries(test_hyr_codecs PRIVATE hyr_codecs)
        set_target_properties(test_hyr_codecs PROPERTIES
            C_STANDARD 17
            C_STANDARD_REQUIRED ON
            C_EXTENSIONS OFF
        )
        hyr_apply_warnings(test_hyr_codecs)
        if(MSVC)
            target_compile_options(test_hyr_codecs PRIVATE /UNDEBUG)
        else()
            target_compile_options(test_hyr_codecs PRIVATE -UNDEBUG)
        endif()
        add_test(NAME test_hyr_codecs COMMAND test_hyr_codecs)
    endif()

    if(HYR_ENABLE_ZIG_CONFORMANCE)
        find_program(HYR_ZIG_EXECUTABLE NAMES zig)
        if(NOT HYR_ZIG_EXECUTABLE)
            message(FATAL_ERROR "HYR_ENABLE_ZIG_CONFORMANCE requires Zig; see hyr/zig/README.md")
        endif()
        add_test(
            NAME hyr_zig_conformance
            COMMAND "${HYR_ZIG_EXECUTABLE}" test "${CMAKE_CURRENT_SOURCE_DIR}/zig/src/hyr.zig"
        )
    endif()
endif()

install(TARGETS hyr hyr_audio hyr_audio_engine ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES
    include/hyr/hyr.h
    include/hyr/hyr_animation.h
    include/hyr/hyr_collision.h
    include/hyr/hyr_physics.h
    include/hyr/hyr_rollback.h
    include/hyr/hyr_scene.h
    include/hyr/techniques.h
    include/hyr/hyr_audio.h
    include/hyr/audio.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
)
if(HYR_ENABLE_IMAGE_CODECS)
    install(TARGETS hyr_codecs ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(FILES include/hyr/hyr_codecs.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
endif()
if(HYR_ENABLE_SDL2_HOST)
    install(TARGETS hyr_sdl_host ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(FILES include/hyr/hyr_sdl.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
endif()
