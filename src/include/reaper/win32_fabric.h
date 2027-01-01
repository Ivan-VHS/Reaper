#ifndef REAPER_WIN32_FABRIC_H
#define REAPER_WIN32_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WIN32_FABRIC_VERSION 1u
#define REAPER_WIN32_FABRIC_MAX_GRAPH_NODES 8192u
#define REAPER_WIN32_FABRIC_MAX_GRAPH_EDGES 65536u

/* Stable L0 identifiers shared with DAK's native compatibility planner. */
typedef enum {
    REAPER_WIN32_INTENT_NONE = 0,
    REAPER_WIN32_INTENT_PROCESS_CREATE = 1,
    REAPER_WIN32_INTENT_THREAD_CREATE,
    REAPER_WIN32_INTENT_PROCESS_TERMINATE,
    REAPER_WIN32_INTENT_SYNCHRONIZATION_WAIT,
    REAPER_WIN32_INTENT_VIRTUAL_MEMORY_ALLOCATE,
    REAPER_WIN32_INTENT_VIRTUAL_MEMORY_FREE,
    REAPER_WIN32_INTENT_HEAP_CREATE,
    REAPER_WIN32_INTENT_HEAP_ALLOCATE,
    REAPER_WIN32_INTENT_FILE_OPEN,
    REAPER_WIN32_INTENT_FILE_TRANSFER,
    REAPER_WIN32_INTENT_DIRECTORY_ENUMERATE,
    REAPER_WIN32_INTENT_REGISTRY_ACCESS,
    REAPER_WIN32_INTENT_GPU_RENDER_SUBMIT,
    REAPER_WIN32_INTENT_DISPLAY_PRESENT,
    REAPER_WIN32_INTENT_GDI_2D_DRAW,
    REAPER_WIN32_INTENT_AUDIO_STREAM_CREATE,
    REAPER_WIN32_INTENT_AUDIO_BUFFER_SUBMIT,
    REAPER_WIN32_INTENT_HID_INPUT_POLL,
    REAPER_WIN32_INTENT_SOCKET_CREATE_AND_BIND,
    REAPER_WIN32_INTENT_NETWORK_TRANSFER,
    REAPER_WIN32_INTENT_COM_OBJECT_ACTIVATE,
    REAPER_WIN32_INTENT_COM_METHOD_INVOKE,
    REAPER_WIN32_INTENT_CRYPTO_OPERATION,
    REAPER_WIN32_INTENT_STRING_CONVERT_ENCODING
} ReaperWin32Intent;

typedef enum {
    REAPER_WIN32_FABRIC_OK = 0,
    REAPER_WIN32_FABRIC_INVALID_ARGUMENT,
    REAPER_WIN32_FABRIC_NO_PROVIDER,
    REAPER_WIN32_FABRIC_GRAPH_DUPLICATE_NODE,
    REAPER_WIN32_FABRIC_GRAPH_UNKNOWN_DEPENDENCY,
    REAPER_WIN32_FABRIC_GRAPH_CYCLE,
    REAPER_WIN32_FABRIC_BUFFER_TOO_SMALL,
    REAPER_WIN32_FABRIC_OUT_OF_MEMORY,
    REAPER_WIN32_FABRIC_RESOURCE_LIMIT
} ReaperWin32FabricStatus;

typedef enum {
    REAPER_WIN32_PACT_NONE = 0,
    REAPER_WIN32_PACT_RAM,
    REAPER_WIN32_PACT_VRAM,
    REAPER_WIN32_PACT_OPEN_FILES,
    REAPER_WIN32_PACT_THREADS,
    REAPER_WIN32_PACT_CPU,
    REAPER_WIN32_PACT_DISK_IO,
    REAPER_WIN32_PACT_NETWORK_EGRESS
} ReaperWin32PactViolation;

typedef struct {
    const char *name;
    uint32_t priority;
    uint64_t intent_mask;
} ReaperWin32Provider;

typedef struct {
    uint32_t id;
    ReaperWin32Intent intent;
    const uint32_t *dependencies;
    uint16_t dependency_count;
} ReaperWin32IggNode;

typedef struct {
    uint64_t ram_bytes;
    uint64_t vram_bytes;
    uint32_t open_files;
    uint32_t threads;
    uint32_t cpu_percent;
    uint64_t disk_io_bytes_per_sec;
    uint64_t network_egress_bytes_per_sec;
} ReaperWin32ResourceUsage;

typedef struct {
    uint64_t max_ram_bytes;
    uint64_t max_vram_bytes;
    uint32_t max_open_files;
    uint32_t max_threads;
    uint32_t max_cpu_percent;
    uint64_t max_disk_io_bytes_per_sec;
    uint64_t max_network_egress_bytes_per_sec;
} ReaperWin32PactLimits;

typedef struct {
    ReaperWin32FabricStatus status;
    uint32_t node_id;
    char message[160];
} ReaperWin32FabricError;

ReaperWin32Intent reaper_win32_intent_for_symbol(const char *dll_name, const char *symbol_name);
const char *reaper_win32_intent_name(ReaperWin32Intent intent);
const char *reaper_win32_fabric_status_name(ReaperWin32FabricStatus status);

/* Priority desc, then smallest capability excess, then lexical provider name. */
ReaperWin32FabricStatus reaper_win32_choose_provider(
    const ReaperWin32Provider *providers,
    size_t provider_count,
    uint64_t required_intents,
    size_t *selected_index
);

/* Stable Kahn ordering. The caller owns order_out with node_count entries. */
ReaperWin32FabricStatus reaper_win32_igg_topological_order(
    const ReaperWin32IggNode *nodes,
    size_t node_count,
    uint32_t *order_out,
    ReaperWin32FabricError *error
);

/* Deterministic little-endian RIGG v1 encoding. This format is not signed. */
ReaperWin32FabricStatus reaper_win32_igg_encode(
    const ReaperWin32IggNode *nodes,
    size_t node_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperWin32FabricError *error
);

ReaperWin32FabricStatus reaper_win32_pact_evaluate(
    const ReaperWin32ResourceUsage *usage,
    const ReaperWin32PactLimits *limits,
    ReaperWin32PactViolation *violation
);

#ifdef __cplusplus
}
#endif

#endif
