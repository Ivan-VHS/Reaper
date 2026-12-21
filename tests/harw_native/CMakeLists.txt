cmake_minimum_required(VERSION 3.16)
project(ReaperHarwNative VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

get_filename_component(REAPER_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(REAPER_INCLUDE "${REAPER_ROOT}/include")
set(REAPER_SOURCE "${REAPER_ROOT}/src")
set(REAPER_TESTS "${REAPER_ROOT}/tests")
set(REAPER_EXAMPLES "${REAPER_ROOT}/examples")

add_library(reaper_harw STATIC
    "${REAPER_SOURCE}/harw.c"
    "${REAPER_SOURCE}/harw_value.c"
)
target_include_directories(reaper_harw PUBLIC "${REAPER_INCLUDE}")

add_executable(reaper-harw "${REAPER_SOURCE}/harw_cli.c")
target_link_libraries(reaper-harw PRIVATE reaper_harw)

add_executable(reaper-harw-tests "${REAPER_TESTS}/test_harw.c")
target_link_libraries(reaper-harw-tests PRIVATE reaper_harw)

add_executable(reaper-harw-value-tests "${REAPER_TESTS}/test_harw_value.c")
target_link_libraries(reaper-harw-value-tests PRIVATE reaper_harw)

add_executable(reaper-harw-context-tests "${REAPER_TESTS}/test_harw_context.c")
target_link_libraries(reaper-harw-context-tests PRIVATE reaper_harw)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    foreach(target reaper_harw reaper-harw-tests reaper-harw-value-tests reaper-harw-context-tests)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endforeach()

    if(HARW_SANITIZERS)
        foreach(target reaper_harw reaper-harw reaper-harw-tests reaper-harw-value-tests)
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endforeach()
    endif()
endif()

enable_testing()
add_test(NAME native-harw-stream COMMAND reaper-harw-tests)
add_test(NAME native-harw-values COMMAND reaper-harw-value-tests)
add_test(NAME native-harw-context COMMAND reaper-harw-context-tests)
add_test(NAME native-harw-example
    COMMAND reaper-harw verify "${REAPER_EXAMPLES}/cpu_telemetry.harw")
add_test(NAME native-harw-example-values
    COMMAND reaper-harw verify-values "${REAPER_EXAMPLES}/cpu_telemetry.harw")
add_test(NAME native-harw-typed-value-example
    COMMAND reaper-harw value-check "${REAPER_EXAMPLES}/typed_values.harw")
add_test(NAME native-harw-json-migration
    COMMAND "${CMAKE_COMMAND}"
        -DREAPER_HARW=$<TARGET_FILE:reaper-harw>
        -DHARW_SOURCE=${REAPER_EXAMPLES}/sample.jsonl
        -DHARW_JSON_SOURCE=${REAPER_EXAMPLES}/sample.json
        -DHARW_WORK_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/harw-jsonl-test
        -P "${REAPER_TESTS}/harw_jsonl_roundtrip.cmake")
