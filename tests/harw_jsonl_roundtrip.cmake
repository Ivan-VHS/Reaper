if(NOT DEFINED REAPER_HARW OR NOT DEFINED HARW_SOURCE OR
   NOT DEFINED HARW_WORK_DIRECTORY)
    message(FATAL_ERROR "HARW JSONL round-trip test arguments are required")
endif()

file(MAKE_DIRECTORY "\${HARW_WORK_DIRECTORY}")
set(HARW_FILE "\${HARW_WORK_DIRECTORY}/sample.harw")
set(JSONL_FILE "\${HARW_WORK_DIRECTORY}/sample.exported.jsonl")

execute_process(
    COMMAND "\${REAPER_HARW}" import-jsonl "\${HARW_SOURCE}" "\${HARW_FILE}"
    RESULT_VARIABLE IMPORT_RESULT
    OUTPUT_VARIABLE IMPORT_OUTPUT
    ERROR_VARIABLE IMPORT_ERROR
)
if(NOT IMPORT_RESULT EQUAL 0)
    message(FATAL_ERROR "HARW JSONL import failed: \${IMPORT_ERROR}")
endif()

execute_process(
    COMMAND "\${REAPER_HARW}" verify-values "\${HARW_FILE}"
    RESULT_VARIABLE VERIFY_RESULT
    OUTPUT_VARIABLE VERIFY_OUTPUT
    ERROR_VARIABLE VERIFY_ERROR
)
if(NOT VERIFY_RESULT EQUAL 0)
    message(FATAL_ERROR "Imported HARW stream failed verification: \${VERIFY_ERROR}")
endif()

execute_process(
    COMMAND "\${REAPER_HARW}" export-jsonl "\${HARW_FILE}" "\${JSONL_FILE}"
    RESULT_VARIABLE EXPORT_RESULT
    OUTPUT_VARIABLE EXPORT_OUTPUT
    ERROR_VARIABLE EXPORT_ERROR
)
if(NOT EXPORT_RESULT EQUAL 0)
    message(FATAL_ERROR "HARW JSONL export failed: \${EXPORT_ERROR}")
endif()

execute_process(
    COMMAND "\${CMAKE_COMMAND}" -E compare_files "\${HARW_SOURCE}" "\${JSONL_FILE}"
    RESULT_VARIABLE COMPARE_RESULT
)
if(NOT COMPARE_RESULT EQUAL 0)
    message(FATAL_ERROR "JSONL -> HARW -> JSONL changed the canonical fixture")
endif()
message(STATUS "HARW JSONL import, frame verification and lossless export passed")
