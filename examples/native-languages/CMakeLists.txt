cmake_minimum_required(VERSION 3.20)
project(IVHSNativeLanguageSupport VERSION 1.0.0 LANGUAGES C ASM)

include(CTest)

set(IVHS_C_STANDARD "17" CACHE STRING "C standard for this repository's native fixtures")
if(NOT IVHS_C_STANDARD MATCHES "^(11|17)$")
    message(FATAL_ERROR "IVHS_C_STANDARD must be 11 or 17")
endif()
set(CMAKE_C_STANDARD ${IVHS_C_STANDARD})
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(IVHS_ENABLE_NASM "Build the NASM x86-64 fixture when NASM is available" ON)

add_library(ivhs_native STATIC embedded-c/ivhs_native.c)
target_include_directories(ivhs_native PUBLIC embedded-c/include)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND UNIX)
    target_sources(ivhs_native PRIVATE assembly/x86_64/add_gas.S)
    target_compile_definitions(ivhs_native PUBLIC IVHS_HAVE_X86_64_GAS=1)

    if(IVHS_ENABLE_NASM)
        find_program(IVHS_NASM_EXECUTABLE nasm)
        if(IVHS_NASM_EXECUTABLE)
            enable_language(ASM_NASM)
            target_sources(ivhs_native PRIVATE assembly/x86_64/add_nasm.asm)
            target_compile_definitions(ivhs_native PUBLIC IVHS_HAVE_NASM=1)
        endif()
    endif()
endif()

if(BUILD_TESTING)
    add_executable(ivhs_native_tests tests/native_language_tests.c)
    target_link_libraries(ivhs_native_tests PRIVATE ivhs_native)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(ivhs_native PRIVATE
            $<$<COMPILE_LANGUAGE:C>:-Wall>
            $<$<COMPILE_LANGUAGE:C>:-Wextra>
            $<$<COMPILE_LANGUAGE:C>:-Wpedantic>
            $<$<COMPILE_LANGUAGE:C>:-Werror>)
        target_compile_options(ivhs_native_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME native-language-contracts COMMAND ivhs_native_tests)
endif()
