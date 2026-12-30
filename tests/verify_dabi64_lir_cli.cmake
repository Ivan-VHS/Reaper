if(NOT DEFINED REAPER_COMPILER OR NOT DEFINED REAPER_SOURCE)
    message(FATAL_ERROR "REAPER_COMPILER and REAPER_SOURCE are required")
endif()

execute_process(
    COMMAND "${REAPER_COMPILER}" --run-dabi64-program "${REAPER_SOURCE}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE error
)
if(DEFINED REAPER_EXPECT_FAILURE AND REAPER_EXPECT_FAILURE)
    if(result EQUAL 0)
        message(FATAL_ERROR "unsupported source unexpectedly executed successfully")
    endif()
    if(error STREQUAL "")
        message(FATAL_ERROR "unsupported source did not produce a diagnostic")
    endif()
    if(NOT actual STREQUAL "")
        message(FATAL_ERROR "unsupported source produced output before failing: ${actual}")
    endif()
    return()
endif()

if(NOT result EQUAL 0)
    message(FATAL_ERROR "native DABI64 LIR execution failed (${result}): ${error}")
endif()

string(REPLACE "\r\n" "\n" actual "${actual}")
set(expected "28\ntrue\n[4, 6, 8, 10]\n4\n28\n0\n5\n5\n5\n5\n[true, nothing, x]\nred\nblue\n3\né\ntext=3\nOK\n")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR
        "native DABI64 LIR output mismatch\nExpected:\n${expected}\nActual:\n${actual}\nStderr:\n${error}")
endif()
