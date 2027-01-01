#ifndef REAPER_RETRO_H
#define REAPER_RETRO_H

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#  if defined(REAPER_RETRO_BUILD)
#    define REAPER_RETRO_API __declspec(dllexport)
#  else
#    define REAPER_RETRO_API __declspec(dllimport)
#  endif
#else
#  define REAPER_RETRO_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_RETRO_ABI_VERSION 1u
#define REAPER_RETRO_CHIP8_WIDTH 64u
#define REAPER_RETRO_CHIP8_HEIGHT 32u
#define REAPER_RETRO_CHIP8_PIXELS (REAPER_RETRO_CHIP8_WIDTH * REAPER_RETRO_CHIP8_HEIGHT)
#define REAPER_RETRO_CHIP8_MEMORY_SIZE 4096u
#define REAPER_RETRO_CHIP8_PROGRAM_START 0x200u
#define REAPER_RETRO_CHIP8_MAX_ROM_SIZE (REAPER_RETRO_CHIP8_MEMORY_SIZE - REAPER_RETRO_CHIP8_PROGRAM_START)
#define REAPER_RETRO_CHIP8_REGISTER_COUNT 16u

typedef enum ReaperRetroStatus {
    REAPER_RETRO_OK = 0,
    REAPER_RETRO_E_ARGUMENT = 1,
    REAPER_RETRO_E_ROM_SIZE = 2,
    REAPER_RETRO_E_ROM_FORMAT = 3,
    REAPER_RETRO_E_PC_RANGE = 4,
    REAPER_RETRO_E_STACK_OVERFLOW = 5,
    REAPER_RETRO_E_STACK_UNDERFLOW = 6,
    REAPER_RETRO_E_INVALID_OPCODE = 7,
    REAPER_RETRO_E_STEP_LIMIT = 8,
    REAPER_RETRO_E_BUFFER = 9,
    REAPER_RETRO_E_STATE = 10
} ReaperRetroStatus;

typedef struct ReaperRetroMachine ReaperRetroMachine;

typedef struct ReaperRetroRunReport {
    uint32_t abi_version;
    uint32_t instructions_executed;
    uint16_t last_opcode;
    uint8_t waiting_for_key;
    uint8_t halted;
    uint8_t fault;
    uint8_t reserved[3];
} ReaperRetroRunReport;

typedef struct ReaperRetroDebugInfo {
    uint32_t abi_version;
    uint8_t registers[REAPER_RETRO_CHIP8_REGISTER_COUNT];
    uint16_t index_register;
    uint16_t program_counter;
    uint16_t stack_depth;
    uint16_t last_opcode;
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t waiting_for_key;
    uint8_t halted;
    uint8_t fault;
    uint8_t reserved[3];
    uint64_t total_instructions;
} ReaperRetroDebugInfo;

REAPER_RETRO_API uint32_t reaper_retro_abi_version(void);
REAPER_RETRO_API ReaperRetroMachine *reaper_retro_create(uint32_t deterministic_seed);
REAPER_RETRO_API void reaper_retro_destroy(ReaperRetroMachine *machine);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_reset(ReaperRetroMachine *machine, uint32_t deterministic_seed);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_load_chip8(ReaperRetroMachine *machine, const uint8_t *rom, size_t rom_size);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_run_cycles(ReaperRetroMachine *machine, uint32_t cycle_budget, ReaperRetroRunReport *report);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_step(ReaperRetroMachine *machine, ReaperRetroRunReport *report);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_advance_timers(ReaperRetroMachine *machine, uint32_t sixty_hz_ticks);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_set_key(ReaperRetroMachine *machine, uint8_t key, uint8_t pressed);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_copy_framebuffer(const ReaperRetroMachine *machine, uint8_t *pixels, size_t capacity, size_t *written);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_copy_debug_info(const ReaperRetroMachine *machine, ReaperRetroDebugInfo *info);
REAPER_RETRO_API ReaperRetroStatus reaper_retro_read_memory(const ReaperRetroMachine *machine, uint16_t address, uint8_t *bytes, size_t capacity, size_t requested, size_t *written);
REAPER_RETRO_API const char *reaper_retro_status_name(ReaperRetroStatus status);

#ifdef __cplusplus
}
#endif

#endif
