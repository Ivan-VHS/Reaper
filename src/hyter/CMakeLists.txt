cmake_minimum_required(VERSION 3.16)
project(ReaperHyter VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)

if(DEFINED REAPER_BUILD_TESTS)
    set(_hyter_build_tests ${REAPER_BUILD_TESTS})
else()
    set(_hyter_build_tests ${BUILD_TESTING})
endif()

add_library(reaper_hyter STATIC ../src/hyter.c)
target_include_directories(reaper_hyter PUBLIC ../include)
set_target_properties(reaper_hyter PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(reaper_hyter PRIVATE /W4)
else()
    target_compile_options(reaper_hyter PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(_hyter_build_tests)
    add_executable(reaper_hyter_tests ../tests/test_hyter.c)
    target_link_libraries(reaper_hyter_tests PRIVATE reaper_hyter)
    if(MSVC)
        target_compile_options(reaper_hyter_tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(reaper_hyter_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG
        )
    endif()
    add_test(NAME hyter-c17-pruning COMMAND reaper_hyter_tests)
endif()
