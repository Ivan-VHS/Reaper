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

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(hyr STATIC src/hyr.c src/render.c src/render_plus.c)
add_library(hyr_audio STATIC src/audio.c)

foreach(target IN ITEMS hyr hyr_audio)
    target_include_directories(${target} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set_target_properties(${target} PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
endforeach()

if(UNIX)
    target_link_libraries(hyr PUBLIC m)
    target_link_libraries(hyr_audio PUBLIC m)
endif()

if(MSVC)
    target_compile_options(hyr PRIVATE /W4 /sdl)
    target_compile_options(hyr_audio PRIVATE /W4 /sdl)
else()
    foreach(target IN ITEMS hyr hyr_audio)
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endforeach()
endif()

if(HYR_ENABLE_SANITIZERS AND NOT MSVC)
    foreach(target IN ITEMS hyr hyr_audio)
        target_compile_options(${target} PUBLIC
            -fsanitize=address,undefined -fno-omit-frame-pointer
        )
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endforeach()
endif()

if(HYR_ENABLE_TESTS)
    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)

    add_executable(hyr-audio-tests tests/test_audio.c)
    target_link_libraries(hyr-audio-tests PRIVATE hyr_audio)

    add_executable(hyr-render-plus-tests tests/test_render_plus.c)
    target_link_libraries(hyr-render-plus-tests PRIVATE hyr)

    if(MSVC)
        foreach(target IN ITEMS hyr-tests hyr-audio-tests hyr-render-plus-tests)
            target_compile_options(${target} PRIVATE /W4 /UNDEBUG)
        endforeach()
    else()
        foreach(target IN ITEMS hyr-tests hyr-audio-tests hyr-render-plus-tests)
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG
            )
        endforeach()
    endif()

    add_test(NAME hyr-core COMMAND hyr-tests)
    add_test(NAME hyr-audio COMMAND hyr-audio-tests)
    add_test(NAME hyr-render-plus COMMAND hyr-render-plus-tests)
endif()

include(GNUInstallDirs)
install(TARGETS hyr hyr_audio ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES
    include/hyr/hyr.h
    include/hyr/hyr_render_plus.h
    include/hyr/audio.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr
)
