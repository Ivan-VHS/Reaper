# Native replacement for scripts/bootstrap_check.py.
# Uses CMake's process runner and can execute in a build with Python absent.
if(NOT DEFINED REAPER_COMPILER OR NOT EXISTS "${REAPER_COMPILER}")
  message(FATAL_ERROR "REAPER_COMPILER must name an existing native compiler executable")
endif()
if(NOT DEFINED REAPER_SOURCE OR NOT EXISTS "${REAPER_SOURCE}")
  message(FATAL_ERROR "REAPER_SOURCE must name an existing Reaper source fixture")
endif()

execute_process(
  COMMAND "${REAPER_COMPILER}" --version
  RESULT_VARIABLE version_rc_1
  OUTPUT_VARIABLE version_1
  ERROR_VARIABLE version_err_1
)
execute_process(
  COMMAND "${REAPER_COMPILER}" --version
  RESULT_VARIABLE version_rc_2
  OUTPUT_VARIABLE version_2
  ERROR_VARIABLE version_err_2
)
if(NOT version_rc_1 EQUAL 0 OR NOT version_rc_2 EQUAL 0)
  message(FATAL_ERROR "native compiler --version failed: ${version_err_1}${version_err_2}")
endif()
if(NOT version_1 STREQUAL version_2)
  message(FATAL_ERROR "native compiler version output is not deterministic")
endif()

execute_process(
  COMMAND "${REAPER_COMPILER}" --tokens "${REAPER_SOURCE}"
  RESULT_VARIABLE tokens_rc_1
  OUTPUT_VARIABLE tokens_1
  ERROR_VARIABLE tokens_err_1
)
execute_process(
  COMMAND "${REAPER_COMPILER}" --tokens "${REAPER_SOURCE}"
  RESULT_VARIABLE tokens_rc_2
  OUTPUT_VARIABLE tokens_2
  ERROR_VARIABLE tokens_err_2
)
if(NOT tokens_rc_1 EQUAL 0 OR NOT tokens_rc_2 EQUAL 0)
  message(FATAL_ERROR "native compiler tokenization failed: ${tokens_err_1}${tokens_err_2}")
endif()
if(NOT tokens_1 STREQUAL tokens_2)
  message(FATAL_ERROR "native compiler token output is not deterministic")
endif()
message(STATUS "Native compiler version and token output are deterministic")
