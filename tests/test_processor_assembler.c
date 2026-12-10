#include "reaper/processor_backends.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const ReaperRv32Instruction instructions[2] = {
        {REAPER_RV32_ADDI, 5u, 0u, 0u, 42, 0u},
        {REAPER_RV32_ADD, 6u, 5u, 5u, 0, 0u}
    };
    const ReaperRv32Label labels[1] = {{10u, 0u, 1u}};
    ReaperRv32Object object;
    assert(reaper_rv32_assemble(instructions, 2u, labels, 1u, &object) == REAPER_BACKEND_OK);
    assert(object.magic == REAPER_RV32_OBJECT_MAGIC);
    assert(object.abi_major == REAPER_PROCESSOR_BACKEND_ABI_MAJOR);
    assert(object.target_id == REAPER_RV32_TARGET_RV32I);
    assert(object.abi_id == REAPER_RV32_ABI_ILP32);
    assert(object.word_count == 2u);
    assert(object.words[0] == UINT32_C(0x02A00293));
    assert(object.words[1] == UINT32_C(0x00528333));
    assert(object.symbol_count == 1u && object.symbols[0].value_offset == 0u);
    {
        ReaperRv32Instruction invalid = {REAPER_RV32_ADDI, 32u, 0u, 0u, 1, 0u};
        assert(reaper_rv32_assemble(&invalid, 1u, NULL, 0u, &object) ==
               REAPER_BACKEND_INVALID_ARGUMENT);
    }
    {
        ReaperRv32Instruction invalid = {REAPER_RV32_ADDI, 1u, 0u, 0u, 4096, 0u};
        assert(reaper_rv32_assemble(&invalid, 1u, NULL, 0u, &object) ==
               REAPER_BACKEND_RELOCATION_RANGE);
    }
    {
        const ReaperRv32Instruction lui = {
            REAPER_RV32_LUI, 1u, 0u, 0u, 1048575, 0u
        };
        assert(reaper_rv32_assemble(&lui, 1u, NULL, 0u, &object) == REAPER_BACKEND_OK);
        assert(object.words[0] == UINT32_C(0xFFFFF0B7));
    }
    {
        const ReaperRv32Instruction branch = {
            REAPER_RV32_BEQ, 0u, 1u, 2u, 8, 0u
        };
        assert(reaper_rv32_assemble(&branch, 1u, NULL, 0u, &object) == REAPER_BACKEND_OK);
        assert((object.words[0] & UINT32_C(0x7F)) == UINT32_C(0x63));
    }
    {
        const ReaperRv32Instruction extra[] = {
            {REAPER_RV32_SLTIU, 1u, 2u, 0u, 7, 0u},
            {REAPER_RV32_SLLI, 3u, 4u, 0u, 5, 0u},
            {REAPER_RV32_SRLI, 3u, 4u, 0u, 5, 0u},
            {REAPER_RV32_SRAI, 3u, 4u, 0u, 5, 0u},
            {REAPER_RV32_SLTU, 6u, 5u, 4u, 0, 0u},
            {REAPER_RV32_SLL, 6u, 5u, 4u, 0, 0u},
            {REAPER_RV32_SRL, 6u, 5u, 4u, 0, 0u},
            {REAPER_RV32_SRA, 6u, 5u, 4u, 0, 0u},
            {REAPER_RV32_LB, 1u, 2u, 0u, 1, 0u},
            {REAPER_RV32_LH, 1u, 2u, 0u, 1, 0u},
            {REAPER_RV32_LBU, 1u, 2u, 0u, 1, 0u},
            {REAPER_RV32_LHU, 1u, 2u, 0u, 1, 0u},
            {REAPER_RV32_SB, 0u, 2u, 3u, 4, 0u},
            {REAPER_RV32_SH, 0u, 2u, 3u, 4, 0u},
            {REAPER_RV32_BLT, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_BGE, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_BLTU, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_BGEU, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_FENCE, 0u, 0u, 0u, 0x33, 0u},
            {REAPER_RV32_ECALL, 0u, 0u, 0u, 0, 0u},
            {REAPER_RV32_EBREAK, 0u, 0u, 0u, 0, 0u},
            {REAPER_RV32_FENCE_I, 0u, 0u, 0u, 0, 0u}
        };
        const uint32_t expected[] = {
            UINT32_C(0x00713093), UINT32_C(0x00521193), UINT32_C(0x00525193),
            UINT32_C(0x40525193), UINT32_C(0x0042B333), UINT32_C(0x00429333),
            UINT32_C(0x0042D333), UINT32_C(0x4042D333), UINT32_C(0x00110083),
            UINT32_C(0x00111083), UINT32_C(0x00114083), UINT32_C(0x00115083),
            UINT32_C(0x00310223), UINT32_C(0x00311223), UINT32_C(0x0020C463),
            UINT32_C(0x0020D463), UINT32_C(0x0020E463), UINT32_C(0x0020F463),
            UINT32_C(0x0330000F), UINT32_C(0x00000073), UINT32_C(0x00100073),
            UINT32_C(0x0000100F)
        };
        size_t index;
        assert(reaper_rv32_assemble(extra, sizeof(extra) / sizeof(extra[0]),
                                    NULL, 0u, &object) == REAPER_BACKEND_OK);
        assert(object.word_count == sizeof(expected) / sizeof(expected[0]));
        for (index = 0u; index < object.word_count; ++index)
            assert(object.words[index] == expected[index]);
    }
    {
        const ReaperRv32Instruction invalid_shift = {
            REAPER_RV32_SLLI, 1u, 2u, 0u, 32, 0u
        };
        assert(reaper_rv32_assemble(&invalid_shift, 1u, NULL, 0u, &object) ==
               REAPER_BACKEND_RELOCATION_RANGE);
    }
    {
        const ReaperRv32Instruction invalid_fence = {
            REAPER_RV32_FENCE, 1u, 0u, 0u, 0, 0u
        };
        assert(reaper_rv32_assemble(&invalid_fence, 1u, NULL, 0u, &object) ==
               REAPER_BACKEND_INVALID_ARGUMENT);
    }
    {
        static const char source[] =
            ".text\n"
            ".globl _start\n"
            "_start:\n"
            "    li a0, 42\n"
            "    li a7, 93\n"
            "    ecall\n"
            "loop:\n"
            "    addi t0, t0, 1\n"
            "    bne t0, a0, loop\n"
            "    ret\n";
        ReaperRv32AssemblerDiagnostic diagnostic;
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, &diagnostic) == REAPER_BACKEND_OK);
        assert(diagnostic.status == REAPER_BACKEND_OK);
        assert(object.word_count == 6u);
        assert(object.symbol_count == 2u);
        assert(object.relocation_count == 1u);
        assert(object.words[0] == UINT32_C(0x02A00513));
        assert(object.words[1] == UINT32_C(0x05D00893));
        assert(object.words[2] == UINT32_C(0x00000073));
        assert(object.words[3] == UINT32_C(0x00128293));
        assert(object.words[4] == UINT32_C(0x00A29063));
        assert(object.words[5] == UINT32_C(0x00008067));
    }
    {
        static const char source[] = "li t0, 0x12345678\n";
        ReaperRv32AssemblerDiagnostic diagnostic;
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, &diagnostic) == REAPER_BACKEND_OK);
        assert(object.word_count == 2u);
    }
    {
        static const char source[] = "bne x1, x2, missing_label\n";
        ReaperRv32AssemblerDiagnostic diagnostic;
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, &diagnostic) ==
               REAPER_BACKEND_UNRESOLVED_SYMBOL);
        assert(strcmp(diagnostic.code, "RASM-E018") == 0);
    }
    {
        static const char source[] = "duplicate:\naddi x0, x0, 0\nduplicate:\n";
        ReaperRv32AssemblerDiagnostic diagnostic;
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, &diagnostic) ==
               REAPER_BACKEND_DUPLICATE_SYMBOL);
    }
    {
        static const char source[] = ".data\n";
        ReaperRv32AssemblerDiagnostic diagnostic;
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, &diagnostic) ==
               REAPER_BACKEND_SYNTAX_ERROR);
    }
    {
        static const char source[] = ".data\n";
        assert(reaper_rv32_assemble_source(source, sizeof(source) - 1u,
                                           &object, NULL) ==
               REAPER_BACKEND_SYNTAX_ERROR);
    }
    puts("RV32I assembler backend tests passed");
    return 0;
}
