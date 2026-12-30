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

add_library(hyr STATIC src/hyr.c src/render.c src/audio.c)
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
    target_compile_options(hyr_audio PRIVATE /W4 /sdl)
else()
    target_compile_options(hyr_audio PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(HYR_ENABLE_TESTS)
    add_executable(hyr-tests tests/test_hyr.c)
    target_link_libraries(hyr-tests PRIVATE hyr)
    add_executable(hyr-audio-tests tests/test_audio.c)
    target_link_libraries(hyr-audio-tests PRIVATE hyr)
    if(MSVC)
        target_compile_options(hyr-tests PRIVATE /W4 /UNDEBUG)
        target_compile_options(hyr-audio-tests PRIVATE /W4 /UNDEBUG)
    else()
        target_compile_options(hyr-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
        target_compile_options(hyr-audio-tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -UNDEBUG)
    endif()
    add_test(NAME hyr-core COMMAND hyr-tests)
    add_test(NAME hyr-audio COMMAND hyr-audio-tests)
endif()

include(GNUInstallDirs)
install(TARGETS hyr hyr_audio ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES include/hyr/hyr.h include/hyr/audio.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/hyr)
