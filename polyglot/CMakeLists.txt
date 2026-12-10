cmake_minimum_required(VERSION 3.21)
project(VhsPolyglotContract VERSION 1.0.0 LANGUAGES C CXX)

include(CTest)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(_vhs_bin_dir "${CMAKE_CURRENT_BINARY_DIR}/bin")
foreach(_kind RUNTIME LIBRARY ARCHIVE)
    set(CMAKE_${_kind}_OUTPUT_DIRECTORY "${_vhs_bin_dir}")
    foreach(_config Debug Release RelWithDebInfo MinSizeRel)
        set(CMAKE_${_kind}_OUTPUT_DIRECTORY_${_config} "${_vhs_bin_dir}")
    endforeach()
endforeach()

add_library(vhs_polyglot SHARED src/vhs_polyglot.c include/vhs_polyglot.h)
target_include_directories(vhs_polyglot PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(vhs_polyglot PRIVATE VHS_POLYGLOT_BUILD=1)
set_target_properties(vhs_polyglot PROPERTIES
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES)

if(MSVC)
    target_compile_options(vhs_polyglot PRIVATE /W4 /WX)
else()
    target_compile_options(vhs_polyglot PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(BUILD_TESTING)
    add_executable(vhs_polyglot_abi_c tests/abi_c_test.c)
    target_link_libraries(vhs_polyglot_abi_c PRIVATE vhs_polyglot)
    target_include_directories(vhs_polyglot_abi_c PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

    add_executable(vhs_polyglot_abi_cpp tests/abi_cpp_test.cpp)
    target_link_libraries(vhs_polyglot_abi_cpp PRIVATE vhs_polyglot)
    target_include_directories(vhs_polyglot_abi_cpp PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/cpp")

    if(MSVC)
        target_compile_options(vhs_polyglot_abi_c PRIVATE /W4 /WX)
        target_compile_options(vhs_polyglot_abi_cpp PRIVATE /W4 /WX)
    else()
        target_compile_options(vhs_polyglot_abi_c PRIVATE -Wall -Wextra -Wpedantic -Werror)
        target_compile_options(vhs_polyglot_abi_cpp PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    add_test(NAME polyglot.abi.c COMMAND vhs_polyglot_abi_c)
    add_test(NAME polyglot.abi.cpp COMMAND vhs_polyglot_abi_cpp)

    add_custom_command(TARGET vhs_polyglot POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/managed-native"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:vhs_polyglot>"
            "${CMAKE_CURRENT_BINARY_DIR}/managed-native/$<TARGET_FILE_NAME:vhs_polyglot>"
        VERBATIM)
endif()
