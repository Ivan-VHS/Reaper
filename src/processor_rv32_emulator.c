#include "reaper/processor_backends.h"
#include "processor_backend_internal.h"

static int64_t signed_word(uint32_t value) {
    return (value & UINT32_C(0x80000000)) != 0u
        ? (int64_t)value - INT64_C(4294967296)
        : (int64_t)value;
}

static uint32_t add_signed(uint32_t value, int32_t immediate) {
    return (uint32_t)((int64_t)value + (int64_t)immediate);
}

static void write_register(ReaperRv32ExecutionReport *report,
                           uint32_t index, uint32_t value) {
    if (index != 0u && index < 32u) report->registers[index] = value;
}

static int read_memory(const uint8_t *memory, uint32_t length,
                        uint32_t address, uint32_t width, uint32_t *value) {
    uint32_t index;
    uint32_t result = 0u;
    if (memory == NULL || value == NULL || width == 0u || width > 4u ||
        address > length || width > length - address)
        return 0;
    for (index = 0u; index < width; ++index)
        result |= (uint32_t)memory[address + index] << (index * 8u);
    *value = result;
    return 1;
}

static int write_memory(uint8_t *memory, uint32_t length,
                        uint32_t address, uint32_t width, uint32_t value) {
    uint32_t index;
    if (memory == NULL || width == 0u || width > 4u ||
        address > length || width > length - address)
        return 0;
    for (index = 0u; index < width; ++index)
        memory[address + index] = (uint8_t)(value >> (index * 8u));
    return 1;
}

static int read_word(const uint8_t *memory, uint32_t length,
                     uint32_t address, uint32_t *value) {
    return (address & 3u) == 0u &&
           read_memory(memory, length, address, 4u, value);
}

static int write_word(uint8_t *memory, uint32_t length,
                      uint32_t address, uint32_t value) {
    return (address & 3u) == 0u &&
           write_memory(memory, length, address, 4u, value);
}

ReaperProcessorBackendStatus reaper_rv32_emulate(
    const ReaperRv32LinkedImage *image,
    const ReaperRv32MachineState *initial_state,
    uint64_t max_steps,
    ReaperRv32ExecutionReport *report
) {
    uint64_t code_end;
    if (image == NULL || report == NULL || image->magic != REAPER_RV32_IMAGE_MAGIC ||
        image->abi_major != REAPER_PROCESSOR_BACKEND_ABI_MAJOR ||
        image->target_id != REAPER_RV32_TARGET_RV32I ||
        image->abi_id != REAPER_RV32_ABI_ILP32 || image->byte_count == 0u ||
        image->byte_count > REAPER_RV32_MAX_IMAGE_BYTES ||
        max_steps == 0u || max_steps > REAPER_RV32_MAX_STEPS)
        return REAPER_BACKEND_INVALID_ARGUMENT;
    if ((uint64_t)image->base_address + image->byte_count > UINT32_MAX)
        return REAPER_BACKEND_INVALID_ARGUMENT;
    code_end = (uint64_t)image->base_address + image->byte_count;
    memset(report, 0, sizeof(*report));
    if (initial_state != NULL) {
        if (initial_state->memory_size > REAPER_RV32_DATA_MEMORY_BYTES)
            return REAPER_BACKEND_INVALID_ARGUMENT;
        memcpy(report->registers, initial_state->registers, sizeof(report->registers));
        memcpy(report->memory, initial_state->memory, sizeof(report->memory));
        report->memory_size = initial_state->memory_size == 0u
            ? REAPER_RV32_DATA_MEMORY_BYTES : initial_state->memory_size;
        report->pc = initial_state->pc == 0u ? image->entry_address : initial_state->pc;
    } else {
        report->memory_size = REAPER_RV32_DATA_MEMORY_BYTES;
        report->pc = image->entry_address;
    }
    report->registers[0] = 0u;

    while (report->steps < max_steps) {
        uint32_t offset, word, opcode, rd, funct3, rs1, rs2, funct7;
        uint32_t next_pc, value = 0u;
        int32_t immediate = 0;
        uint32_t address;
        int halt_after_instruction = 0;
        if ((uint64_t)report->pc == code_end) {
            report->halted = 1u;
            return REAPER_BACKEND_OK;
        }
        if (report->pc < image->base_address || (uint64_t)report->pc > code_end - UINT64_C(4) ||
            ((report->pc - image->base_address) & 3u) != 0u)
            return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
        offset = report->pc - image->base_address;
        if (!read_word(image->bytes, image->byte_count, offset, &word))
            return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
        opcode = word & UINT32_C(0x7F);
        rd = (word >> 7u) & 31u;
        funct3 = (word >> 12u) & 7u;
        rs1 = (word >> 15u) & 31u;
        rs2 = (word >> 20u) & 31u;
        funct7 = word >> 25u;
        next_pc = report->pc + 4u;

        switch (opcode) {
        case 0x37u: /* LUI */
            write_register(report, rd, word & UINT32_C(0xFFFFF000));
            break;
        case 0x17u: /* AUIPC */
            write_register(report, rd, report->pc + (word & UINT32_C(0xFFFFF000)));
            break;
        case 0x13u: /* OP-IMM */
            immediate = reaper_sign_extend(word >> 20u, 12u);
            if (funct3 == 0u) value = add_signed(report->registers[rs1], immediate);
            else if (funct3 == 2u)
                value = signed_word(report->registers[rs1]) < (int64_t)immediate ? 1u : 0u;
            else if (funct3 == 3u)
                value = report->registers[rs1] < (uint32_t)immediate ? 1u : 0u;
            else if (funct3 == 4u) value = report->registers[rs1] ^ (uint32_t)immediate;
            else if (funct3 == 6u) value = report->registers[rs1] | (uint32_t)immediate;
            else if (funct3 == 7u) value = report->registers[rs1] & (uint32_t)immediate;
            else if (funct3 == 1u && funct7 == 0u)
                value = report->registers[rs1] << ((word >> 20u) & 31u);
            else if (funct3 == 5u && funct7 == 0u)
                value = report->registers[rs1] >> ((word >> 20u) & 31u);
            else if (funct3 == 5u && funct7 == 0x20u) {
                const uint32_t shift = (word >> 20u) & 31u;
                const uint32_t source = report->registers[rs1];
                value = shift == 0u ? source :
                    (source >> shift) |
                    ((source & UINT32_C(0x80000000)) != 0u
                        ? (UINT32_MAX << (32u - shift)) : 0u);
            } else return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            write_register(report, rd, value);
            break;
        case 0x33u: /* OP */
            if (funct3 == 0u && funct7 == 0u) value = report->registers[rs1] + report->registers[rs2];
            else if (funct3 == 0u && funct7 == 0x20u) value = report->registers[rs1] - report->registers[rs2];
            else if (funct3 == 1u && funct7 == 0u)
                value = report->registers[rs1] << (report->registers[rs2] & 31u);
            else if (funct3 == 2u && funct7 == 0u)
                value = signed_word(report->registers[rs1]) < signed_word(report->registers[rs2]) ? 1u : 0u;
            else if (funct3 == 3u && funct7 == 0u)
                value = report->registers[rs1] < report->registers[rs2] ? 1u : 0u;
            else if (funct3 == 4u && funct7 == 0u) value = report->registers[rs1] ^ report->registers[rs2];
            else if (funct3 == 5u && funct7 == 0u)
                value = report->registers[rs1] >> (report->registers[rs2] & 31u);
            else if (funct3 == 5u && funct7 == 0x20u) {
                const uint32_t shift = report->registers[rs2] & 31u;
                const uint32_t source = report->registers[rs1];
                value = shift == 0u ? source :
                    (source >> shift) |
                    ((source & UINT32_C(0x80000000)) != 0u
                        ? (UINT32_MAX << (32u - shift)) : 0u);
            }
            else if (funct3 == 6u && funct7 == 0u) value = report->registers[rs1] | report->registers[rs2];
            else if (funct3 == 7u && funct7 == 0u) value = report->registers[rs1] & report->registers[rs2];
            else return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            write_register(report, rd, value);
            break;
        case 0x03u: /* LOAD */
            immediate = reaper_sign_extend(word >> 20u, 12u);
            address = add_signed(report->registers[rs1], immediate);
            if (funct3 == 0u) {
                if (!read_memory(report->memory, report->memory_size, address, 1u, &value))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
                value = (uint32_t)reaper_sign_extend(value, 8u);
            } else if (funct3 == 1u) {
                if (!read_memory(report->memory, report->memory_size, address, 2u, &value))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
                value = (uint32_t)reaper_sign_extend(value, 16u);
            } else if (funct3 == 2u) {
                if (!read_word(report->memory, report->memory_size, address, &value))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else if (funct3 == 4u) {
                if (!read_memory(report->memory, report->memory_size, address, 1u, &value))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else if (funct3 == 5u) {
                if (!read_memory(report->memory, report->memory_size, address, 2u, &value))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            write_register(report, rd, value);
            break;
        case 0x23u: /* STORE */
            immediate = reaper_sign_extend(
                (((word >> 25u) & 0x7Fu) << 5u) | ((word >> 7u) & 0x1Fu), 12u);
            address = add_signed(report->registers[rs1], immediate);
            if (funct3 == 0u) {
                if (!write_memory(report->memory, report->memory_size,
                                  address, 1u, report->registers[rs2]))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else if (funct3 == 1u) {
                if (!write_memory(report->memory, report->memory_size,
                                  address, 2u, report->registers[rs2]))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else if (funct3 == 2u) {
                if (!write_word(report->memory, report->memory_size, address,
                                report->registers[rs2]))
                    return REAPER_BACKEND_INVALID_MEMORY_ACCESS;
            } else return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            break;
        case 0x63u: /* BRANCH */
            immediate = reaper_sign_extend(
                (((word >> 31u) & 1u) << 12u) |
                (((word >> 7u) & 1u) << 11u) |
                (((word >> 25u) & 0x3Fu) << 5u) |
                (((word >> 8u) & 0xFu) << 1u), 13u);
            {
                const uint32_t left = report->registers[rs1];
                const uint32_t right = report->registers[rs2];
                const int take = (funct3 == 0u && left == right) ||
                    (funct3 == 1u && left != right) ||
                    (funct3 == 4u && signed_word(left) < signed_word(right)) ||
                    (funct3 == 5u && signed_word(left) >= signed_word(right)) ||
                    (funct3 == 6u && left < right) ||
                    (funct3 == 7u && left >= right);
                if (funct3 > 7u || funct3 == 2u || funct3 == 3u)
                    return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
                if (take) next_pc = add_signed(report->pc, immediate);
            }
            break;
        case 0x6Fu: /* JAL */
            immediate = reaper_sign_extend(
                (((word >> 31u) & 1u) << 20u) |
                (((word >> 12u) & 0xFFu) << 12u) |
                (((word >> 20u) & 1u) << 11u) |
                (((word >> 21u) & 0x3FFu) << 1u), 21u);
            write_register(report, rd, next_pc);
            next_pc = add_signed(report->pc, immediate);
            break;
        case 0x67u: /* JALR */
            if (funct3 != 0u) return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            immediate = reaper_sign_extend(word >> 20u, 12u);
            value = add_signed(report->registers[rs1], immediate) & ~UINT32_C(1);
            write_register(report, rd, next_pc);
            next_pc = value;
            break;
        case 0x0Fu: /* FENCE / FENCE.I: ordering is a no-op in the single-core model. */
            if ((funct3 != 0u && funct3 != 1u) || rd != 0u || rs1 != 0u)
                return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            if (funct3 == 1u && (word >> 20u) != 0u)
                return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            break;
        case 0x73u: /* ECALL / EBREAK are bounded simulator stop events. */
            if (word == UINT32_C(0x00000073) || word == UINT32_C(0x00100073)) {
                halt_after_instruction = 1;
            } else {
                return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
            }
            break;
        default:
            return REAPER_BACKEND_ILLEGAL_INSTRUCTION;
        }

        if (report->trace_count < REAPER_RV32_TRACE_CAPACITY) {
            report->trace[report->trace_count].pc = report->pc;
            report->trace[report->trace_count].instruction = word;
            ++report->trace_count;
        } else {
            report->trace_truncated = 1u;
        }
        report->registers[0] = 0u;
        report->pc = next_pc;
        ++report->steps;
        if (halt_after_instruction) {
            report->halted = 1u;
            return REAPER_BACKEND_OK;
        }
    }
    if (report->pc == code_end) {
        report->halted = 1u;
        return REAPER_BACKEND_OK;
    }
    return REAPER_BACKEND_STEP_LIMIT;
}
