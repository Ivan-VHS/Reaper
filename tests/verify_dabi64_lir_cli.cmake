if(NOT DEFINED REAPER_COMPILER OR NOT DEFINED REAPER_SOURCE)
    message(FATAL_ERROR "REAPER_COMPILER and REAPER_SOURCE are required")
endif()

execute_process(
    COMMAND "${REAPER_COMPILER}" --run-dabi64-program "${REAPER_SOURCE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE error
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "native DABI64 LIR execution failed (${result}): ${error}")
endif()

string(REPLACE "\r\n" "\n" actual "${actual}")
set(expected "28\ntrue\nred\nblue\n3\né\ntext=3\nOK\n")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR
        "native DABI64 LIR output mismatch\nExpected:\n${expected}\nActual:\n${actual}\nStderr:\n${error}")
endif()
