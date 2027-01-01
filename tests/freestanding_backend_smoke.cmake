if(NOT DEFINED REAPER_C OR NOT DEFINED SOURCE OR NOT DEFINED CC OR
   NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "REAPER_C, SOURCE, CC and WORK_DIR are required")
endif()

file(MAKE_DIRECTORY "${WORK_DIR}")
set(assembly_path "${WORK_DIR}/freestanding-stage0.S")
set(object_path "${WORK_DIR}/freestanding-stage0.o")

execute_process(
    COMMAND "${REAPER_C}" --emit-asm
            --target reaper-freestanding-x86_64-v1
            "${SOURCE}" -o "${assembly_path}"
    RESULT_VARIABLE compiler_result
    OUTPUT_VARIABLE compiler_stdout
    ERROR_VARIABLE compiler_stderr
)
if(NOT compiler_result EQUAL 0)
    message(FATAL_ERROR "Reaper freestanding codegen failed: ${compiler_stdout}${compiler_stderr}")
endif()
if(NOT EXISTS "${assembly_path}")
    message(FATAL_ERROR "Reaper freestanding codegen did not produce assembly")
endif()

file(READ "${assembly_path}" assembly)
foreach(required IN ITEMS
        "reaper_kernel_stage0"
        "dak_program"
        ".note.dak.abi"
        "call dak_program"
        "call dak_fn_1"
        ".size reaper_kernel_stage0")
    if(NOT assembly MATCHES "${required}")
        message(FATAL_ERROR "Freestanding assembly is missing required token: ${required}")
    endif()
endforeach()
foreach(forbidden IN ITEMS "printf" "malloc" "memcpy" "pthread" "dlopen")
    if(assembly MATCHES "${forbidden}")
        message(FATAL_ERROR "Freestanding assembly contains hosted dependency: ${forbidden}")
    endif()
endforeach()

execute_process(
    COMMAND "${CC}" -c -m64 -mno-red-zone -ffreestanding
            -fno-stack-protector -fno-pic -fno-pie
            "${assembly_path}" -o "${object_path}"
    RESULT_VARIABLE assembler_result
    OUTPUT_VARIABLE assembler_stdout
    ERROR_VARIABLE assembler_stderr
)
if(NOT assembler_result EQUAL 0)
    message(FATAL_ERROR "Could not assemble freestanding Reaper object: ${assembler_stdout}${assembler_stderr}")
endif()

if(DEFINED NM AND NOT NM STREQUAL "")
    execute_process(
        COMMAND "${NM}" -u "${object_path}"
        RESULT_VARIABLE nm_result
        OUTPUT_VARIABLE undefined_symbols
        ERROR_VARIABLE nm_stderr
    )
    if(NOT nm_result EQUAL 0)
        message(FATAL_ERROR "Could not inspect freestanding undefined symbols: ${nm_stderr}")
    endif()
    if(NOT undefined_symbols STREQUAL "")
        message(FATAL_ERROR "Freestanding Reaper object has unresolved imports: ${undefined_symbols}")
    endif()
    execute_process(
        COMMAND "${NM}" -g --defined-only "${object_path}"
        RESULT_VARIABLE defined_result
        OUTPUT_VARIABLE defined_symbols
        ERROR_VARIABLE defined_stderr
    )
    if(NOT defined_result EQUAL 0)
        message(FATAL_ERROR "Could not inspect freestanding definitions: ${defined_stderr}")
    endif()
    foreach(required IN ITEMS "reaper_kernel_stage0" "dak_program")
        if(NOT defined_symbols MATCHES "${required}")
            message(FATAL_ERROR "Freestanding object is missing required definition ${required}: ${defined_symbols}")
        endif()
    endforeach()
endif()

message(STATUS "Reaper freestanding x86-64 object smoke test passed")
