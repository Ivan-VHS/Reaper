#include "reaper/retro.h"

#include <stdlib.h>
#include <string.h>

#define RETRO_CHIP8_STACK_CAPACITY 16u
#define RETRO_CHIP8_MAX_CYCLE_BUDGET 1000000u
#define RETRO_CHIP8_FONT_ADDRESS 0x050u

struct ReaperRetroMachine {
    uint8_t memory[REAPER_RETRO_CHIP8_MEMORY_SIZE];
    uint8_t registers[REAPER_RETRO_CHIP8_REGISTER_COUNT];
    uint16_t index_register, program_counter;
    uint16_t stack[RETRO_CHIP8_STACK_CAPACITY], last_opcode, wait_instruction_pc;
    uint8_t stack_depth, delay_timer, sound_timer;
    uint8_t keys[REAPER_RETRO_CHIP8_REGISTER_COUNT];
    uint8_t pixels[REAPER_RETRO_CHIP8_PIXELS];
    uint8_t waiting_for_key, wait_register, loaded, halted, fault;
    uint32_t random_state;
    uint64_t total_instructions;
};

static const uint8_t chip8_font[80] = {
    0xF0u,0x90u,0x90u,0x90u,0xF0u, 0x20u,0x60u,0x20u,0x20u,0x70u,
    0xF0u,0x10u,0xF0u,0x80u,0xF0u, 0xF0u,0x10u,0xF0u,0x10u,0xF0u,
    0x90u,0x90u,0xF0u,0x10u,0x10u, 0xF0u,0x80u,0xF0u,0x10u,0xF0u,
    0xF0u,0x80u,0xF0u,0x90u,0xF0u, 0xF0u,0x10u,0x20u,0x40u,0x40u,
    0xF0u,0x90u,0xF0u,0x90u,0xF0u, 0xF0u,0x90u,0xF0u,0x10u,0xF0u,
    0xF0u,0x90u,0xF0u,0x90u,0x90u, 0xE0u,0x90u,0xE0u,0x90u,0xE0u,
    0xF0u,0x80u,0x80u,0x80u,0xF0u, 0xE0u,0x90u,0x90u,0x90u,0xE0u,
    0xF0u,0x80u,0xF0u,0x80u,0xF0u, 0xF0u,0x80u,0xF0u,0x80u,0x80u
};

static uint8_t nx(uint16_t op) { return (uint8_t)((op >> 8u) & 15u); }
static uint8_t ny(uint16_t op) { return (uint8_t)((op >> 4u) & 15u); }
static uint8_t nn(uint16_t op) { return (uint8_t)(op & 255u); }
static uint16_t nnn(uint16_t op) { return (uint16_t)(op & 4095u); }

static uint32_t random_next(ReaperRetroMachine *m) {
    uint32_t x = m->random_state;
    x ^= x << 13u; x ^= x >> 17u; x ^= x << 5u;
    m->random_state = x == 0u ? 0x6D2B79F5u : x;
    return m->random_state;
}

static void report_state(const ReaperRetroMachine *m, uint32_t count, ReaperRetroRunReport *r) {
    (void)memset(r, 0, sizeof(*r));
    r->abi_version = REAPER_RETRO_ABI_VERSION;
    r->instructions_executed = count;
    r->last_opcode = m->last_opcode;
    r->waiting_for_key = m->waiting_for_key;
    r->halted = m->halted;
    r->fault = m->fault;
}

static ReaperRetroStatus fail(ReaperRetroMachine *m, ReaperRetroStatus s,
                              ReaperRetroRunReport *r, uint32_t count) {
    m->halted = 1u; m->fault = (uint8_t)s; report_state(m, count, r); return s;
}

static ReaperRetroStatus step_pc(ReaperRetroMachine *m) {
    if (m->program_counter > REAPER_RETRO_CHIP8_MEMORY_SIZE - 2u) return REAPER_RETRO_E_PC_RANGE;
    m->program_counter = (uint16_t)(m->program_counter + 2u); return REAPER_RETRO_OK;
}
static ReaperRetroStatus skip_pc(ReaperRetroMachine *m) {
    ReaperRetroStatus s = step_pc(m); return s == REAPER_RETRO_OK ? step_pc(m) : s;
}
static int pressed_key(const ReaperRetroMachine *m) {
    uint8_t i; for (i = 0u; i < 16u; ++i) if (m->keys[i] != 0u) return (int)i;
    return -1;
}

static ReaperRetroStatus draw(ReaperRetroMachine *m, uint8_t xreg, uint8_t yreg, uint8_t rows) {
    uint8_t row, collision = 0u;
    if (m->index_register > REAPER_RETRO_CHIP8_MEMORY_SIZE - (uint16_t)rows) return REAPER_RETRO_E_PC_RANGE;
    for (row = 0u; row < rows; ++row) {
        uint8_t bits = m->memory[m->index_register + row], col;
        uint32_t y = ((uint32_t)m->registers[yreg] + row) % REAPER_RETRO_CHIP8_HEIGHT;
        for (col = 0u; col < 8u; ++col) {
            uint32_t x = ((uint32_t)m->registers[xreg] + col) % REAPER_RETRO_CHIP8_WIDTH;
            uint32_t p = y * REAPER_RETRO_CHIP8_WIDTH + x;
            if (((bits >> (7u - col)) & 1u) != 0u) {
                if (m->pixels[p] != 0u) collision = 1u;
                m->pixels[p] ^= 1u;
            }
        }
    }
    m->registers[15] = collision; return REAPER_RETRO_OK;
}

static ReaperRetroStatus execute_one(ReaperRetroMachine *m, uint8_t *executed) {
    uint16_t at, op, addr; uint8_t x, y, kk, n; ReaperRetroStatus s;
    *executed = 0u;
    if (m->waiting_for_key != 0u) {
        int key = pressed_key(m);
        if (key < 0) return REAPER_RETRO_OK;
        m->registers[m->wait_register] = (uint8_t)key;
        m->program_counter = (uint16_t)(m->wait_instruction_pc + 2u);
        m->waiting_for_key = 0u; m->last_opcode = 0xF00Au;
        m->total_instructions++; *executed = 1u; return REAPER_RETRO_OK;
    }
    if (m->program_counter > REAPER_RETRO_CHIP8_MEMORY_SIZE - 2u) return REAPER_RETRO_E_PC_RANGE;
    at = m->program_counter;
    op = (uint16_t)(((uint16_t)m->memory[at] << 8u) | m->memory[at + 1u]);
    m->last_opcode = op; x = nx(op); y = ny(op); kk = nn(op); n = (uint8_t)(op & 15u); addr = nnn(op);
    s = step_pc(m); if (s != REAPER_RETRO_OK) return s;
    switch (op >> 12u) {
        case 0:
            if (op == 0x00E0u) (void)memset(m->pixels, 0, sizeof(m->pixels));
            else if (op == 0x00EEu) {
                if (m->stack_depth == 0u) return REAPER_RETRO_E_STACK_UNDERFLOW;
                m->stack_depth--; m->program_counter = m->stack[m->stack_depth];
            } else return REAPER_RETRO_E_INVALID_OPCODE;
            break;
        case 1: if (addr > REAPER_RETRO_CHIP8_MEMORY_SIZE - 2u) return REAPER_RETRO_E_PC_RANGE; m->program_counter = addr; break;
        case 2:
            if (m->stack_depth >= RETRO_CHIP8_STACK_CAPACITY) return REAPER_RETRO_E_STACK_OVERFLOW;
            if (addr > REAPER_RETRO_CHIP8_MEMORY_SIZE - 2u) return REAPER_RETRO_E_PC_RANGE;
            m->stack[m->stack_depth++] = m->program_counter; m->program_counter = addr; break;
        case 3: if (m->registers[x] == kk) { s = skip_pc(m); if (s != REAPER_RETRO_OK) return s; } break;
        case 4: if (m->registers[x] != kk) { s = skip_pc(m); if (s != REAPER_RETRO_OK) return s; } break;
        case 5: if (n != 0u) return REAPER_RETRO_E_INVALID_OPCODE; if (m->registers[x] == m->registers[y]) { s = skip_pc(m); if (s != REAPER_RETRO_OK) return s; } break;
        case 6: m->registers[x] = kk; break;
        case 7: m->registers[x] = (uint8_t)(m->registers[x] + kk); break;
        case 8: {
            uint8_t a = m->registers[x], b = m->registers[y]; uint16_t sum;
            switch (n) {
                case 0: m->registers[x] = b; break;
                case 1: m->registers[x] = (uint8_t)(a | b); break;
                case 2: m->registers[x] = (uint8_t)(a & b); break;
                case 3: m->registers[x] = (uint8_t)(a ^ b); break;
                case 4: sum = (uint16_t)a + b; m->registers[15] = (uint8_t)(sum > 255u); m->registers[x] = (uint8_t)sum; break;
                case 5: m->registers[15] = (uint8_t)(a >= b); m->registers[x] = (uint8_t)(a - b); break;
                case 6: m->registers[15] = (uint8_t)(a & 1u); m->registers[x] = (uint8_t)(a >> 1u); break;
                case 7: m->registers[15] = (uint8_t)(b >= a); m->registers[x] = (uint8_t)(b - a); break;
                case 14: m->registers[15] = (uint8_t)((a >> 7u) & 1u); m->registers[x] = (uint8_t)(a << 1u); break;
                default: return REAPER_RETRO_E_INVALID_OPCODE;
            } break;
        }
        case 9: if (n != 0u) return REAPER_RETRO_E_INVALID_OPCODE; if (m->registers[x] != m->registers[y]) { s = skip_pc(m); if (s != REAPER_RETRO_OK) return s; } break;
        case 10: m->index_register = addr; break;
        case 11: { uint32_t target = (uint32_t)addr + m->registers[0]; if (target > REAPER_RETRO_CHIP8_MEMORY_SIZE - 2u) return REAPER_RETRO_E_PC_RANGE; m->program_counter = (uint16_t)target; break; }
        case 12: m->registers[x] = (uint8_t)(random_next(m) & kk); break;
        case 13: s = draw(m, x, y, n); if (s != REAPER_RETRO_OK) return s; break;
        case 14:
            if (kk == 0x9Eu) { if (m->registers[x] < 16u && m->keys[m->registers[x]] != 0u) return skip_pc(m); }
            else if (kk == 0xA1u) { if (m->registers[x] >= 16u || m->keys[m->registers[x]] == 0u) return skip_pc(m); }
            else return REAPER_RETRO_E_INVALID_OPCODE;
            break;
        case 15:
            switch (kk) {
                case 0x07: m->registers[x] = m->delay_timer; break;
                case 0x0A: { int key = pressed_key(m); if (key >= 0) m->registers[x] = (uint8_t)key; else { m->waiting_for_key = 1u; m->wait_register = x; m->wait_instruction_pc = at; m->program_counter = at; return REAPER_RETRO_OK; } break; }
                case 0x15: m->delay_timer = m->registers[x]; break;
                case 0x18: m->sound_timer = m->registers[x]; break;
                case 0x1E: { uint16_t sum = (uint16_t)(m->index_register + m->registers[x]); m->registers[15] = (uint8_t)(sum > 0x0FFFu); m->index_register = (uint16_t)(sum & 0x0FFFu); break; }
                case 0x29: if (m->registers[x] > 15u) return REAPER_RETRO_E_INVALID_OPCODE; m->index_register = (uint16_t)(RETRO_CHIP8_FONT_ADDRESS + (uint16_t)m->registers[x] * 5u); break;
                case 0x33: if (m->index_register > REAPER_RETRO_CHIP8_MEMORY_SIZE - 3u) return REAPER_RETRO_E_PC_RANGE; m->memory[m->index_register] = (uint8_t)(m->registers[x] / 100u); m->memory[m->index_register + 1u] = (uint8_t)((m->registers[x] / 10u) % 10u); m->memory[m->index_register + 2u] = (uint8_t)(m->registers[x] % 10u); break;
                case 0x55: if (m->index_register > REAPER_RETRO_CHIP8_MEMORY_SIZE - ((uint16_t)x + 1u)) return REAPER_RETRO_E_PC_RANGE; (void)memcpy(m->memory + m->index_register, m->registers, (size_t)x + 1u); break;
                case 0x65: if (m->index_register > REAPER_RETRO_CHIP8_MEMORY_SIZE - ((uint16_t)x + 1u)) return REAPER_RETRO_E_PC_RANGE; (void)memcpy(m->registers, m->memory + m->index_register, (size_t)x + 1u); break;
                default: return REAPER_RETRO_E_INVALID_OPCODE;
            } break;
        default: return REAPER_RETRO_E_INVALID_OPCODE;
    }
    m->total_instructions++; *executed = 1u; return REAPER_RETRO_OK;
}

uint32_t reaper_retro_abi_version(void) { return REAPER_RETRO_ABI_VERSION; }
ReaperRetroMachine *reaper_retro_create(uint32_t seed) {
    ReaperRetroMachine *m = (ReaperRetroMachine *)calloc(1u, sizeof(*m));
    if (m == NULL) return NULL;
    (void)reaper_retro_reset(m, seed); return m;
}
void reaper_retro_destroy(ReaperRetroMachine *m) { if (m != NULL) { (void)memset(m, 0, sizeof(*m)); free(m); } }
ReaperRetroStatus reaper_retro_reset(ReaperRetroMachine *m, uint32_t seed) {
    if (m == NULL) return REAPER_RETRO_E_ARGUMENT;
    (void)memset(m, 0, sizeof(*m)); (void)memcpy(m->memory + RETRO_CHIP8_FONT_ADDRESS, chip8_font, sizeof(chip8_font));
    m->program_counter = (uint16_t)REAPER_RETRO_CHIP8_PROGRAM_START; m->random_state = seed == 0u ? 0xA341316Cu : seed;
    return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_load_chip8(ReaperRetroMachine *m, const uint8_t *rom, size_t size) {
    uint32_t seed;
    if (m == NULL || rom == NULL) return REAPER_RETRO_E_ARGUMENT;
    if (size == 0u || size > REAPER_RETRO_CHIP8_MAX_ROM_SIZE) return REAPER_RETRO_E_ROM_SIZE;
    if ((size & 1u) != 0u) return REAPER_RETRO_E_ROM_FORMAT;
    seed = m->random_state; (void)reaper_retro_reset(m, seed);
    (void)memcpy(m->memory + REAPER_RETRO_CHIP8_PROGRAM_START, rom, size); m->loaded = 1u;
    return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_run_cycles(ReaperRetroMachine *m, uint32_t budget, ReaperRetroRunReport *r) {
    uint32_t count = 0u;
    if (m == NULL || r == NULL || budget == 0u) return REAPER_RETRO_E_ARGUMENT;
    if (budget > RETRO_CHIP8_MAX_CYCLE_BUDGET) return REAPER_RETRO_E_STEP_LIMIT;
    if (m->loaded == 0u || m->halted != 0u) { report_state(m, 0u, r); return REAPER_RETRO_E_STATE; }
    while (count < budget) {
        uint8_t did_execute = 0u;
        ReaperRetroStatus s = execute_one(m, &did_execute);
        if (s != REAPER_RETRO_OK) return fail(m, s, r, count);
        if (did_execute == 0u) break;
        count++;
        if (m->waiting_for_key != 0u) break;
    }
    report_state(m, count, r); return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_step(ReaperRetroMachine *m, ReaperRetroRunReport *r) { return reaper_retro_run_cycles(m, 1u, r); }
ReaperRetroStatus reaper_retro_advance_timers(ReaperRetroMachine *m, uint32_t ticks) {
    if (m == NULL) return REAPER_RETRO_E_ARGUMENT;
    if (ticks > RETRO_CHIP8_MAX_CYCLE_BUDGET) return REAPER_RETRO_E_STEP_LIMIT;
    m->delay_timer = ticks >= m->delay_timer ? 0u : (uint8_t)(m->delay_timer - (uint8_t)ticks);
    m->sound_timer = ticks >= m->sound_timer ? 0u : (uint8_t)(m->sound_timer - (uint8_t)ticks);
    return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_set_key(ReaperRetroMachine *m, uint8_t key, uint8_t down) {
    if (m == NULL || key >= 16u || down > 1u) return REAPER_RETRO_E_ARGUMENT;
    m->keys[key] = down; return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_copy_framebuffer(const ReaperRetroMachine *m, uint8_t *pixels, size_t capacity, size_t *written) {
    if (m == NULL || pixels == NULL || written == NULL) return REAPER_RETRO_E_ARGUMENT;
    if (capacity < REAPER_RETRO_CHIP8_PIXELS) { *written = 0u; return REAPER_RETRO_E_BUFFER; }
    (void)memcpy(pixels, m->pixels, sizeof(m->pixels)); *written = REAPER_RETRO_CHIP8_PIXELS; return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_copy_debug_info(const ReaperRetroMachine *m, ReaperRetroDebugInfo *info) {
    if (m == NULL || info == NULL) return REAPER_RETRO_E_ARGUMENT;
    (void)memset(info, 0, sizeof(*info)); info->abi_version = REAPER_RETRO_ABI_VERSION;
    (void)memcpy(info->registers, m->registers, sizeof(m->registers)); info->index_register = m->index_register;
    info->program_counter = m->program_counter; info->stack_depth = m->stack_depth; info->last_opcode = m->last_opcode;
    info->delay_timer = m->delay_timer; info->sound_timer = m->sound_timer; info->waiting_for_key = m->waiting_for_key;
    info->halted = m->halted; info->fault = m->fault; info->total_instructions = m->total_instructions;
    return REAPER_RETRO_OK;
}
ReaperRetroStatus reaper_retro_read_memory(const ReaperRetroMachine *m, uint16_t address, uint8_t *bytes, size_t capacity, size_t requested, size_t *written) {
    size_t start = (size_t)address;
    if (m == NULL || bytes == NULL || written == NULL) return REAPER_RETRO_E_ARGUMENT;
    *written = 0u;
    if (requested > capacity || start > REAPER_RETRO_CHIP8_MEMORY_SIZE || requested > REAPER_RETRO_CHIP8_MEMORY_SIZE - start) return REAPER_RETRO_E_BUFFER;
    (void)memcpy(bytes, m->memory + start, requested); *written = requested; return REAPER_RETRO_OK;
}
const char *reaper_retro_status_name(ReaperRetroStatus s) {
    switch (s) {
        case REAPER_RETRO_OK: return "ok";
        case REAPER_RETRO_E_ARGUMENT: return "invalid argument";
        case REAPER_RETRO_E_ROM_SIZE: return "ROM size is outside the supported range";
        case REAPER_RETRO_E_ROM_FORMAT: return "CHIP-8 ROM must contain complete 16-bit instructions";
        case REAPER_RETRO_E_PC_RANGE: return "program or data address is outside machine memory";
        case REAPER_RETRO_E_STACK_OVERFLOW: return "call stack overflow";
        case REAPER_RETRO_E_STACK_UNDERFLOW: return "return with an empty call stack";
        case REAPER_RETRO_E_INVALID_OPCODE: return "invalid or unsupported CHIP-8 opcode";
        case REAPER_RETRO_E_STEP_LIMIT: return "execution budget exceeds the configured bound";
        case REAPER_RETRO_E_BUFFER: return "destination buffer is too small";
        case REAPER_RETRO_E_STATE: return "machine is not loaded or is halted";
        default: return "unknown Reaper Retro status";
    }
}
