cmake_minimum_required(VERSION 3.16)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(HopeYouRise VERSION 0.4.0 LANGUAGES C)
    include(CTest)
    set(HYR_ENABLE_TESTS ${BUILD_TESTING})
else()
    set(HYR_ENABLE_TESTS ${REAPER_BUILD_TESTS})
endif()

option(HYR_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(HYR_ENABLE_IMAGE_CODECS "Build optional PNG, JPEG and WebP image decoding" OFF)
option(HYR_ENABLE_SDL2_VIDEO_HOST "Build the optional SDL2 window, input and accelerated presentation host" OFF)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(hyr STATIC
    src/hyr.c
    src/animation.c
    src/collision.c
    src/physics.c
    src/rollback.c
    src/scene.c
    src/techniques.c
    src/texture_import.c
    src/render.c
    src/render_plus.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(UNIX)
    target_link_libraries(hyr PUBLIC m)
endif()

if(MSVC)
    target_compile_options(hyr PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(hyr PUBLIC
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(hyr PUBLIC -fsanitize=address,undefined)
endif()

if(HYR_ENABLE_IMAGE_CODECS)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_path(HYR_WEBP_INCLUDE_DIR NAMES webp/decode.h)
    find_library(HYR_WEBP_LIBRARY NAMES webp)
    if(NOT HYR_WEBP_INCLUDE_DIR OR NOT HYR_WEBP_LIBRARY)
        message(FATAL_ERROR "HYR_ENABLE_IMAGE_CODECS requires WebP development headers and library")
    endif()

    add_library(hyr_codecs STATIC src/codecs.c)
    target_include_directories(hyr_codecs PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${HYR_WEBP_INCLUDE_DIR}
    )
    target_link_libraries(hyr_codecs PUBLIC PNG::PNG JPEG::JPEG ${HYR_WEBP_LIBRARY})
    set_target_properties(hyr_codecs PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(hyr_codecs PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_codecs PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
    if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
        target_compile_options(hyr_codecs PUBLIC
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(hyr_codecs PUBLIC -fsanitize=address,undefined)
    endif()
endif()

if(HYR_ENABLE_SDL2_VIDEO_HOST)
    find_package(SDL2 CONFIG REQUIRED)
    add_library(hyr_sdl_video STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl_video PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl_video PUBLIC hyr SDL2::SDL2)
    set_target_properties(hyr_sdl_video PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(hyr_sdl_video PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_sdl_video PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 CONFIG REQUIRED)
    add_library(hyr_sdl STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl PUBLIC hyr SDL2::SDL2)
    target_compile_features(hyr_sdl PUBLIC c_std_17)
    if(MSVC)
        target_compile_options(hyr_sdl PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_sdl PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 CONFIG REQUIRED)
    add_library(hyr_sdl STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl PUBLIC hyr SDL2::SDL2)
    target_compile_features(hyr_sdl PUBLIC c_std_17)
    if(MSVC)
        target_compile_options(hyr_sdl PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_sdl PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

if(HYR_ENABLE_SDL2_HOST)
    find_package(SDL2 CONFIG REQUIRED)
    add_library(hyr_sdl STATIC src/sdl_host.c)
    target_include_directories(hyr_sdl PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(hyr_sdl PUBLIC hyr SDL2::SDL2)
    target_compile_features(hyr_sdl PUBLIC c_std_17)
    if(MSVC)
        target_compile_options(hyr_sdl PRIVATE /W4 /sdl)
    else()
        target_compile_options(hyr_sdl PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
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
    enable_testing()

    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)

    add_executable(hyr-render-plus-tests tests/test_render_plus.c)
    target_link_libraries(hyr-render-plus-tests PRIVATE hyr)

    add_executable(hyr-systems-tests tests/test_hyr_systems.c)
    target_link_libraries(hyr-systems-tests PRIVATE hyr)

    add_executable(hyr-services-tests tests/test_hyr_services.c)
    target_link_libraries(hyr-services-tests PRIVATE hyr)

    add_executable(hyr-texture-tests tests/test_hyr_texture.c)
    target_link_libraries(hyr-texture-tests PRIVATE hyr)

    add_executable(hyr-techniques-tests tests/test_techniques.c)
    target_link_libraries(hyr-techniques-tests PRIVATE hyr)

    if(MSVC)
        foreach(target IN ITEMS
            hyr-tests hyr-render-plus-tests hyr-systems-tests
            hyr-services-tests hyr-texture-tests hyr-techniques-tests
        )
            target_compile_options(${target} PRIVATE /W4 /UNDEBUG)
        endforeach()
    else()
        foreach(target IN ITEMS
            hyr-tests hyr-render-plus-tests hyr-systems-tests
            hyr-texture-tests hyr-techniques-tests
        )
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endforeach()
    endif()

    add_test(NAME hyr-core COMMAND hyr-tests)
    add_test(NAME hyr-render-plus COMMAND hyr-render-plus-tests)
    add_test(NAME hyr-systems COMMAND hyr-systems-tests)
    add_test(NAME hyr-services COMMAND hyr-services-tests)
    add_test(NAME hyr-texture COMMAND hyr-texture-tests)
    add_test(NAME hyr-techniques COMMAND hyr-techniques-tests)

    if(HYR_ENABLE_IMAGE_CODECS)
        add_executable(hyr-codecs-tests tests/test_hyr_codecs.c)
        target_link_libraries(hyr-codecs-tests PRIVATE hyr_codecs)
        if(MSVC)
            target_compile_options(hyr-codecs-tests PRIVATE /W4 /UNDEBUG)
        else()
            target_compile_options(hyr-codecs-tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endif()
        add_test(NAME hyr-codecs COMMAND hyr-codecs-tests)
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS hyr ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
if(TARGET hyr_sdl_video)
    install(TARGETS hyr_sdl_video ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(FILES include/hyr/hyr_sdl.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
    )
endif()
install(FILES
    include/hyr/hyr.h
    include/hyr/hyr_animation.h
    include/hyr/hyr_collision.h
    include/hyr/hyr_physics.h
    include/hyr/hyr_render_plus.h
    include/hyr/hyr_rollback.h
    include/hyr/hyr_scene.h
    include/hyr/techniques.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
)
if(TARGET hyr_codecs)
    install(TARGETS hyr_codecs ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
    install(FILES include/hyr/hyr_codecs.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
    )
endif()
