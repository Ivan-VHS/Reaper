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

function(hyr_apply_quality_flags target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /sdl)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
        )
        if(HYR_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            get_target_property(_hyr_target_type ${target} TYPE)
            if(NOT _hyr_target_type STREQUAL "STATIC_LIBRARY")
                target_link_options(${target} PRIVATE -fsanitize=address,undefined)
            endif()
        endif()
    endif()
endfunction()

add_library(hyr STATIC
    src/hyr.c
    src/render.c
    src/scene.c
    src/collision.c
    src/animation.c
)
target_include_directories(hyr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(hyr PROPERTIES POSITION_INDEPENDENT_CODE ON)
hyr_apply_quality_flags(hyr)

add_subdirectory(audio)

if(HYR_ENABLE_TESTS)
    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)
    hyr_apply_quality_flags(hyr-tests)
    add_test(NAME hyr-core COMMAND hyr-tests)

    add_executable(hyr-systems-tests tests/test_hyr_systems.c)
    target_link_libraries(hyr-systems-tests PRIVATE hyr)
    hyr_apply_quality_flags(hyr-systems-tests)
    add_test(NAME hyr-systems COMMAND hyr-systems-tests)
endif()
