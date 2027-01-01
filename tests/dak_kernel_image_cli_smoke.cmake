if(NOT DEFINED ARTIFACT_TEST OR NOT DEFINED CLI OR
   NOT DEFINED OSABI_MARKER OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "ARTIFACT_TEST, CLI, OSABI_MARKER and WORK_DIR are required")
endif()

file(MAKE_DIRECTORY "${WORK_DIR}")
set(object_path "${WORK_DIR}/dak-cli-fixture.o")
set(image_path "${WORK_DIR}/dak-cli-kernel.elf")
file(REMOVE "${object_path}" "${image_path}" "${image_path}.tmp")

execute_process(
    COMMAND "${ARTIFACT_TEST}" --write-cli-fixture "${object_path}"
    RESULT_VARIABLE fixture_result
    OUTPUT_VARIABLE fixture_stdout
    ERROR_VARIABLE fixture_stderr
)
if(NOT fixture_result EQUAL 0)
    message(FATAL_ERROR "Could not create DAK ET_REL fixture: ${fixture_stdout}${fixture_stderr}")
endif()

execute_process(
    COMMAND "${OSABI_MARKER}" "${object_path}"
    RESULT_VARIABLE object_mark_result
    OUTPUT_VARIABLE object_mark_stdout
    ERROR_VARIABLE object_mark_stderr
)
if(NOT object_mark_result EQUAL 0)
    message(FATAL_ERROR "DAK ET_REL OSABI validation failed: ${object_mark_stdout}${object_mark_stderr}")
endif()
if(NOT object_mark_stdout MATCHES "EI_OSABI=0xd5")
    message(FATAL_ERROR "DAK ET_REL OSABI marker did not confirm 0xd5: ${object_mark_stdout}")
endif()

execute_process(
    COMMAND "${CLI}" build --entry _start --base 0x400000
            --page-size 4096 --output "${image_path}" "${object_path}"
    RESULT_VARIABLE build_result
    OUTPUT_VARIABLE build_stdout
    ERROR_VARIABLE build_stderr
)
if(NOT build_result EQUAL 0)
    message(FATAL_ERROR "DAK image CLI build failed: ${build_stdout}${build_stderr}")
endif()
if(NOT EXISTS "${image_path}")
    message(FATAL_ERROR "DAK image CLI did not publish the requested output")
endif()
if(EXISTS "${image_path}.tmp")
    message(FATAL_ERROR "DAK image CLI left a temporary output behind")
endif()

execute_process(
    COMMAND "${CLI}" verify "${image_path}"
    RESULT_VARIABLE verify_result
    OUTPUT_VARIABLE verify_stdout
    ERROR_VARIABLE verify_stderr
)
if(NOT verify_result EQUAL 0)
    message(FATAL_ERROR "DAK image CLI verify failed: ${verify_stdout}${verify_stderr}")
endif()
if(NOT verify_stdout MATCHES "DAK ELF64 ET_EXEC verified")
    message(FATAL_ERROR "DAK image CLI verify output did not contain the success contract: ${verify_stdout}")
endif()

execute_process(
    COMMAND "${OSABI_MARKER}" "${image_path}"
    RESULT_VARIABLE image_mark_result
    OUTPUT_VARIABLE image_mark_stdout
    ERROR_VARIABLE image_mark_stderr
)
if(NOT image_mark_result EQUAL 0)
    message(FATAL_ERROR "DAK ET_EXEC OSABI/PT_NOTE validation failed: ${image_mark_stdout}${image_mark_stderr}")
endif()
if(NOT image_mark_stdout MATCHES "EI_OSABI=0xd5")
    message(FATAL_ERROR "DAK ET_EXEC OSABI marker did not confirm 0xd5: ${image_mark_stdout}")
endif()

message(STATUS "DAK CLI and OSABI round-trip passed")
