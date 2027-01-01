#ifndef REAPER_COMMAND_PALETTE_H
#define REAPER_COMMAND_PALETTE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


#define REAPER_PALETTE_ID_MAX 96u
#define REAPER_PALETTE_ACTION_MAX 512u
#define REAPER_PALETTE_NO_SELECTION SIZE_MAX

typedef enum ReaperPaletteEffect {
    REAPER_PALETTE_EFFECT_PURE = 0,
    REAPER_PALETTE_EFFECT_WORKSPACE,
    REAPER_PALETTE_EFFECT_FILE_READ,
    REAPER_PALETTE_EFFECT_FILE_WRITE,
    REAPER_PALETTE_EFFECT_PROCESS,
    REAPER_PALETTE_EFFECT_NETWORK
} ReaperPaletteEffect;

#define REAPER_PALETTE_CAP_WORKSPACE (UINT64_C(1) << 0)
#define REAPER_PALETTE_CAP_FILE_READ (UINT64_C(1) << 1)
#define REAPER_PALETTE_CAP_FILE_WRITE (UINT64_C(1) << 2)
#define REAPER_PALETTE_CAP_PROCESS (UINT64_C(1) << 3)
#define REAPER_PALETTE_CAP_NETWORK (UINT64_C(1) << 4)
#define REAPER_PALETTE_CAP_ALL (REAPER_PALETTE_CAP_WORKSPACE | \
                                REAPER_PALETTE_CAP_FILE_READ | \
                                REAPER_PALETTE_CAP_FILE_WRITE | \
                                REAPER_PALETTE_CAP_PROCESS | \
                                REAPER_PALETTE_CAP_NETWORK)

/* The host owns the callback and its context. Dispatch does not perform I/O. */
typedef bool (*ReaperPaletteActionHandler)(void *context);

typedef struct ReaperPaletteAction {
    ReaperPaletteCommand command;
    uint64_t required_capabilities;
    ReaperPaletteEffect effect;
    ReaperPaletteActionHandler handler;
    void *context;
} ReaperPaletteAction;

typedef enum ReaperPaletteDispatchStatus {
    REAPER_PALETTE_DISPATCH_OK = 0,
    REAPER_PALETTE_DISPATCH_INVALID_ARGUMENT,
    REAPER_PALETTE_DISPATCH_INVALID_REGISTRY,
    REAPER_PALETTE_DISPATCH_NOT_FOUND,
    REAPER_PALETTE_DISPATCH_AMBIGUOUS,
    REAPER_PALETTE_DISPATCH_CAPABILITY_DENIED,
    REAPER_PALETTE_DISPATCH_HANDLER_FAILED
} ReaperPaletteDispatchStatus;

/* Validate a bounded immutable table before exposing it to the Studio UI. */
bool reaper_palette_action_valid(const ReaperPaletteAction *action);
bool reaper_palette_registry_valid(
    const ReaperPaletteAction *actions,
    size_t action_count
);

/* Exact-ID dispatch with fail-closed permission checks. */
ReaperPaletteDispatchStatus reaper_palette_dispatch(
    const ReaperPaletteAction *actions,
    size_t action_count,
    const char *command_id,
    uint64_t granted_capabilities,
    size_t *selected_index
);

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PALETTE_QUERY_MAX 256u
#define REAPER_PALETTE_FIELD_MAX 192u

/* Local deterministic fallback for a host-provided semantic/SLM intent adapter.
 * This ranks commands only; it never executes commands or loads a model. */
typedef struct {
    const char *id;
    const char *label;
    const char *keywords;
} ReaperPaletteCommand;

typedef struct {
    size_t command_index;
    uint32_t score;
} ReaperPaletteMatch;

/* Returns the number of ranked matches written (at most capacity).
 * Empty/invalid queries or invalid command records return zero. */
size_t reaper_palette_rank(
    const ReaperPaletteCommand *commands,
    size_t command_count,
    const char *query,
    ReaperPaletteMatch *matches,
    size_t capacity
);

#ifdef __cplusplus
}
#endif
#endif
