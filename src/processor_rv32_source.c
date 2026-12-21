#include "reaper/processor_backends.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    ReaperRv32Instruction instructions[REAPER_RV32_MAX_INSTRUCTIONS];
    ReaperRv32Label labels[REAPER_RV32_MAX_SYMBOLS];
    char label_names[REAPER_RV32_MAX_SYMBOLS][REAPER_RV32_ASM_MAX_LABEL_LENGTH + 1u];
    uint32_t references[REAPER_RV32_MAX_RELOCATIONS];
    char reference_names[REAPER_RV32_MAX_RELOCATIONS][REAPER_RV32_ASM_MAX_LABEL_LENGTH + 1u];
    size_t instruction_count;
    size_t label_count;
    size_t reference_count;
    ReaperRv32AssemblerDiagnostic *diagnostic;
} ReaperRv32SourceContext;

static void set_diagnostic(ReaperRv32SourceContext *context,
                           ReaperProcessorBackendStatus status,
                           size_t line, size_t column,
                           const char *code, const char *message) {
    if (context->diagnostic == NULL) return;
    memset(context->diagnostic, 0, sizeof(*context->diagnostic));
    context->diagnostic->status = status;
    context->diagnostic->line = (uint32_t)line;
    context->diagnostic->column = (uint32_t)column;
    (void)snprintf(context->diagnostic->code,
                   sizeof(context->diagnostic->code), "%s", code);
    (void)snprintf(context->diagnostic->message,
                   sizeof(context->diagnostic->message), "%s", message);
}

static char *trim_text(char *text) {
    char *end;
    while (*text != '\0' && isspace((unsigned char)*text)) ++text;
    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) --end;
    *end = '\0';
    return text;
}

static void lowercase_text(char *text) {
    while (*text != '\0') {
        *text = (char)tolower((unsigned char)*text);
        ++text;
    }
}

static int same_text(const char *left, const char *right) {
    return strcmp(left, right) == 0;
}

static int valid_identifier(const char *name) {
    size_t index;
    const size_t length = strlen(name);
    if (length == 0u || length > REAPER_RV32_ASM_MAX_LABEL_LENGTH) return 0;
    if (!(isalpha((unsigned char)name[0]) || name[0] == '_' ||
          name[0] == '.' || name[0] == '$'))
        return 0;
    for (index = 1u; index < length; ++index) {
        const unsigned char value = (unsigned char)name[index];
        if (!(isalnum(value) || value == '_' || value == '.' || value == '$'))
            return 0;
    }
    return 1;
}

static uint32_t symbol_id_for_name(const char *name) {
    const unsigned char *cursor = (const unsigned char *)name;
    uint32_t value = UINT32_C(2166136261);
    while (*cursor != 0u) {
        value ^= (uint32_t)*cursor;
        value *= UINT32_C(16777619);
        ++cursor;
    }
    return value == 0u ? 1u : value;
}

static int parse_integer(const char *text, int32_t *value) {
    char *end = NULL;
    long long parsed;
    int base = 10;
    const char *digits = text;
    if (text == NULL || *text == '\0' || value == NULL) return 0;
    if (*digits == '+' || *digits == '-') ++digits;
    if (digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X'))
        base = 16;
    errno = 0;
    parsed = strtoll(text, &end, base);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < (long long)INT32_MIN || parsed > (long long)INT32_MAX)
        return 0;
    *value = (int32_t)parsed;
    return 1;
}

static int parse_register(const char *name, uint8_t *reg) {
    static const struct { const char *name; uint8_t number; } aliases[] = {
        {"zero", 0u}, {"ra", 1u}, {"sp", 2u}, {"gp", 3u}, {"tp", 4u},
        {"t0", 5u}, {"t1", 6u}, {"t2", 7u}, {"s0", 8u}, {"fp", 8u},
        {"s1", 9u}, {"a0", 10u}, {"a1", 11u}, {"a2", 12u}, {"a3", 13u},
        {"a4", 14u}, {"a5", 15u}, {"a6", 16u}, {"a7", 17u},
        {"s2", 18u}, {"s3", 19u}, {"s4", 20u}, {"s5", 21u}, {"s6", 22u},
        {"s7", 23u}, {"s8", 24u}, {"s9", 25u}, {"s10", 26u}, {"s11", 27u},
        {"t3", 28u}, {"t4", 29u}, {"t5", 30u}, {"t6", 31u}
    };
    size_t index;
    char *end = NULL;
    unsigned long number;
    if (name == NULL || reg == NULL) return 0;
    for (index = 0u; index < sizeof(aliases) / sizeof(aliases[0]); ++index) {
        if (same_text(name, aliases[index].name)) {
            *reg = aliases[index].number;
            return 1;
        }
    }
    if (name[0] != 'x' || name[1] == '\0') return 0;
    errno = 0;
    number = strtoul(name + 1, &end, 10);
    if (errno == ERANGE || end == name + 1 || *end != '\0' || number > 31ul)
        return 0;
    *reg = (uint8_t)number;
    return 1;
}

static size_t split_operands(char *text, char *operands[3]) {
    size_t count = 0u;
    char *cursor = trim_text(text);
    if (*cursor == '\0') return 0u;
    while (*cursor != '\0') {
        char *comma;
        if (count == 3u) return 4u;
        comma = strchr(cursor, ',');
        if (comma != NULL) *comma = '\0';
        operands[count] = trim_text(cursor);
        if (*operands[count] == '\0') return 4u;
        ++count;
        if (comma == NULL) break;
        cursor = comma + 1;
    }
    return count;
}

static int add_label(ReaperRv32SourceContext *context, const char *name,
                     size_t line, size_t column) {
    const uint32_t symbol_id = symbol_id_for_name(name);
    size_t index;
    if (!valid_identifier(name)) {
        set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                       "RASM-E002", "invalid or overlong label name");
        return 0;
    }
    for (index = 0u; index < context->label_count; ++index) {
        if (context->labels[index].symbol_id == symbol_id) {
            set_diagnostic(context, REAPER_BACKEND_DUPLICATE_SYMBOL, line, column,
                           "RASM-E003", same_text(context->label_names[index], name)
                               ? "label is defined more than once"
                               : "symbol identifier hash collision");
            return 0;
        }
    }
    for (index = 0u; index < context->reference_count; ++index) {
        if (context->references[index] == symbol_id &&
            !same_text(context->reference_names[index], name)) {
            set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                           "RASM-E004", "symbol identifier hash collision");
            return 0;
        }
    }
    if (context->label_count >= REAPER_RV32_MAX_SYMBOLS) {
        set_diagnostic(context, REAPER_BACKEND_LIMIT_EXCEEDED, line, column,
                       "RASM-E005", "source exceeds the symbol limit");
        return 0;
    }
    context->labels[context->label_count].symbol_id = symbol_id;
    context->labels[context->label_count].instruction_index =
        (uint32_t)context->instruction_count;
    context->labels[context->label_count].global_symbol = 1u;
    (void)snprintf(context->label_names[context->label_count],
                   sizeof(context->label_names[context->label_count]), "%s", name);
    ++context->label_count;
    return 1;
}

static int add_reference(ReaperRv32SourceContext *context, const char *name,
                         uint32_t symbol_id, size_t line, size_t column) {
    size_t index;
    for (index = 0u; index < context->label_count; ++index) {
        if (context->labels[index].symbol_id == symbol_id &&
            !same_text(context->label_names[index], name)) {
            set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                           "RASM-E004", "symbol identifier hash collision");
            return 0;
        }
    }
    for (index = 0u; index < context->reference_count; ++index) {
        if (context->references[index] == symbol_id) {
            if (!same_text(context->reference_names[index], name)) {
                set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                               "RASM-E004", "symbol identifier hash collision");
                return 0;
            }
            return 1;
        }
    }
    if (context->reference_count >= REAPER_RV32_MAX_RELOCATIONS) {
        set_diagnostic(context, REAPER_BACKEND_LIMIT_EXCEEDED, line, column,
                       "RASM-E006", "source exceeds the relocation reference limit");
        return 0;
    }
    context->references[context->reference_count] = symbol_id;
    (void)snprintf(context->reference_names[context->reference_count],
                   sizeof(context->reference_names[context->reference_count]), "%s", name);
    ++context->reference_count;
    return 1;
}

static int parse_target(ReaperRv32SourceContext *context, const char *text,
                        int32_t *immediate, uint32_t *symbol_id,
                        size_t line, size_t column) {
    if (parse_integer(text, immediate)) {
        *symbol_id = 0u;
        return 1;
    }
    if (!valid_identifier(text)) {
        set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                       "RASM-E007", "expected a signed 32-bit offset or a label");
        return 0;
    }
    *symbol_id = symbol_id_for_name(text);
    *immediate = 0;
    return add_reference(context, text, *symbol_id, line, column);
}

static int parse_memory_operand(char *text, uint8_t *base, int32_t *offset) {
    char *open = strchr(text, '(');
    char *close;
    char *offset_text;
    char *base_text;
    if (open == NULL) return 0;
    close = strchr(open + 1, ')');
    if (close == NULL || *trim_text(close + 1) != '\0') return 0;
    *open = '\0';
    *close = '\0';
    offset_text = trim_text(text);
    base_text = trim_text(open + 1);
    *offset = 0;
    if (*offset_text != '\0' && !parse_integer(offset_text, offset)) return 0;
    return parse_register(base_text, base);
}

static int parse_fence_set(const char *text, int32_t *mask) {
    int32_t result = 0;
    const char *cursor = text;
    if (same_text(text, "-")) {
        *mask = 0;
        return 1;
    }
    if (*cursor == '\0') return 0;
    while (*cursor != '\0') {
        int32_t bit;
        switch (*cursor) {
        case 'i': bit = 8; break;
        case 'o': bit = 4; break;
        case 'r': bit = 2; break;
        case 'w': bit = 1; break;
        default: return 0;
        }
        if ((result & bit) != 0) return 0;
        result |= bit;
        ++cursor;
    }
    *mask = result;
    return 1;
}

static int push_instruction(ReaperRv32SourceContext *context,
                            const ReaperRv32Instruction *instruction,
                            size_t line, size_t column) {
    if (context->instruction_count >= REAPER_RV32_MAX_INSTRUCTIONS) {
        set_diagnostic(context, REAPER_BACKEND_LIMIT_EXCEEDED, line, column,
                       "RASM-E008", "source exceeds the instruction limit");
        return 0;
    }
    context->instructions[context->instruction_count++] = *instruction;
    return 1;
}

static int parse_instruction(ReaperRv32SourceContext *context, char *mnemonic,
                             char *operand_text, size_t line, size_t column) {
    char *operands[3] = {NULL, NULL, NULL};
    size_t count = split_operands(operand_text, operands);
    ReaperRv32Instruction instruction;
    uint8_t first_reg = 0u, second_reg = 0u, third_reg = 0u;
    int32_t immediate = 0;
    uint32_t symbol_id = 0u;
    size_t index;

    memset(&instruction, 0, sizeof(instruction));
    if (count > 3u) {
        set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                       "RASM-E009", "instruction has too many or empty operands");
        return 0;
    }

    if (same_text(mnemonic, "nop")) {
        if (count != 0u) goto invalid_operands;
        instruction.opcode = REAPER_RV32_NOP;
    } else if (same_text(mnemonic, "ecall") || same_text(mnemonic, "ebreak")) {
        if (count != 0u) goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "ecall")
            ? REAPER_RV32_ECALL : REAPER_RV32_EBREAK;
    } else if (same_text(mnemonic, "ret")) {
        if (count != 0u) goto invalid_operands;
        instruction.opcode = REAPER_RV32_JALR;
        instruction.rd = 0u;
        instruction.rs1 = 1u;
    } else if (same_text(mnemonic, "jr")) {
        if (count != 1u || !parse_register(operands[0], &first_reg))
            goto invalid_operands;
        instruction.opcode = REAPER_RV32_JALR;
        instruction.rs1 = first_reg;
    } else if (same_text(mnemonic, "mv")) {
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_register(operands[1], &second_reg))
            goto invalid_operands;
        instruction.opcode = REAPER_RV32_ADDI;
        instruction.rd = first_reg;
        instruction.rs1 = second_reg;
    } else if (same_text(mnemonic, "j") || same_text(mnemonic, "call")) {
        if (count != 1u || !parse_target(context, operands[0], &immediate,
                                         &symbol_id, line, column))
            goto invalid_operands;
        instruction.opcode = REAPER_RV32_JAL;
        instruction.rd = same_text(mnemonic, "call") ? 1u : 0u;
        instruction.immediate = immediate;
        instruction.symbol_id = symbol_id;
    } else if (same_text(mnemonic, "jal")) {
        if (count == 1u) {
            instruction.rd = 1u;
            if (!parse_target(context, operands[0], &immediate,
                              &symbol_id, line, column))
                goto invalid_operands;
        } else if (count == 2u) {
            if (!parse_register(operands[0], &first_reg) ||
                !parse_target(context, operands[1], &immediate,
                              &symbol_id, line, column))
                goto invalid_operands;
            instruction.rd = first_reg;
        } else goto invalid_operands;
        instruction.opcode = REAPER_RV32_JAL;
        instruction.immediate = immediate;
        instruction.symbol_id = symbol_id;
    } else if (same_text(mnemonic, "beqz") || same_text(mnemonic, "bnez")) {
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_target(context, operands[1], &immediate,
                          &symbol_id, line, column))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "beqz")
            ? REAPER_RV32_BEQ : REAPER_RV32_BNE;
        instruction.rs1 = first_reg;
        instruction.rs2 = 0u;
        instruction.immediate = immediate;
        instruction.symbol_id = symbol_id;
    } else if (same_text(mnemonic, "beq") || same_text(mnemonic, "bne") ||
               same_text(mnemonic, "blt") || same_text(mnemonic, "bge") ||
               same_text(mnemonic, "bltu") || same_text(mnemonic, "bgeu")) {
        if (count != 3u || !parse_register(operands[0], &first_reg) ||
            !parse_register(operands[1], &second_reg) ||
            !parse_target(context, operands[2], &immediate,
                          &symbol_id, line, column))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "beq") ? REAPER_RV32_BEQ :
            same_text(mnemonic, "bne") ? REAPER_RV32_BNE :
            same_text(mnemonic, "blt") ? REAPER_RV32_BLT :
            same_text(mnemonic, "bge") ? REAPER_RV32_BGE :
            same_text(mnemonic, "bltu") ? REAPER_RV32_BLTU : REAPER_RV32_BGEU;
        instruction.rs1 = first_reg;
        instruction.rs2 = second_reg;
        instruction.immediate = immediate;
        instruction.symbol_id = symbol_id;
    } else if (same_text(mnemonic, "jalr")) {
        if (count == 2u) {
            if (!parse_register(operands[0], &first_reg) ||
                !parse_memory_operand(operands[1], &second_reg, &immediate))
                goto invalid_operands;
            instruction.rd = first_reg;
            instruction.rs1 = second_reg;
        } else if (count == 3u) {
            if (!parse_register(operands[0], &first_reg) ||
                !parse_register(operands[1], &second_reg) ||
                !parse_integer(operands[2], &immediate))
                goto invalid_operands;
            instruction.rd = first_reg;
            instruction.rs1 = second_reg;
        } else goto invalid_operands;
        instruction.opcode = REAPER_RV32_JALR;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "lb") || same_text(mnemonic, "lh") ||
               same_text(mnemonic, "lw") || same_text(mnemonic, "lbu") ||
               same_text(mnemonic, "lhu")) {
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_memory_operand(operands[1], &second_reg, &immediate))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "lb") ? REAPER_RV32_LB :
            same_text(mnemonic, "lh") ? REAPER_RV32_LH :
            same_text(mnemonic, "lw") ? REAPER_RV32_LW :
            same_text(mnemonic, "lbu") ? REAPER_RV32_LBU : REAPER_RV32_LHU;
        instruction.rd = first_reg;
        instruction.rs1 = second_reg;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "sb") || same_text(mnemonic, "sh") ||
               same_text(mnemonic, "sw")) {
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_memory_operand(operands[1], &second_reg, &immediate))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "sb") ? REAPER_RV32_SB :
            same_text(mnemonic, "sh") ? REAPER_RV32_SH : REAPER_RV32_SW;
        instruction.rs1 = second_reg;
        instruction.rs2 = first_reg;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "lui") || same_text(mnemonic, "auipc")) {
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_integer(operands[1], &immediate))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "lui")
            ? REAPER_RV32_LUI : REAPER_RV32_AUIPC;
        instruction.rd = first_reg;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "addi") || same_text(mnemonic, "andi") ||
               same_text(mnemonic, "ori") || same_text(mnemonic, "xori") ||
               same_text(mnemonic, "slti") || same_text(mnemonic, "sltiu") ||
               same_text(mnemonic, "slli") || same_text(mnemonic, "srli") ||
               same_text(mnemonic, "srai")) {
        if (count != 3u || !parse_register(operands[0], &first_reg) ||
            !parse_register(operands[1], &second_reg) ||
            !parse_integer(operands[2], &immediate))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "addi") ? REAPER_RV32_ADDI :
            same_text(mnemonic, "andi") ? REAPER_RV32_ANDI :
            same_text(mnemonic, "ori") ? REAPER_RV32_ORI :
            same_text(mnemonic, "xori") ? REAPER_RV32_XORI :
            same_text(mnemonic, "slti") ? REAPER_RV32_SLTI :
            same_text(mnemonic, "sltiu") ? REAPER_RV32_SLTIU :
            same_text(mnemonic, "slli") ? REAPER_RV32_SLLI :
            same_text(mnemonic, "srli") ? REAPER_RV32_SRLI : REAPER_RV32_SRAI;
        instruction.rd = first_reg;
        instruction.rs1 = second_reg;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "add") || same_text(mnemonic, "sub") ||
               same_text(mnemonic, "and") || same_text(mnemonic, "or") ||
               same_text(mnemonic, "xor") || same_text(mnemonic, "slt") ||
               same_text(mnemonic, "sltu") || same_text(mnemonic, "sll") ||
               same_text(mnemonic, "srl") || same_text(mnemonic, "sra")) {
        if (count != 3u || !parse_register(operands[0], &first_reg) ||
            !parse_register(operands[1], &second_reg) ||
            !parse_register(operands[2], &third_reg))
            goto invalid_operands;
        instruction.opcode = same_text(mnemonic, "add") ? REAPER_RV32_ADD :
            same_text(mnemonic, "sub") ? REAPER_RV32_SUB :
            same_text(mnemonic, "and") ? REAPER_RV32_AND :
            same_text(mnemonic, "or") ? REAPER_RV32_OR :
            same_text(mnemonic, "xor") ? REAPER_RV32_XOR :
            same_text(mnemonic, "slt") ? REAPER_RV32_SLT :
            same_text(mnemonic, "sltu") ? REAPER_RV32_SLTU :
            same_text(mnemonic, "sll") ? REAPER_RV32_SLL :
            same_text(mnemonic, "srl") ? REAPER_RV32_SRL : REAPER_RV32_SRA;
        instruction.rd = first_reg;
        instruction.rs1 = second_reg;
        instruction.rs2 = third_reg;
    } else if (same_text(mnemonic, "fence.i")) {
        if (count != 0u) goto invalid_operands;
        instruction.opcode = REAPER_RV32_FENCE_I;
    } else if (same_text(mnemonic, "fence")) {
        if (count == 0u) {
            immediate = 0;
        } else if (count == 1u) {
            if (!parse_integer(operands[0], &immediate)) goto invalid_operands;
        } else if (count == 2u) {
            int32_t predecessor, successor;
            if (!parse_fence_set(operands[0], &predecessor) ||
                !parse_fence_set(operands[1], &successor))
                goto invalid_operands;
            immediate = (predecessor << 4) | successor;
        } else goto invalid_operands;
        instruction.opcode = REAPER_RV32_FENCE;
        instruction.immediate = immediate;
    } else if (same_text(mnemonic, "li")) {
        int64_t adjusted;
        int64_t high;
        int64_t low;
        if (count != 2u || !parse_register(operands[0], &first_reg) ||
            !parse_integer(operands[1], &immediate))
            goto invalid_operands;
        if (immediate >= -2048 && immediate <= 2047) {
            instruction.opcode = REAPER_RV32_ADDI;
            instruction.rd = first_reg;
            instruction.rs1 = 0u;
            instruction.immediate = immediate;
            return push_instruction(context, &instruction, line, column);
        }
        adjusted = (int64_t)immediate + INT64_C(2048);
        high = adjusted / INT64_C(4096);
        if (adjusted < 0 && (adjusted % INT64_C(4096)) != 0) --high;
        low = (int64_t)immediate - high * INT64_C(4096);
        if (high < -524288 || high > 1048575 || low < -2048 || low > 2047)
            goto invalid_operands;
        instruction.opcode = REAPER_RV32_LUI;
        instruction.rd = first_reg;
        instruction.immediate = (int32_t)high;
        if (!push_instruction(context, &instruction, line, column)) return 0;
        memset(&instruction, 0, sizeof(instruction));
        instruction.opcode = REAPER_RV32_ADDI;
        instruction.rd = first_reg;
        instruction.rs1 = first_reg;
        instruction.immediate = (int32_t)low;
        return push_instruction(context, &instruction, line, column);
    } else {
        set_diagnostic(context, REAPER_BACKEND_ILLEGAL_INSTRUCTION, line, column,
                       "RASM-E010", "unsupported mnemonic for the RV32I source target");
        return 0;
    }

    for (index = 0u; index < count; ++index) {
        (void)operands[index];
    }
    return push_instruction(context, &instruction, line, column);

invalid_operands:
    set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line, column,
                   "RASM-E011", "invalid operands or operand count");
    return 0;
}

static int process_line(ReaperRv32SourceContext *context, char *line,
                       size_t line_number) {
    char *comment;
    char *statement;
    char *colon;
    char *mnemonic;
    char *operand_text;
    size_t column;
    comment = strchr(line, '#');
    if (comment != NULL) *comment = '\0';
    comment = strstr(line, "//");
    if (comment != NULL) *comment = '\0';
    statement = trim_text(line);
    if (*statement == '\0') return 1;
    column = (size_t)(statement - line) + 1u;

    colon = strchr(statement, ':');
    if (colon != NULL) {
        char saved = *colon;
        *colon = '\0';
        if (strchr(statement, ' ') != NULL || strchr(statement, '\t') != NULL ||
            !add_label(context, statement, line_number, column)) {
            *colon = saved;
            return 0;
        }
        statement = trim_text(colon + 1);
        if (*statement == '\0') return 1;
        column = (size_t)(statement - line) + 1u;
    }

    if (*statement == '.') {
        char *space;
        char *directive_operands;
        space = statement;
        while (*space != '\0' && !isspace((unsigned char)*space)) ++space;
        if (*space != '\0') *space++ = '\0';
        directive_operands = trim_text(space);
        lowercase_text(statement);
        if (same_text(statement, ".text") && *directive_operands == '\0')
            return 1;
        if (same_text(statement, ".globl") || same_text(statement, ".global")) {
            if (!valid_identifier(directive_operands)) {
                set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line_number, column,
                               "RASM-E012", "global directive expects one symbol name");
                return 0;
            }
            return 1;
        }
        if (same_text(statement, ".section") && same_text(directive_operands, ".text"))
            return 1;
        set_diagnostic(context, REAPER_BACKEND_SYNTAX_ERROR, line_number, column,
                       "RASM-E013", "unsupported directive; this source target currently emits .text only");
        return 0;
    }

    mnemonic = statement;
    operand_text = mnemonic;
    while (*operand_text != '\0' && !isspace((unsigned char)*operand_text))
        ++operand_text;
    if (*operand_text != '\0') *operand_text++ = '\0';
    lowercase_text(mnemonic);
    return parse_instruction(context, mnemonic, trim_text(operand_text), line_number, column);
}

ReaperProcessorBackendStatus reaper_rv32_assemble_source(
    const char *source, size_t source_size,
    ReaperRv32Object *output,
    ReaperRv32AssemblerDiagnostic *diagnostic) {
    ReaperRv32SourceContext context;
    ReaperRv32Object assembled;
    ReaperRv32AssemblerDiagnostic local_diagnostic;
    ReaperRv32AssemblerDiagnostic *effective_diagnostic =
        diagnostic != NULL ? diagnostic : &local_diagnostic;
    size_t offset = 0u;
    size_t line_number = 1u;
    size_t index;
    memset(effective_diagnostic, 0, sizeof(*effective_diagnostic));
    if (source == NULL || output == NULL) return REAPER_BACKEND_INVALID_ARGUMENT;
    if (source_size > REAPER_RV32_ASM_MAX_SOURCE_BYTES) {
        memset(&context, 0, sizeof(context));
        context.diagnostic = effective_diagnostic;
        set_diagnostic(&context, REAPER_BACKEND_LIMIT_EXCEEDED, 1u, 1u,
                       "RASM-E014", "source exceeds the 64 KiB byte limit");
        return REAPER_BACKEND_LIMIT_EXCEEDED;
    }
    if (memchr(source, '\0', source_size) != NULL) {
        memset(&context, 0, sizeof(context));
        context.diagnostic = effective_diagnostic;
        set_diagnostic(&context, REAPER_BACKEND_SYNTAX_ERROR, 1u, 1u,
                       "RASM-E015", "source contains an embedded NUL byte");
        return REAPER_BACKEND_SYNTAX_ERROR;
    }

    memset(&context, 0, sizeof(context));
    context.diagnostic = diagnostic;
    while (offset < source_size) {
        char line[REAPER_RV32_ASM_MAX_LINE_BYTES + 1u];
        size_t length = 0u;
        while (offset + length < source_size &&
               source[offset + length] != '\n') {
            ++length;
        }
        if (length > REAPER_RV32_ASM_MAX_LINE_BYTES) {
            set_diagnostic(&context, REAPER_BACKEND_LIMIT_EXCEEDED,
                           line_number, REAPER_RV32_ASM_MAX_LINE_BYTES + 1u,
                           "RASM-E016", "source line exceeds the 512 byte limit");
            return REAPER_BACKEND_LIMIT_EXCEEDED;
        }
        memcpy(line, source + offset, length);
        line[length] = '\0';
        if (length > 0u && line[length - 1u] == '\r') line[length - 1u] = '\0';
        if (!process_line(&context, line, line_number)) {
            return effective_diagnostic->status;
        }
        offset += length;
        if (offset < source_size && source[offset] == '\n') ++offset;
        ++line_number;
    }
    if (source_size == 0u || context.instruction_count == 0u) {
        set_diagnostic(&context, REAPER_BACKEND_SYNTAX_ERROR, 1u, 1u,
                       "RASM-E017", "source must contain at least one instruction");
        return REAPER_BACKEND_SYNTAX_ERROR;
    }

    for (index = 0u; index < context.reference_count; ++index) {
        size_t label_index;
        int found = 0;
        for (label_index = 0u; label_index < context.label_count; ++label_index) {
            if (context.labels[label_index].symbol_id == context.references[index]) {
                found = 1;
                break;
            }
        }
        if (!found) {
            set_diagnostic(&context, REAPER_BACKEND_UNRESOLVED_SYMBOL, 1u, 1u,
                           "RASM-E018", "branch or jump references an undefined label");
            return REAPER_BACKEND_UNRESOLVED_SYMBOL;
        }
    }

    {
        const ReaperProcessorBackendStatus status = reaper_rv32_assemble(
            context.instructions, context.instruction_count,
            context.labels, context.label_count, &assembled);
        if (status != REAPER_BACKEND_OK) {
            set_diagnostic(&context, status, 1u, 1u,
                           "RASM-E019", reaper_processor_backend_status_name(status));
            return status;
        }
    }
    *output = assembled;
    if (diagnostic != NULL) diagnostic->status = REAPER_BACKEND_OK;
    return REAPER_BACKEND_OK;
}
