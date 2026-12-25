#include "reaper/processor_backends.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const ReaperRv32Instruction instructions[4] = {
        {REAPER_RV32_ADDI, 1u, 0u, 0u, 16, 0u},
        {REAPER_RV32_ADDI, 2u, 0u, 0u, 123, 0u},
        {REAPER_RV32_SW, 0u, 1u, 2u, 0, 0u},
        {REAPER_RV32_LW, 3u, 1u, 0u, 0, 0u}
    };
    const ReaperRv32Label labels[1] = {{1u, 0u, 1u}};
    ReaperRv32Object object;
    ReaperRv32LinkedImage image;
    ReaperRv32ExecutionReport report;
    assert(reaper_rv32_assemble(instructions, 4u, labels, 1u, &object) ==
           REAPER_BACKEND_OK);
    assert(reaper_rv32_link(&object, 1u, 1u, 0x1000u, &image) == REAPER_BACKEND_OK);
    assert(reaper_rv32_emulate(&image, NULL, 100u, &report) == REAPER_BACKEND_OK);
    assert(report.halted == 1u);
    assert(report.steps == 4u);
    assert(report.registers[3] == 123u);
    assert(report.trace_count == 4u);
    assert(report.memory[16] == 123u);
    assert(report.memory[17] == 0u);
    assert(reaper_rv32_emulate(&image, NULL, 2u, &report) == REAPER_BACKEND_STEP_LIMIT);
    assert(report.steps == 2u);
    {
        const ReaperRv32Instruction memory_ops[] = {
            {REAPER_RV32_ADDI, 1u, 0u, 0u, 16, 0u},
            {REAPER_RV32_LB, 2u, 1u, 0u, 0, 0u},
            {REAPER_RV32_LBU, 3u, 1u, 0u, 1, 0u},
            {REAPER_RV32_LH, 4u, 1u, 0u, 2, 0u},
            {REAPER_RV32_LHU, 5u, 1u, 0u, 2, 0u},
            {REAPER_RV32_ADDI, 6u, 0u, 0u, 1, 0u},
            {REAPER_RV32_SLLI, 7u, 6u, 0u, 4, 0u},
            {REAPER_RV32_SRLI, 8u, 7u, 0u, 2, 0u},
            {REAPER_RV32_SRAI, 9u, 2u, 0u, 1, 0u},
            {REAPER_RV32_SLTIU, 10u, 3u, 0u, 256, 0u},
            {REAPER_RV32_SLTU, 11u, 3u, 5u, 0, 0u},
            {REAPER_RV32_FENCE, 0u, 0u, 0u, 0x33, 0u},
            {REAPER_RV32_FENCE_I, 0u, 0u, 0u, 0, 0u},
            {REAPER_RV32_EBREAK, 0u, 0u, 0u, 0, 0u}
        };
        const ReaperRv32Label entry[] = {{2u, 0u, 1u}};
        ReaperRv32MachineState initial;
        memset(&initial, 0, sizeof(initial));
        initial.memory_size = REAPER_RV32_DATA_MEMORY_BYTES;
        initial.memory[16] = 0x80u;
        initial.memory[17] = 0xFFu;
        initial.memory[18] = 0x00u;
        initial.memory[19] = 0x80u;
        assert(reaper_rv32_assemble(memory_ops,
            sizeof(memory_ops) / sizeof(memory_ops[0]), entry, 1u, &object) ==
            REAPER_BACKEND_OK);
        assert(reaper_rv32_link(&object, 1u, 2u, 0x2000u, &image) == REAPER_BACKEND_OK);
        assert(reaper_rv32_emulate(&image, &initial, 100u, &report) == REAPER_BACKEND_OK);
        assert(report.halted == 1u);
        assert(report.steps == sizeof(memory_ops) / sizeof(memory_ops[0]));
        assert(report.registers[2] == UINT32_C(0xFFFFFF80));
        assert(report.registers[3] == UINT32_C(0x000000FF));
        assert(report.registers[4] == UINT32_C(0xFFFF8000));
        assert(report.registers[5] == UINT32_C(0x00008000));
        assert(report.registers[7] == 16u);
        assert(report.registers[8] == 4u);
        assert(report.registers[9] == UINT32_C(0xFFFFFFC0));
        assert(report.registers[10] == 1u);
        assert(report.registers[11] == 1u);
    }
    {
        const ReaperRv32Instruction store_ops[] = {
            {REAPER_RV32_ADDI, 1u, 0u, 0u, 32, 0u},
            {REAPER_RV32_ADDI, 2u, 0u, 0u, 511, 0u},
            {REAPER_RV32_SB, 0u, 1u, 2u, 0, 0u},
            {REAPER_RV32_SH, 0u, 1u, 2u, 2, 0u},
            {REAPER_RV32_EBREAK, 0u, 0u, 0u, 0, 0u}
        };
        const ReaperRv32Label entry[] = {{3u, 0u, 1u}};
        assert(reaper_rv32_assemble(store_ops,
            sizeof(store_ops) / sizeof(store_ops[0]), entry, 1u, &object) ==
            REAPER_BACKEND_OK);
        assert(reaper_rv32_link(&object, 1u, 3u, 0x3000u, &image) == REAPER_BACKEND_OK);
        assert(reaper_rv32_emulate(&image, NULL, 100u, &report) == REAPER_BACKEND_OK);
        assert(report.memory[32] == 0xFFu);
        assert(report.memory[34] == 0xFFu);
        assert(report.memory[35] == 0x01u);
        assert(report.halted == 1u);
    }
    {
        const ReaperRv32Instruction branch_ops[] = {
            {REAPER_RV32_ADDI, 1u, 0u, 0u, -1, 0u},
            {REAPER_RV32_ADDI, 2u, 0u, 0u, 1, 0u},
            {REAPER_RV32_BLT, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_ADDI, 3u, 0u, 0u, 99, 0u},
            {REAPER_RV32_BGE, 0u, 2u, 1u, 8, 0u},
            {REAPER_RV32_ADDI, 4u, 0u, 0u, 88, 0u},
            {REAPER_RV32_BLTU, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_ADDI, 5u, 0u, 0u, 7, 0u},
            {REAPER_RV32_BGEU, 0u, 1u, 2u, 8, 0u},
            {REAPER_RV32_EBREAK, 0u, 0u, 0u, 0, 0u}
        };
        const ReaperRv32Label entry[] = {{4u, 0u, 1u}};
        assert(reaper_rv32_assemble(branch_ops,
            sizeof(branch_ops) / sizeof(branch_ops[0]), entry, 1u, &object) ==
            REAPER_BACKEND_OK);
        assert(reaper_rv32_link(&object, 1u, 4u, 0x4000u, &image) == REAPER_BACKEND_OK);
        assert(reaper_rv32_emulate(&image, NULL, 100u, &report) == REAPER_BACKEND_OK);
        assert(report.registers[3] == 0u);
        assert(report.registers[4] == 0u);
        assert(report.registers[5] == 7u);
        assert(report.halted == 1u);
    }
    puts("RV32I bounded emulator backend tests passed");
    return 0;
}
