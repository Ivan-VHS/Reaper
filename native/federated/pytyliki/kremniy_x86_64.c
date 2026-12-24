#include "kremniy_x86_64.h"

#include <limits.h>
#include <string.h>

static int append_byte(kremniy_x86_64_code *output, uint8_t value) {
    if (output->size >= KREMNIY_X86_64_MAX_CODE_BYTES) return 0;
    output->bytes[output->size++] = value;
    return 1;
}

static int append_u32(kremniy_x86_64_code *output, uint32_t value) {
    return append_byte(output, (uint8_t)value) &&
           append_byte(output, (uint8_t)(value >> 8u)) &&
           append_byte(output, (uint8_t)(value >> 16u)) &&
           append_byte(output, (uint8_t)(value >> 24u));
}

static int append_u64(kremniy_x86_64_code *output, uint64_t value) {
    return append_u32(output, (uint32_t)value) &&
           append_u32(output, (uint32_t)(value >> 32u));
}

static int valid_register(uint8_t value) {
    return value <= 15u;
}

static int append_rex(kremniy_x86_64_code *output,
                      uint8_t reg, uint8_t rm) {
    uint8_t rex = UINT8_C(0x48);
    if (reg >= 8u) rex |= UINT8_C(0x04);
    if (rm >= 8u) rex |= UINT8_C(0x01);
    return append_byte(output, rex);
}

static int append_modrm_registers(kremniy_x86_64_code *output,
                                  uint8_t reg, uint8_t rm) {
    const uint8_t modrm = (uint8_t)(UINT8_C(0xC0) |
        ((uint8_t)(reg & 7u) << 3u) | (uint8_t)(rm & 7u));
    return append_byte(output, modrm);
}

static kremniy_x86_64_status encode_one(
    const kremniy_x86_64_instruction *instruction,
    kremniy_x86_64_code *output) {
    const uint8_t destination = instruction->destination;
    const uint8_t source = instruction->source;

    switch (instruction->opcode) {
    case KREMNIY_X86_64_NOP:
        if (destination != 0u || source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        return append_byte(output, UINT8_C(0x90))
            ? KREMNIY_X86_64_OK : KREMNIY_X86_64_LIMIT_EXCEEDED;
    case KREMNIY_X86_64_RET:
        if (destination != 0u || source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        return append_byte(output, UINT8_C(0xC3))
            ? KREMNIY_X86_64_OK : KREMNIY_X86_64_LIMIT_EXCEEDED;
    case KREMNIY_X86_64_SYSCALL:
        if (destination != 0u || source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!append_byte(output, UINT8_C(0x0F)) ||
            !append_byte(output, UINT8_C(0x05)))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    case KREMNIY_X86_64_INT3:
        if (destination != 0u || source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        return append_byte(output, UINT8_C(0xCC))
            ? KREMNIY_X86_64_OK : KREMNIY_X86_64_LIMIT_EXCEEDED;
    case KREMNIY_X86_64_LEAVE:
        if (destination != 0u || source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        return append_byte(output, UINT8_C(0xC9))
            ? KREMNIY_X86_64_OK : KREMNIY_X86_64_LIMIT_EXCEEDED;
    case KREMNIY_X86_64_PUSH_REG:
    case KREMNIY_X86_64_POP_REG:
        if (source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!valid_register(destination)) return KREMNIY_X86_64_INVALID_REGISTER;
        if (destination >= 8u && !append_byte(output, UINT8_C(0x41)))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        if (!append_byte(output, (uint8_t)(
            (instruction->opcode == KREMNIY_X86_64_PUSH_REG
                ? UINT8_C(0x50) : UINT8_C(0x58)) + (destination & 7u))))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    case KREMNIY_X86_64_MOV_REG_IMM64:
        if (source != 0u) return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!valid_register(destination)) return KREMNIY_X86_64_INVALID_REGISTER;
        if (!append_byte(output, (uint8_t)(UINT8_C(0x48) |
                (destination >= 8u ? UINT8_C(0x01) : UINT8_C(0x00))) ) ||
            !append_byte(output, (uint8_t)(UINT8_C(0xB8) + (destination & 7u))) ||
            !append_u64(output, (uint64_t)instruction->immediate))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    case KREMNIY_X86_64_MOV_REG_REG:
    case KREMNIY_X86_64_XOR_REG_REG:
    case KREMNIY_X86_64_ADD_REG_REG:
    case KREMNIY_X86_64_SUB_REG_REG:
    case KREMNIY_X86_64_CMP_REG_REG:
    case KREMNIY_X86_64_TEST_REG_REG:
        if (instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!valid_register(destination) || !valid_register(source))
            return KREMNIY_X86_64_INVALID_REGISTER;
        if (!append_rex(output, source, destination))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        if (!append_byte(output,
            instruction->opcode == KREMNIY_X86_64_MOV_REG_REG ? UINT8_C(0x89) :
            instruction->opcode == KREMNIY_X86_64_XOR_REG_REG ? UINT8_C(0x31) :
            instruction->opcode == KREMNIY_X86_64_ADD_REG_REG ? UINT8_C(0x01) :
            instruction->opcode == KREMNIY_X86_64_SUB_REG_REG ? UINT8_C(0x29) :
            instruction->opcode == KREMNIY_X86_64_CMP_REG_REG ? UINT8_C(0x39) :
                                                                  UINT8_C(0x85)) ||
            !append_modrm_registers(output, source, destination))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    case KREMNIY_X86_64_ADD_REG_IMM32:
    case KREMNIY_X86_64_SUB_REG_IMM32:
        if (source != 0u) return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!valid_register(destination)) return KREMNIY_X86_64_INVALID_REGISTER;
        if (instruction->immediate < INT32_MIN || instruction->immediate > INT32_MAX)
            return KREMNIY_X86_64_IMMEDIATE_RANGE;
        if (!append_byte(output, (uint8_t)(UINT8_C(0x48) |
                (destination >= 8u ? UINT8_C(0x01) : UINT8_C(0x00)))) ||
            !append_byte(output, UINT8_C(0x81)) ||
            !append_byte(output, (uint8_t)(
                (instruction->opcode == KREMNIY_X86_64_ADD_REG_IMM32
                    ? UINT8_C(0xC0) : UINT8_C(0xE8)) + (destination & 7u))) ||
            !append_u32(output, (uint32_t)(int32_t)instruction->immediate))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    case KREMNIY_X86_64_JMP_REG:
    case KREMNIY_X86_64_CALL_REG:
        if (source != 0u || instruction->immediate != 0)
            return KREMNIY_X86_64_INVALID_ARGUMENT;
        if (!valid_register(destination)) return KREMNIY_X86_64_INVALID_REGISTER;
        if ((destination >= 8u && !append_byte(output, UINT8_C(0x41))) ||
            !append_byte(output, UINT8_C(0xFF)) ||
            !append_byte(output, (uint8_t)(
                (instruction->opcode == KREMNIY_X86_64_CALL_REG
                    ? UINT8_C(0xD0) : UINT8_C(0xE0)) + (destination & 7u))))
            return KREMNIY_X86_64_LIMIT_EXCEEDED;
        return KREMNIY_X86_64_OK;
    default:
        return KREMNIY_X86_64_UNSUPPORTED_INSTRUCTION;
    }
}

kremniy_x86_64_status kremniy_x86_64_encode(
    const kremniy_x86_64_instruction *instructions,
    size_t instruction_count,
    kremniy_x86_64_code *output) {
    kremniy_x86_64_code result;
    size_t index;
    if (output == NULL || (instruction_count != 0u && instructions == NULL))
        return KREMNIY_X86_64_INVALID_ARGUMENT;
    if (instruction_count == 0u ||
        instruction_count > KREMNIY_X86_64_MAX_INSTRUCTIONS)
        return KREMNIY_X86_64_LIMIT_EXCEEDED;

    memset(&result, 0, sizeof(result));
    for (index = 0u; index < instruction_count; ++index) {
        const kremniy_x86_64_status status = encode_one(&instructions[index], &result);
        if (status != KREMNIY_X86_64_OK) return status;
    }
    *output = result;
    return KREMNIY_X86_64_OK;
}

const char *kremniy_x86_64_status_code(kremniy_x86_64_status status) {
    static const char *const codes[] = {
        "KREMNIY-X86-64-0000",
        "KREMNIY-X86-64-0001",
        "KREMNIY-X86-64-0002",
        "KREMNIY-X86-64-0003",
        "KREMNIY-X86-64-0004",
        "KREMNIY-X86-64-0005"
    };
    return (unsigned)status < (sizeof(codes) / sizeof(codes[0]))
        ? codes[(unsigned)status] : "KREMNIY-X86-64-UNKNOWN";
}
