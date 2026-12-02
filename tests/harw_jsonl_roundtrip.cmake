if(NOT DEFINED REAPER_HARW OR NOT DEFINED HARW_SOURCE OR
   NOT DEFINED HARW_JSON_SOURCE OR NOT DEFINED HARW_WORK_DIRECTORY)
    message(FATAL_ERROR "HARW JSON/JSONL round-trip test arguments are required")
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

set(HARW_DOC_FILE "\${HARW_WORK_DIRECTORY}/single-document.harw")
set(JSON_FILE "\${HARW_WORK_DIRECTORY}/single-document.exported.json")
execute_process(
    COMMAND "\${REAPER_HARW}" import-json "\${HARW_JSON_SOURCE}" "\${HARW_DOC_FILE}"
    RESULT_VARIABLE DOC_IMPORT_RESULT
    ERROR_VARIABLE DOC_IMPORT_ERROR
)
if(NOT DOC_IMPORT_RESULT EQUAL 0)
    message(FATAL_ERROR "HARW JSON import failed: \${DOC_IMPORT_ERROR}")
endif()

execute_process(
    COMMAND "\${REAPER_HARW}" export-json "\${HARW_DOC_FILE}" "\${JSON_FILE}"
    RESULT_VARIABLE DOC_EXPORT_RESULT
    ERROR_VARIABLE DOC_EXPORT_ERROR
)
if(NOT DOC_EXPORT_RESULT EQUAL 0)
    message(FATAL_ERROR "HARW JSON export failed: \${DOC_EXPORT_ERROR}")
endif()

execute_process(
    COMMAND "\${CMAKE_COMMAND}" -E compare_files "\${HARW_JSON_SOURCE}" "\${JSON_FILE}"
    RESULT_VARIABLE DOC_COMPARE_RESULT
)
if(NOT DOC_COMPARE_RESULT EQUAL 0)
    message(FATAL_ERROR "JSON -> HARW -> JSON changed the canonical fixture")
endif()

set(INVALID_JSON "\${HARW_WORK_DIRECTORY}/invalid.json")
set(PROTECTED_OUTPUT "\${HARW_WORK_DIRECTORY}/protected.harw")
file(WRITE "\${INVALID_JSON}" "{bare:1}\n")
file(WRITE "\${PROTECTED_OUTPUT}" "preserve-existing-output")
execute_process(
    COMMAND "\${REAPER_HARW}" import-json "\${INVALID_JSON}" "\${PROTECTED_OUTPUT}"
    RESULT_VARIABLE INVALID_IMPORT_RESULT
    OUTPUT_QUIET
    ERROR_QUIET
)
if(INVALID_IMPORT_RESULT EQUAL 0)
    message(FATAL_ERROR "Strict JSON importer accepted HARW bare-key syntax")
endif()
file(READ "\${PROTECTED_OUTPUT}" PROTECTED_CONTENT)
if(NOT PROTECTED_CONTENT STREQUAL "preserve-existing-output")
    message(FATAL_ERROR "Failed JSON import replaced an existing output file")
endif()

message(STATUS "HARW JSON and JSONL import/export round trips passed")
