#include "reaper/win32_fabric.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *dll;
    const char *symbol;
    ReaperWin32Intent intent;
} SymbolEntry;

typedef struct {
    uint32_t id;
    size_t index;
} IdEntry;

/* Deliberately bounded seed catalog; unknown imports fail closed. */
static const SymbolEntry symbol_catalog[] = {
    {"kernel32.dll", "CreateProcessW", REAPER_WIN32_INTENT_PROCESS_CREATE},
    {"kernel32.dll", "CreateProcessA", REAPER_WIN32_INTENT_PROCESS_CREATE},
    {"ntdll.dll", "NtCreateUserProcess", REAPER_WIN32_INTENT_PROCESS_CREATE},
    {"kernel32.dll", "CreateThread", REAPER_WIN32_INTENT_THREAD_CREATE},
    {"ntdll.dll", "NtCreateThreadEx", REAPER_WIN32_INTENT_THREAD_CREATE},
    {"kernel32.dll", "TerminateProcess", REAPER_WIN32_INTENT_PROCESS_TERMINATE},
    {"ntdll.dll", "NtTerminateProcess", REAPER_WIN32_INTENT_PROCESS_TERMINATE},
    {"kernel32.dll", "WaitForSingleObject", REAPER_WIN32_INTENT_SYNCHRONIZATION_WAIT},
    {"kernel32.dll", "WaitForMultipleObjects", REAPER_WIN32_INTENT_SYNCHRONIZATION_WAIT},
    {"ntdll.dll", "NtWaitForMultipleObjects", REAPER_WIN32_INTENT_SYNCHRONIZATION_WAIT},
    {"kernel32.dll", "VirtualAlloc", REAPER_WIN32_INTENT_VIRTUAL_MEMORY_ALLOCATE},
    {"kernel32.dll", "VirtualAllocEx", REAPER_WIN32_INTENT_VIRTUAL_MEMORY_ALLOCATE},
    {"ntdll.dll", "NtAllocateVirtualMemory", REAPER_WIN32_INTENT_VIRTUAL_MEMORY_ALLOCATE},
    {"kernel32.dll", "VirtualFree", REAPER_WIN32_INTENT_VIRTUAL_MEMORY_FREE},
    {"ntdll.dll", "NtFreeVirtualMemory", REAPER_WIN32_INTENT_VIRTUAL_MEMORY_FREE},
    {"kernel32.dll", "HeapCreate", REAPER_WIN32_INTENT_HEAP_CREATE},
    {"ntdll.dll", "RtlCreateHeap", REAPER_WIN32_INTENT_HEAP_CREATE},
    {"kernel32.dll", "HeapAlloc", REAPER_WIN32_INTENT_HEAP_ALLOCATE},
    {"ntdll.dll", "RtlAllocateHeap", REAPER_WIN32_INTENT_HEAP_ALLOCATE},
    {"kernel32.dll", "CreateFileW", REAPER_WIN32_INTENT_FILE_OPEN},
    {"kernel32.dll", "CreateFileA", REAPER_WIN32_INTENT_FILE_OPEN},
    {"kernel32.dll", "ReadFile", REAPER_WIN32_INTENT_FILE_TRANSFER},
    {"kernel32.dll", "WriteFile", REAPER_WIN32_INTENT_FILE_TRANSFER},
    {"kernel32.dll", "FindFirstFileW", REAPER_WIN32_INTENT_DIRECTORY_ENUMERATE},
    {"kernel32.dll", "FindNextFileW", REAPER_WIN32_INTENT_DIRECTORY_ENUMERATE},
    {"advapi32.dll", "RegOpenKeyExW", REAPER_WIN32_INTENT_REGISTRY_ACCESS},
    {"advapi32.dll", "RegQueryValueExW", REAPER_WIN32_INTENT_REGISTRY_ACCESS},
    {"advapi32.dll", "RegSetValueExW", REAPER_WIN32_INTENT_REGISTRY_ACCESS},
    {"gdi32.dll", "BitBlt", REAPER_WIN32_INTENT_GDI_2D_DRAW},
    {"gdi32.dll", "TextOutW", REAPER_WIN32_INTENT_GDI_2D_DRAW},
    {"gdi32.dll", "Rectangle", REAPER_WIN32_INTENT_GDI_2D_DRAW},
    {"d3d11.dll", "D3D11CreateDeviceAndSwapChain", REAPER_WIN32_INTENT_GPU_RENDER_SUBMIT},
    {"d3d11.dll", "D3D11CreateDevice", REAPER_WIN32_INTENT_GPU_RENDER_SUBMIT},
    {"dxgi.dll", "Present", REAPER_WIN32_INTENT_DISPLAY_PRESENT},
    {"xinput1_3.dll", "XInputGetState", REAPER_WIN32_INTENT_HID_INPUT_POLL},
    {"xinput1_4.dll", "XInputGetState", REAPER_WIN32_INTENT_HID_INPUT_POLL},
    {"ole32.dll", "CoCreateInstance", REAPER_WIN32_INTENT_COM_OBJECT_ACTIVATE},
    {"ws2_32.dll", "socket", REAPER_WIN32_INTENT_SOCKET_CREATE_AND_BIND},
    {"ws2_32.dll", "WSASocketW", REAPER_WIN32_INTENT_SOCKET_CREATE_AND_BIND},
    {"ws2_32.dll", "send", REAPER_WIN32_INTENT_NETWORK_TRANSFER},
    {"ws2_32.dll", "recv", REAPER_WIN32_INTENT_NETWORK_TRANSFER},
    {"ws2_32.dll", "WSASend", REAPER_WIN32_INTENT_NETWORK_TRANSFER},
    {"ws2_32.dll", "WSARecv", REAPER_WIN32_INTENT_NETWORK_TRANSFER},
    {"bcrypt.dll", "BCryptEncrypt", REAPER_WIN32_INTENT_CRYPTO_OPERATION},
    {"bcrypt.dll", "BCryptDecrypt", REAPER_WIN32_INTENT_CRYPTO_OPERATION},
    {"kernel32.dll", "MultiByteToWideChar", REAPER_WIN32_INTENT_STRING_CONVERT_ENCODING},
    {"kernel32.dll", "WideCharToMultiByte", REAPER_WIN32_INTENT_STRING_CONVERT_ENCODING}
};

static int ascii_case_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    while (*left != '\0' && *right != '\0') {
        unsigned char a = (unsigned char)*left;
        unsigned char b = (unsigned char)*right;
        if (a >= (unsigned char)'A' && a <= (unsigned char)'Z') a = (unsigned char)(a + ('a' - 'A'));
        if (b >= (unsigned char)'A' && b <= (unsigned char)'Z') b = (unsigned char)(b + ('a' - 'A'));
        if (a != b) return 0;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static void set_error(ReaperWin32FabricError *error,
                      ReaperWin32FabricStatus status,
                      uint32_t node_id,
                      const char *message) {
    if (error == NULL) return;
    error->status = status;
    error->node_id = node_id;
    (void)snprintf(error->message, sizeof error->message, "%s", message != NULL ? message : "");
}

ReaperWin32Intent reaper_win32_intent_for_symbol(const char *dll_name,
                                                  const char *symbol_name) {
    size_t i;
    if (dll_name == NULL || symbol_name == NULL) return REAPER_WIN32_INTENT_NONE;
    for (i = 0u; i < sizeof symbol_catalog / sizeof symbol_catalog[0]; ++i) {
        if (ascii_case_equal(dll_name, symbol_catalog[i].dll) &&
            ascii_case_equal(symbol_name, symbol_catalog[i].symbol)) {
            return symbol_catalog[i].intent;
        }
    }
    return REAPER_WIN32_INTENT_NONE;
}

const char *reaper_win32_intent_name(ReaperWin32Intent intent) {
    static const char *const names[] = {
        "none", "process_create", "thread_create", "process_terminate",
        "synchronization_wait", "virtual_memory_allocate", "virtual_memory_free",
        "heap_create", "heap_allocate", "file_open", "file_transfer",
        "directory_enumerate", "registry_access", "gpu_render_submit",
        "display_present", "gdi_2d_draw", "audio_stream_create",
        "audio_buffer_submit", "hid_input_poll", "socket_create_and_bind",
        "network_transfer", "com_object_activate", "com_method_invoke",
        "crypto_operation", "string_convert_encoding"
    };
    const unsigned value = (unsigned)intent;
    if (value >= (unsigned)(sizeof names / sizeof names[0])) return "unknown";
    return names[value];
}

const char *reaper_win32_fabric_status_name(ReaperWin32FabricStatus status) {
    switch (status) {
    case REAPER_WIN32_FABRIC_OK: return "ok";
    case REAPER_WIN32_FABRIC_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_WIN32_FABRIC_NO_PROVIDER: return "no_provider";
    case REAPER_WIN32_FABRIC_GRAPH_DUPLICATE_NODE: return "duplicate_node";
    case REAPER_WIN32_FABRIC_GRAPH_UNKNOWN_DEPENDENCY: return "unknown_dependency";
    case REAPER_WIN32_FABRIC_GRAPH_CYCLE: return "graph_cycle";
    case REAPER_WIN32_FABRIC_BUFFER_TOO_SMALL: return "buffer_too_small";
    case REAPER_WIN32_FABRIC_OUT_OF_MEMORY: return "out_of_memory";
    case REAPER_WIN32_FABRIC_RESOURCE_LIMIT: return "resource_limit";
    default: return "unknown";
    }
}

static unsigned count_bits(uint64_t value) {
    unsigned count = 0u;
    while (value != 0u) {
        value &= value - UINT64_C(1);
        ++count;
    }
    return count;
}

ReaperWin32FabricStatus reaper_win32_choose_provider(
    const ReaperWin32Provider *providers,
    size_t provider_count,
    uint64_t required_intents,
    size_t *selected_index
) {
    size_t best = SIZE_MAX;
    unsigned best_extra = UINT32_MAX;
    size_t i;
    if ((provider_count != 0u && providers == NULL) || selected_index == NULL) {
        return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
    }
    *selected_index = SIZE_MAX;
    for (i = 0u; i < provider_count; ++i) {
        const uint64_t covered = providers[i].intent_mask;
        unsigned extra;
        if (providers[i].name == NULL || (covered & required_intents) != required_intents) continue;
        extra = count_bits(covered & ~required_intents);
        if (best == SIZE_MAX || providers[i].priority > providers[best].priority ||
            (providers[i].priority == providers[best].priority && extra < best_extra) ||
            (providers[i].priority == providers[best].priority && extra == best_extra &&
             strcmp(providers[i].name, providers[best].name) < 0)) {
            best = i;
            best_extra = extra;
        }
    }
    if (best == SIZE_MAX) return REAPER_WIN32_FABRIC_NO_PROVIDER;
    *selected_index = best;
    return REAPER_WIN32_FABRIC_OK;
}

static int id_entry_compare(const void *left, const void *right) {
    const IdEntry *a = (const IdEntry *)left;
    const IdEntry *b = (const IdEntry *)right;
    if (a->id < b->id) return -1;
    if (a->id > b->id) return 1;
    return 0;
}

static size_t find_id(const IdEntry *entries, size_t count, uint32_t id) {
    size_t low = 0u;
    size_t high = count;
    while (low < high) {
        const size_t middle = low + (high - low) / 2u;
        if (entries[middle].id == id) return entries[middle].index;
        if (entries[middle].id < id) low = middle + 1u;
        else high = middle;
    }
    return SIZE_MAX;
}

static int heap_less(size_t left, size_t right, const ReaperWin32IggNode *nodes) {
    if (nodes[left].id != nodes[right].id) return nodes[left].id < nodes[right].id;
    return left < right;
}

static void heap_push(size_t *heap, size_t *heap_count, size_t value,
                      const ReaperWin32IggNode *nodes) {
    size_t position = (*heap_count)++;
    while (position > 0u) {
        const size_t parent = (position - 1u) / 2u;
        if (!heap_less(value, heap[parent], nodes)) break;
        heap[position] = heap[parent];
        position = parent;
    }
    heap[position] = value;
}

static size_t heap_pop(size_t *heap, size_t *heap_count,
                       const ReaperWin32IggNode *nodes) {
    const size_t result = heap[0];
    const size_t last = heap[--(*heap_count)];
    size_t position = 0u;
    while (position * 2u + 1u < *heap_count) {
        size_t child = position * 2u + 1u;
        if (child + 1u < *heap_count && heap_less(heap[child + 1u], heap[child], nodes)) ++child;
        if (!heap_less(heap[child], last, nodes)) break;
        heap[position] = heap[child];
        position = child;
    }
    if (*heap_count != 0u) heap[position] = last;
    return result;
}

ReaperWin32FabricStatus reaper_win32_igg_topological_order(
    const ReaperWin32IggNode *nodes,
    size_t node_count,
    uint32_t *order_out,
    ReaperWin32FabricError *error
) {
    IdEntry *ids = NULL;
    uint32_t *indegree = NULL;
    size_t *offsets = NULL;
    size_t *cursor = NULL;
    size_t *heap = NULL;
    size_t *edges = NULL;
    size_t total_edges = 0u;
    size_t heap_count = 0u;
    size_t processed = 0u;
    size_t i;
    ReaperWin32FabricStatus result = REAPER_WIN32_FABRIC_OK;

    if (error != NULL) memset(error, 0, sizeof *error);
    if ((node_count != 0u && (nodes == NULL || order_out == NULL)) ||
        node_count > REAPER_WIN32_FABRIC_MAX_GRAPH_NODES) {
        set_error(error, REAPER_WIN32_FABRIC_INVALID_ARGUMENT, 0u, "invalid graph storage or node count");
        return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
    }
    if (node_count == 0u) return REAPER_WIN32_FABRIC_OK;

    ids = (IdEntry *)malloc(node_count * sizeof *ids);
    indegree = (uint32_t *)calloc(node_count, sizeof *indegree);
    offsets = (size_t *)calloc(node_count + 1u, sizeof *offsets);
    cursor = (size_t *)calloc(node_count, sizeof *cursor);
    heap = (size_t *)malloc(node_count * sizeof *heap);
    if (ids == NULL || indegree == NULL || offsets == NULL || cursor == NULL || heap == NULL) {
        result = REAPER_WIN32_FABRIC_OUT_OF_MEMORY;
        set_error(error, result, 0u, "cannot allocate graph verification workspace");
        goto cleanup;
    }

    for (i = 0u; i < node_count; ++i) {
        ids[i].id = nodes[i].id;
        ids[i].index = i;
        if (nodes[i].intent <= REAPER_WIN32_INTENT_NONE ||
            nodes[i].intent > REAPER_WIN32_INTENT_STRING_CONVERT_ENCODING ||
            (nodes[i].dependency_count != 0u && nodes[i].dependencies == NULL)) {
            result = REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
            set_error(error, result, nodes[i].id, "node has invalid intent or dependency storage");
            goto cleanup;
        }
        if ((size_t)nodes[i].dependency_count >
            (size_t)REAPER_WIN32_FABRIC_MAX_GRAPH_EDGES - total_edges) {
            result = REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
            set_error(error, result, nodes[i].id, "graph exceeds the 65,536-edge safety bound");
            goto cleanup;
        }
        total_edges += nodes[i].dependency_count;
    }

    qsort(ids, node_count, sizeof *ids, id_entry_compare);
    for (i = 1u; i < node_count; ++i) {
        if (ids[i - 1u].id == ids[i].id) {
            result = REAPER_WIN32_FABRIC_GRAPH_DUPLICATE_NODE;
            set_error(error, result, ids[i].id, "duplicate graph node id");
            goto cleanup;
        }
    }

    if (total_edges > SIZE_MAX / sizeof *edges) {
        result = REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
        set_error(error, result, 0u, "graph edge workspace size overflows size_t");
        goto cleanup;
    }
    edges = total_edges == 0u ? NULL : (size_t *)malloc(total_edges * sizeof *edges);
    if (total_edges != 0u && edges == NULL) {
        result = REAPER_WIN32_FABRIC_OUT_OF_MEMORY;
        set_error(error, result, 0u, "cannot allocate graph edge workspace");
        goto cleanup;
    }

    for (i = 0u; i < node_count; ++i) {
        size_t j;
        indegree[i] = nodes[i].dependency_count;
        for (j = 0u; j < nodes[i].dependency_count; ++j) {
            const size_t dependency_index = find_id(ids, node_count, nodes[i].dependencies[j]);
            if (dependency_index == SIZE_MAX) {
                result = REAPER_WIN32_FABRIC_GRAPH_UNKNOWN_DEPENDENCY;
                set_error(error, result, nodes[i].id, "graph edge references an unknown dependency id");
                goto cleanup;
            }
            if (dependency_index == i) {
                result = REAPER_WIN32_FABRIC_GRAPH_CYCLE;
                set_error(error, result, nodes[i].id, "graph node depends on itself");
                goto cleanup;
            }
            ++offsets[dependency_index + 1u];
        }
    }

    for (i = 1u; i <= node_count; ++i) offsets[i] += offsets[i - 1u];
    memcpy(cursor, offsets, node_count * sizeof *cursor);
    for (i = 0u; i < node_count; ++i) {
        size_t j;
        for (j = 0u; j < nodes[i].dependency_count; ++j) {
            const size_t dependency_index = find_id(ids, node_count, nodes[i].dependencies[j]);
            edges[cursor[dependency_index]++] = i;
        }
    }

    for (i = 0u; i < node_count; ++i) {
        if (indegree[i] == 0u) heap_push(heap, &heap_count, i, nodes);
    }
    while (heap_count != 0u) {
        const size_t current = heap_pop(heap, &heap_count, nodes);
        size_t edge;
        order_out[processed++] = nodes[current].id;
        for (edge = offsets[current]; edge < offsets[current + 1u]; ++edge) {
            const size_t dependent = edges[edge];
            if (indegree[dependent] == 0u) {
                result = REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
                set_error(error, result, nodes[dependent].id, "inconsistent graph indegree");
                goto cleanup;
            }
            --indegree[dependent];
            if (indegree[dependent] == 0u) heap_push(heap, &heap_count, dependent, nodes);
        }
    }
    if (processed != node_count) {
        result = REAPER_WIN32_FABRIC_GRAPH_CYCLE;
        set_error(error, result, 0u, "intent dependency graph contains a cycle");
    }

cleanup:
    free(edges);
    free(heap);
    free(cursor);
    free(offsets);
    free(indegree);
    free(ids);
    return result;
}

static void write_u16(uint8_t *output, size_t offset, uint16_t value) {
    output[offset] = (uint8_t)(value & UINT16_C(0xff));
    output[offset + 1u] = (uint8_t)(value >> 8u);
}

static void write_u32(uint8_t *output, size_t offset, uint32_t value) {
    output[offset] = (uint8_t)(value & UINT32_C(0xff));
    output[offset + 1u] = (uint8_t)((value >> 8u) & UINT32_C(0xff));
    output[offset + 2u] = (uint8_t)((value >> 16u) & UINT32_C(0xff));
    output[offset + 3u] = (uint8_t)(value >> 24u);
}

ReaperWin32FabricStatus reaper_win32_igg_encode(
    const ReaperWin32IggNode *nodes,
    size_t node_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperWin32FabricError *error
) {
    uint32_t *order = NULL;
    size_t required = 12u;
    size_t cursor = 12u;
    size_t i;
    ReaperWin32FabricStatus status;
    if (output_size != NULL) *output_size = 0u;
    if (node_count > REAPER_WIN32_FABRIC_MAX_GRAPH_NODES ||
        (node_count != 0u && nodes == NULL) || output == NULL || output_size == NULL) {
        set_error(error, REAPER_WIN32_FABRIC_INVALID_ARGUMENT, 0u, "invalid IGG encoder arguments");
        return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
    }
    for (i = 0u; i < node_count; ++i) {
        const size_t dependency_bytes = (size_t)nodes[i].dependency_count * 4u;
        if (required > SIZE_MAX - 8u - dependency_bytes) {
            set_error(error, REAPER_WIN32_FABRIC_INVALID_ARGUMENT, nodes[i].id, "encoded graph size overflows size_t");
            return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
        }
        required += 8u + dependency_bytes;
    }
    *output_size = required;
    if (output_capacity < required) {
        set_error(error, REAPER_WIN32_FABRIC_BUFFER_TOO_SMALL, 0u, "output buffer is smaller than the encoded graph");
        return REAPER_WIN32_FABRIC_BUFFER_TOO_SMALL;
    }
    order = node_count == 0u ? NULL : (uint32_t *)malloc(node_count * sizeof *order);
    if (node_count != 0u && order == NULL) {
        set_error(error, REAPER_WIN32_FABRIC_OUT_OF_MEMORY, 0u, "cannot allocate topological order");
        return REAPER_WIN32_FABRIC_OUT_OF_MEMORY;
    }
    status = reaper_win32_igg_topological_order(nodes, node_count, order, error);
    if (status != REAPER_WIN32_FABRIC_OK) {
        free(order);
        return status;
    }
    output[0] = 'R'; output[1] = 'I'; output[2] = 'G'; output[3] = 'G';
    write_u16(output, 4u, (uint16_t)REAPER_WIN32_FABRIC_VERSION);
    write_u16(output, 6u, UINT16_C(12));
    write_u32(output, 8u, (uint32_t)node_count);
    for (i = 0u; i < node_count; ++i) {
        size_t node_index = SIZE_MAX;
        size_t j;
        for (j = 0u; j < node_count; ++j) {
            if (nodes[j].id == order[i]) { node_index = j; break; }
        }
        if (node_index == SIZE_MAX) {
            const uint32_t unknown_id = order[i];
            free(order);
            set_error(error, REAPER_WIN32_FABRIC_INVALID_ARGUMENT, unknown_id, "topological order returned an unknown node");
            return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
        }
        write_u32(output, cursor, nodes[node_index].id);
        write_u16(output, cursor + 4u, (uint16_t)nodes[node_index].intent);
        write_u16(output, cursor + 6u, nodes[node_index].dependency_count);
        cursor += 8u;
        for (j = 0u; j < nodes[node_index].dependency_count; ++j) {
            write_u32(output, cursor, nodes[node_index].dependencies[j]);
            cursor += 4u;
        }
    }
    free(order);
    return REAPER_WIN32_FABRIC_OK;
}

ReaperWin32FabricStatus reaper_win32_pact_evaluate(
    const ReaperWin32ResourceUsage *usage,
    const ReaperWin32PactLimits *limits,
    ReaperWin32PactViolation *violation
) {
    if (usage == NULL || limits == NULL || violation == NULL ||
        usage->cpu_percent > 100u || limits->max_cpu_percent > 100u) {
        return REAPER_WIN32_FABRIC_INVALID_ARGUMENT;
    }
    *violation = REAPER_WIN32_PACT_NONE;
    if (usage->ram_bytes > limits->max_ram_bytes) *violation = REAPER_WIN32_PACT_RAM;
    else if (usage->vram_bytes > limits->max_vram_bytes) *violation = REAPER_WIN32_PACT_VRAM;
    else if (usage->open_files > limits->max_open_files) *violation = REAPER_WIN32_PACT_OPEN_FILES;
    else if (usage->threads > limits->max_threads) *violation = REAPER_WIN32_PACT_THREADS;
    else if (usage->cpu_percent > limits->max_cpu_percent) *violation = REAPER_WIN32_PACT_CPU;
    else if (usage->disk_io_bytes_per_sec > limits->max_disk_io_bytes_per_sec) *violation = REAPER_WIN32_PACT_DISK_IO;
    else if (usage->network_egress_bytes_per_sec > limits->max_network_egress_bytes_per_sec) *violation = REAPER_WIN32_PACT_NETWORK_EGRESS;
    return *violation == REAPER_WIN32_PACT_NONE ? REAPER_WIN32_FABRIC_OK : REAPER_WIN32_FABRIC_RESOURCE_LIMIT;
}
