cmake_minimum_required(VERSION 3.16)
project(IVHFunctionAccess LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(ivh_function_access STATIC
    src/registry.c
    src/project_catalog.c
    src/project_actions.c
)
target_include_directories(ivh_function_access PUBLIC include)
if(MSVC)
    target_compile_options(ivh_function_access PRIVATE /W4 /sdl /utf-8)
else()
    target_compile_options(ivh_function_access PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
add_executable(function_access src/main.c)
target_link_libraries(function_access PRIVATE ivh_function_access)

if(WIN32)
    add_executable(function_access_gui WIN32 src/win32_main.c)
    target_link_libraries(function_access_gui PRIVATE ivh_function_access user32 gdi32)
    if(MSVC)
        target_compile_options(function_access_gui PRIVATE /W4 /sdl /utf-8)
    else()
        target_compile_options(function_access_gui PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
        )
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(function_access_tests tests/test_registry.c)
    target_link_libraries(function_access_tests PRIVATE ivh_function_access)
    add_test(NAME function_access_registry COMMAND function_access_tests)
    add_test(NAME function_access_cli_multiword_search COMMAND function_access search "Reaper" "native")
    set_tests_properties(function_access_cli_multiword_search PROPERTIES PASS_REGULAR_EXPRESSION "Reaper native compiler/runtime")
endif()
