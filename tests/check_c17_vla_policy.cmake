if(NOT DEFINED REAPER_C_COMPILER OR NOT DEFINED REAPER_VLA_POLICY_SOURCE OR NOT DEFINED REAPER_VLA_POLICY_OBJECT)
    message(FATAL_ERROR "C17 VLA policy check is missing a required compiler or path argument")
endif()

if(NOT EXISTS "${REAPER_VLA_POLICY_SOURCE}")
    message(FATAL_ERROR "C17 VLA policy fixture does not exist: ${REAPER_VLA_POLICY_SOURCE}")
endif()

execute_process(
    COMMAND
        "${REAPER_C_COMPILER}"
        -std=c17
        -Wvla
        -Werror=vla
        -c "${REAPER_VLA_POLICY_SOURCE}"
        -o "${REAPER_VLA_POLICY_OBJECT}"
    RESULT_VARIABLE compiler_result
    OUTPUT_VARIABLE compiler_stdout
    ERROR_VARIABLE compiler_stderr
)

if(compiler_result STREQUAL "0")
    message(FATAL_ERROR "The C17 compiler accepted a variable-length automatic array")
endif()

set(compiler_diagnostics "${compiler_stdout}\n${compiler_stderr}")
if(NOT compiler_diagnostics MATCHES "variable length arrays?|[-]Wvla")
    message(FATAL_ERROR
        "The C17 policy probe failed for an unexpected reason:\n${compiler_diagnostics}")
endif()

message(STATUS "C17 policy correctly rejected a variable-length automatic array")
