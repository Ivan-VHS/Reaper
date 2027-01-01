#include "reaper/platform_runtime.h"

#include <string.h>

typedef struct {
    uint32_t operation;
    uint64_t capability;
    uint32_t handle_kind;
    uint8_t creates_handle;
} ReaperPlatformOperationInfo;

#define INFO(op_, cap_, kind_, creates_) \
    { (uint32_t)(op_), (uint64_t)(cap_), (uint32_t)(kind_), (uint8_t)(creates_) }

static const ReaperPlatformOperationInfo operation_table[] = {
    INFO(REAPER_PLATFORM_OP_CLOCK_MONOTONIC, REAPER_PLATFORM_CAP_CLOCK, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_RTC_READ, REAPER_PLATFORM_CAP_CLOCK, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_FILE_OPEN_READ, REAPER_PLATFORM_CAP_FILESYSTEM_READ, REAPER_PLATFORM_HANDLE_FILE, 1),
    INFO(REAPER_PLATFORM_OP_FILE_OPEN_WRITE, REAPER_PLATFORM_CAP_FILESYSTEM_WRITE, REAPER_PLATFORM_HANDLE_FILE, 1),
    INFO(REAPER_PLATFORM_OP_FILE_READ, REAPER_PLATFORM_CAP_FILESYSTEM_READ, REAPER_PLATFORM_HANDLE_FILE, 0),
    INFO(REAPER_PLATFORM_OP_FILE_WRITE, REAPER_PLATFORM_CAP_FILESYSTEM_WRITE, REAPER_PLATFORM_HANDLE_FILE, 0),
    INFO(REAPER_PLATFORM_OP_PROCESS_SPAWN, REAPER_PLATFORM_CAP_PROCESS, REAPER_PLATFORM_HANDLE_PROCESS, 1),
    INFO(REAPER_PLATFORM_OP_PROCESS_WAIT, REAPER_PLATFORM_CAP_PROCESS, REAPER_PLATFORM_HANDLE_PROCESS, 0),
    INFO(REAPER_PLATFORM_OP_SOCKET_OPEN, REAPER_PLATFORM_CAP_NETWORK, REAPER_PLATFORM_HANDLE_SOCKET, 1),
    INFO(REAPER_PLATFORM_OP_SOCKET_SEND, REAPER_PLATFORM_CAP_NETWORK, REAPER_PLATFORM_HANDLE_SOCKET, 0),
    INFO(REAPER_PLATFORM_OP_SOCKET_RECEIVE, REAPER_PLATFORM_CAP_NETWORK, REAPER_PLATFORM_HANDLE_SOCKET, 0),
    INFO(REAPER_PLATFORM_OP_IPC_OPEN, REAPER_PLATFORM_CAP_IPC, REAPER_PLATFORM_HANDLE_CHANNEL, 1),
    INFO(REAPER_PLATFORM_OP_IPC_SEND, REAPER_PLATFORM_CAP_IPC, REAPER_PLATFORM_HANDLE_CHANNEL, 0),
    INFO(REAPER_PLATFORM_OP_IPC_RECEIVE, REAPER_PLATFORM_CAP_IPC, REAPER_PLATFORM_HANDLE_CHANNEL, 0),
    INFO(REAPER_PLATFORM_OP_MEMORY_MAP, REAPER_PLATFORM_CAP_MEMORY_MAP, REAPER_PLATFORM_HANDLE_MAPPING, 1),
    INFO(REAPER_PLATFORM_OP_MEMORY_UNMAP, REAPER_PLATFORM_CAP_MEMORY_MAP, REAPER_PLATFORM_HANDLE_MAPPING, 0),
    INFO(REAPER_PLATFORM_OP_DEVICE_ENUMERATE, REAPER_PLATFORM_CAP_DEVICE_DISCOVERY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_DEVICE_OPEN, REAPER_PLATFORM_CAP_DEVICE_IO, REAPER_PLATFORM_HANDLE_DEVICE, 1),
    INFO(REAPER_PLATFORM_OP_MMIO_READ, REAPER_PLATFORM_CAP_DEVICE_IO, REAPER_PLATFORM_HANDLE_DEVICE, 0),
    INFO(REAPER_PLATFORM_OP_MMIO_WRITE, REAPER_PLATFORM_CAP_DEVICE_IO, REAPER_PLATFORM_HANDLE_DEVICE, 0),
    INFO(REAPER_PLATFORM_OP_DRIVER_QUERY, REAPER_PLATFORM_CAP_DEVICE_DISCOVERY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_DRIVER_BIND, REAPER_PLATFORM_CAP_DRIVER_ADMIN, REAPER_PLATFORM_HANDLE_DRIVER, 1),
    INFO(REAPER_PLATFORM_OP_DMA_ALLOCATE, REAPER_PLATFORM_CAP_DMA, REAPER_PLATFORM_HANDLE_DMA, 1),
    INFO(REAPER_PLATFORM_OP_DMA_RELEASE, REAPER_PLATFORM_CAP_DMA, REAPER_PLATFORM_HANDLE_DMA, 0),
    INFO(REAPER_PLATFORM_OP_INTERRUPT_SUBSCRIBE, REAPER_PLATFORM_CAP_INTERRUPTS, REAPER_PLATFORM_HANDLE_INTERRUPT, 1),
    INFO(REAPER_PLATFORM_OP_INTERRUPT_WAIT, REAPER_PLATFORM_CAP_INTERRUPTS, REAPER_PLATFORM_HANDLE_INTERRUPT, 0),
    INFO(REAPER_PLATFORM_OP_TASK_SUBMIT, REAPER_PLATFORM_CAP_SCHEDULER, REAPER_PLATFORM_HANDLE_TASK, 1),
    INFO(REAPER_PLATFORM_OP_TASK_CANCEL, REAPER_PLATFORM_CAP_SCHEDULER, REAPER_PLATFORM_HANDLE_TASK, 0),
    INFO(REAPER_PLATFORM_OP_SERVICE_CONTROL, REAPER_PLATFORM_CAP_SERVICES, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_POWER_QUERY, REAPER_PLATFORM_CAP_POWER, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_POWER_REQUEST, REAPER_PLATFORM_CAP_POWER, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_SYSCALL_DISPATCH, REAPER_PLATFORM_CAP_SYSTEM_CALL, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_CONFIG_READ, REAPER_PLATFORM_CAP_SYSTEM_INFO, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_CONFIG_WRITE, REAPER_PLATFORM_CAP_SYSTEM_CONFIG, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_FILESYSTEM_MOUNT, REAPER_PLATFORM_CAP_FILESYSTEM_ADMIN, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_FILESYSTEM_UNMOUNT, REAPER_PLATFORM_CAP_FILESYSTEM_ADMIN, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_GUI_WINDOW_CREATE, REAPER_PLATFORM_CAP_GUI, REAPER_PLATFORM_HANDLE_WINDOW, 1),
    INFO(REAPER_PLATFORM_OP_GUI_EVENT_POLL, REAPER_PLATFORM_CAP_GUI, REAPER_PLATFORM_HANDLE_WINDOW, 0),
    INFO(REAPER_PLATFORM_OP_DISPLAY_QUERY, REAPER_PLATFORM_CAP_DISPLAY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_DISPLAY_SET_MODE, REAPER_PLATFORM_CAP_DISPLAY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_GPU_BUFFER_CREATE, REAPER_PLATFORM_CAP_GPU, REAPER_PLATFORM_HANDLE_GPU_BUFFER, 1),
    INFO(REAPER_PLATFORM_OP_GPU_SUBMIT, REAPER_PLATFORM_CAP_GPU, REAPER_PLATFORM_HANDLE_GPU_BUFFER, 0),
    INFO(REAPER_PLATFORM_OP_SHADER_COMPILE, REAPER_PLATFORM_CAP_GPU, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN, REAPER_PLATFORM_CAP_AUDIO, REAPER_PLATFORM_HANDLE_AUDIO_STREAM, 1),
    INFO(REAPER_PLATFORM_OP_AUDIO_SUBMIT, REAPER_PLATFORM_CAP_AUDIO, REAPER_PLATFORM_HANDLE_AUDIO_STREAM, 0),
    INFO(REAPER_PLATFORM_OP_CRYPTO_HASH, REAPER_PLATFORM_CAP_CRYPTO, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_SIGNATURE_VERIFY, REAPER_PLATFORM_CAP_CRYPTO, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_CLIPBOARD_READ, REAPER_PLATFORM_CAP_CLIPBOARD, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_CLIPBOARD_WRITE, REAPER_PLATFORM_CAP_CLIPBOARD, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_NOTIFY, REAPER_PLATFORM_CAP_NOTIFICATIONS, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_SENSOR_READ, REAPER_PLATFORM_CAP_SENSORS, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_VIDEO_DECODE, REAPER_PLATFORM_CAP_VIDEO, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_TELEMETRY_EMIT, REAPER_PLATFORM_CAP_TELEMETRY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_PROFILE_MARK, REAPER_PLATFORM_CAP_PROFILING, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_VIRTUALIZATION_START, REAPER_PLATFORM_CAP_VIRTUALIZATION, REAPER_PLATFORM_HANDLE_VM, 1),
    INFO(REAPER_PLATFORM_OP_CONTAINER_CREATE, REAPER_PLATFORM_CAP_CONTAINERS, REAPER_PLATFORM_HANDLE_CONTAINER, 1),
    INFO(REAPER_PLATFORM_OP_PACKAGE_INSTALL, REAPER_PLATFORM_CAP_PACKAGES, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_LOG_WRITE, REAPER_PLATFORM_CAP_LOGGING, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_BACKUP_CREATE, REAPER_PLATFORM_CAP_BACKUP, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_ACCESSIBILITY_QUERY, REAPER_PLATFORM_CAP_ACCESSIBILITY, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_BIOMETRIC_AUTH, REAPER_PLATFORM_CAP_BIOMETRICS, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_LIBRARY_LOAD, REAPER_PLATFORM_CAP_DYNAMIC_LIBRARY, REAPER_PLATFORM_HANDLE_MODULE, 1),
    INFO(REAPER_PLATFORM_OP_KERNEL_REGISTER_READ, REAPER_PLATFORM_CAP_KERNEL_INSPECT, REAPER_PLATFORM_HANDLE_NONE, 0),
    INFO(REAPER_PLATFORM_OP_KERNEL_REGISTER_WRITE, REAPER_PLATFORM_CAP_DRIVER_ADMIN, REAPER_PLATFORM_HANDLE_NONE, 0)
};

static void count_add(uint64_t *value, uint64_t amount) {
    if (value == NULL) return;
    if (UINT64_MAX - *value < amount) *value = UINT64_MAX;
    else *value += amount;
}

static const ReaperPlatformOperationInfo *find_operation(uint32_t operation) {
    size_t index;
    for (index = 0u; index < sizeof operation_table / sizeof operation_table[0]; ++index) {
        if (operation_table[index].operation == operation) return &operation_table[index];
    }
    return NULL;
}

static uint64_t make_handle(uint32_t slot, uint32_t generation) {
    return ((uint64_t)generation << 32) | ((uint64_t)slot + UINT64_C(1));
}

static int decode_handle(uint64_t handle, uint32_t *slot, uint32_t *generation) {
    uint32_t low = (uint32_t)(handle & UINT64_C(0xFFFFFFFF));
    uint32_t high = (uint32_t)(handle >> 32);
    if (low == 0u || high == 0u || slot == NULL || generation == NULL) return 0;
    *slot = low - 1u;
    *generation = high;
    return 1;
}

static ReaperPlatformHandleEntry *resolve_handle(
    ReaperPlatformContext *context, uint64_t handle, uint32_t expected_kind) {
    uint32_t slot = 0u;
    uint32_t generation = 0u;
    ReaperPlatformHandleEntry *entry;
    if (!decode_handle(handle, &slot, &generation) || slot >= context->max_handles) return NULL;
    entry = &context->handles[slot];
    if (!entry->active || entry->generation != generation) return NULL;
    if (expected_kind != REAPER_PLATFORM_HANDLE_NONE && entry->kind != expected_kind) return NULL;
    return entry;
}

static ReaperPlatformStatus allocate_handle(
    ReaperPlatformContext *context, uint64_t host_handle, uint64_t capability,
    uint32_t kind, uint64_t *public_handle) {
    uint32_t index;
    if (host_handle == 0u || public_handle == NULL) return REAPER_PLATFORM_HOST_FAILURE;
    for (index = 0u; index < context->max_handles; ++index) {
        ReaperPlatformHandleEntry *entry = &context->handles[index];
        if (!entry->active) {
            uint32_t generation = entry->generation + 1u;
            if (generation == 0u) generation = 1u;
            entry->generation = generation;
            entry->host_handle = host_handle;
            entry->capability = capability;
            entry->kind = kind;
            entry->active = 1u;
            memset(entry->reserved, 0, sizeof entry->reserved);
            *public_handle = make_handle(index, generation);
            return REAPER_PLATFORM_OK;
        }
    }
    return REAPER_PLATFORM_HANDLE_TABLE_FULL;
}

static ReaperPlatformStatus finish_call(
    ReaperPlatformContext *context, ReaperPlatformStatus status) {
    if (context != NULL) {
        context->last_status = status;
        if (status != REAPER_PLATFORM_OK) count_add(&context->calls_failed, UINT64_C(1));
    }
    return status;
}

ReaperPlatformStatus reaper_platform_init(
    ReaperPlatformContext *context, uint64_t capabilities,
    uint32_t max_payload_bytes, uint32_t max_handles,
    ReaperPlatformDispatchFn dispatch, void *userdata) {
    if (context == NULL || dispatch == NULL || max_payload_bytes == 0u ||
        max_payload_bytes > REAPER_PLATFORM_MAX_PAYLOAD || max_handles == 0u ||
        max_handles > REAPER_PLATFORM_MAX_HANDLES) return REAPER_PLATFORM_INVALID_ARGUMENT;
    memset(context, 0, sizeof *context);
    context->abi_version = REAPER_PLATFORM_ABI_VERSION;
    context->struct_size = (uint32_t)sizeof *context;
    context->magic = REAPER_PLATFORM_CONTEXT_MAGIC;
    context->max_payload_bytes = max_payload_bytes;
    context->max_handles = max_handles;
    context->capabilities = capabilities;
    context->dispatch = dispatch;
    context->userdata = userdata;
    context->initialized = 1u;
    context->last_status = REAPER_PLATFORM_OK;
    return REAPER_PLATFORM_OK;
}

ReaperPlatformStatus reaper_platform_call(
    ReaperPlatformContext *context, const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response) {
    const ReaperPlatformOperationInfo *info;
    ReaperPlatformRequest host_request;
    ReaperPlatformResponse host_response;
    ReaperPlatformHandleEntry *entry = NULL;
    ReaperPlatformStatus status;

    if (context == NULL || request == NULL || response == NULL) return REAPER_PLATFORM_INVALID_ARGUMENT;
    if (!context->initialized || context->magic != REAPER_PLATFORM_CONTEXT_MAGIC ||
        context->abi_version != REAPER_PLATFORM_ABI_VERSION ||
        context->struct_size != (uint32_t)sizeof *context) return REAPER_PLATFORM_ABI_MISMATCH;
    if (context->dispatch == NULL) return finish_call(context, REAPER_PLATFORM_HOST_UNAVAILABLE);
    if (request->input_size > context->max_payload_bytes ||
        request->input_size > REAPER_PLATFORM_MAX_PAYLOAD ||
        (request->input_size > 0u && request->input == NULL) ||
        response->output_capacity > context->max_payload_bytes ||
        (response->output_capacity > 0u && response->output == NULL)) {
        return finish_call(context, REAPER_PLATFORM_LIMIT_EXCEEDED);
    }
    info = find_operation(request->operation);
    if (request->operation == (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE) {
        if (request->handle == 0u) return finish_call(context, REAPER_PLATFORM_INVALID_ARGUMENT);
        entry = resolve_handle(context, request->handle, REAPER_PLATFORM_HANDLE_NONE);
        if (entry == NULL) return finish_call(context, REAPER_PLATFORM_STALE_HANDLE);
        if ((context->capabilities & entry->capability) != entry->capability)
            return finish_call(context, REAPER_PLATFORM_PERMISSION_DENIED);
    } else {
        if (info == NULL) return finish_call(context, REAPER_PLATFORM_UNSUPPORTED_OPERATION);
        if ((context->capabilities & info->capability) != info->capability) {
            count_add(&context->calls_denied, UINT64_C(1));
            return finish_call(context, REAPER_PLATFORM_PERMISSION_DENIED);
        }
        if (info->handle_kind != REAPER_PLATFORM_HANDLE_NONE) {
            if (info->creates_handle) {
                if (request->handle != 0u) return finish_call(context, REAPER_PLATFORM_INVALID_ARGUMENT);
            } else {
                entry = resolve_handle(context, request->handle, info->handle_kind);
                if (entry == NULL) return finish_call(context, REAPER_PLATFORM_STALE_HANDLE);
            }
        } else if (request->handle != 0u) {
            return finish_call(context, REAPER_PLATFORM_INVALID_ARGUMENT);
        }
    }

    host_request = *request;
    if (entry != NULL) {
        host_request.handle = entry->host_handle;
        if (request->operation == (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE)
            host_request.arg0 = (uint64_t)entry->kind;
    }
    memset(&host_response, 0, sizeof host_response);
    host_response.output = response->output;
    host_response.output_capacity = response->output_capacity;
    status = context->dispatch(context->userdata, &host_request, &host_response);
    count_add(&context->calls_total, UINT64_C(1));
    count_add(&context->bytes_in, request->input_size);
    if (status != REAPER_PLATFORM_OK) return finish_call(context, status);
    if (host_response.output_size > response->output_capacity) {
        if (info != NULL && info->creates_handle && host_response.value != 0u) {
            ReaperPlatformRequest close_request;
            ReaperPlatformResponse close_response;
            memset(&close_request, 0, sizeof close_request);
            memset(&close_response, 0, sizeof close_response);
            close_request.operation = (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE;
            close_request.handle = host_response.value;
            close_request.arg0 = (uint64_t)info->handle_kind;
            (void)context->dispatch(context->userdata, &close_request, &close_response);
        }
        return finish_call(context, REAPER_PLATFORM_OUTPUT_OVERFLOW);
    }

    response->value = (info != NULL && info->creates_handle) ? 0u : host_response.value;
    response->output_size = host_response.output_size;
    response->flags = host_response.flags;
    response->reserved = 0u;
    count_add(&context->bytes_out, host_response.output_size);

    if (request->operation == (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE ||
        request->operation == (uint32_t)REAPER_PLATFORM_OP_MEMORY_UNMAP ||
        request->operation == (uint32_t)REAPER_PLATFORM_OP_DMA_RELEASE) {
        entry->host_handle = 0u;
        entry->capability = 0u;
        entry->kind = REAPER_PLATFORM_HANDLE_NONE;
        entry->active = 0u;
        response->handle = 0u;
        return finish_call(context, REAPER_PLATFORM_OK);
    }
    if (info != NULL && info->creates_handle) {
        uint64_t public_handle = 0u;
        status = allocate_handle(context, host_response.value, info->capability,
                                 info->handle_kind, &public_handle);
        if (status != REAPER_PLATFORM_OK) {
            ReaperPlatformRequest close_request;
            ReaperPlatformResponse close_response;
            memset(&close_request, 0, sizeof close_request);
            memset(&close_response, 0, sizeof close_response);
            close_request.operation = (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE;
            close_request.handle = host_response.value;
            close_request.arg0 = (uint64_t)info->handle_kind;
            (void)context->dispatch(context->userdata, &close_request, &close_response);
            return finish_call(context, status);
        }
        response->handle = public_handle;
    } else {
        response->handle = 0u;
    }
    return finish_call(context, REAPER_PLATFORM_OK);
}

ReaperPlatformStatus reaper_platform_close(ReaperPlatformContext *context, uint64_t handle) {
    ReaperPlatformRequest request;
    ReaperPlatformResponse response;
    memset(&request, 0, sizeof request);
    memset(&response, 0, sizeof response);
    request.operation = (uint32_t)REAPER_PLATFORM_OP_HANDLE_CLOSE;
    request.handle = handle;
    return reaper_platform_call(context, &request, &response);
}

ReaperPlatformStatus reaper_platform_get_metrics(
    const ReaperPlatformContext *context, ReaperPlatformMetrics *metrics) {
    uint32_t index;
    if (context == NULL || metrics == NULL) return REAPER_PLATFORM_INVALID_ARGUMENT;
    if (!context->initialized || context->magic != REAPER_PLATFORM_CONTEXT_MAGIC ||
        context->abi_version != REAPER_PLATFORM_ABI_VERSION)
        return REAPER_PLATFORM_ABI_MISMATCH;
    memset(metrics, 0, sizeof *metrics);
    metrics->calls_total = context->calls_total;
    metrics->calls_denied = context->calls_denied;
    metrics->calls_failed = context->calls_failed;
    metrics->bytes_in = context->bytes_in;
    metrics->bytes_out = context->bytes_out;
    metrics->last_status = context->last_status;
    for (index = 0u; index < context->max_handles; ++index) {
        if (context->handles[index].active) ++metrics->open_handles;
    }
    return REAPER_PLATFORM_OK;
}

const char *reaper_platform_status_name(ReaperPlatformStatus status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "abi-mismatch", "permission-denied",
        "host-unavailable", "limit-exceeded", "stale-handle", "handle-table-full",
        "host-failure", "output-overflow", "unsupported-operation"
    };
    if ((unsigned int)status >= sizeof names / sizeof names[0]) return "unknown-status";
    return names[(unsigned int)status];
}

const char *reaper_platform_operation_name(uint32_t operation) {
    static const struct { uint32_t id; const char *name; } names[] = {
        { REAPER_PLATFORM_OP_CLOCK_MONOTONIC, "clock.monotonic" },
        { REAPER_PLATFORM_OP_RTC_READ, "clock.rtc.read" },
        { REAPER_PLATFORM_OP_FILE_OPEN_READ, "filesystem.open_read" },
        { REAPER_PLATFORM_OP_FILE_OPEN_WRITE, "filesystem.open_write" },
        { REAPER_PLATFORM_OP_FILE_READ, "filesystem.read" },
        { REAPER_PLATFORM_OP_FILE_WRITE, "filesystem.write" },
        { REAPER_PLATFORM_OP_HANDLE_CLOSE, "handle.close" },
        { REAPER_PLATFORM_OP_PROCESS_SPAWN, "process.spawn" },
        { REAPER_PLATFORM_OP_PROCESS_WAIT, "process.wait" },
        { REAPER_PLATFORM_OP_SOCKET_OPEN, "network.socket_open" },
        { REAPER_PLATFORM_OP_SOCKET_SEND, "network.send" },
        { REAPER_PLATFORM_OP_SOCKET_RECEIVE, "network.receive" },
        { REAPER_PLATFORM_OP_IPC_OPEN, "ipc.open" },
        { REAPER_PLATFORM_OP_IPC_SEND, "ipc.send" },
        { REAPER_PLATFORM_OP_IPC_RECEIVE, "ipc.receive" },
        { REAPER_PLATFORM_OP_MEMORY_MAP, "memory.map" },
        { REAPER_PLATFORM_OP_MEMORY_UNMAP, "memory.unmap" },
        { REAPER_PLATFORM_OP_DEVICE_ENUMERATE, "device.enumerate" },
        { REAPER_PLATFORM_OP_DEVICE_OPEN, "device.open" },
        { REAPER_PLATFORM_OP_MMIO_READ, "device.mmio_read" },
        { REAPER_PLATFORM_OP_MMIO_WRITE, "device.mmio_write" },
        { REAPER_PLATFORM_OP_DRIVER_QUERY, "driver.query" },
        { REAPER_PLATFORM_OP_DRIVER_BIND, "driver.bind" },
        { REAPER_PLATFORM_OP_DMA_ALLOCATE, "device.dma_allocate" },
        { REAPER_PLATFORM_OP_DMA_RELEASE, "device.dma_release" },
        { REAPER_PLATFORM_OP_INTERRUPT_SUBSCRIBE, "interrupt.subscribe" },
        { REAPER_PLATFORM_OP_INTERRUPT_WAIT, "interrupt.wait" },
        { REAPER_PLATFORM_OP_TASK_SUBMIT, "scheduler.submit" },
        { REAPER_PLATFORM_OP_TASK_CANCEL, "scheduler.cancel" },
        { REAPER_PLATFORM_OP_SERVICE_CONTROL, "service.control" },
        { REAPER_PLATFORM_OP_POWER_QUERY, "power.query" },
        { REAPER_PLATFORM_OP_POWER_REQUEST, "power.request" },
        { REAPER_PLATFORM_OP_SYSCALL_DISPATCH, "kernel.syscall" },
        { REAPER_PLATFORM_OP_CONFIG_READ, "system.config_read" },
        { REAPER_PLATFORM_OP_CONFIG_WRITE, "system.config_write" },
        { REAPER_PLATFORM_OP_FILESYSTEM_MOUNT, "filesystem.mount" },
        { REAPER_PLATFORM_OP_FILESYSTEM_UNMOUNT, "filesystem.unmount" },
        { REAPER_PLATFORM_OP_GUI_WINDOW_CREATE, "gui.window_create" },
        { REAPER_PLATFORM_OP_GUI_EVENT_POLL, "gui.event_poll" },
        { REAPER_PLATFORM_OP_DISPLAY_QUERY, "display.query" },
        { REAPER_PLATFORM_OP_DISPLAY_SET_MODE, "display.set_mode" },
        { REAPER_PLATFORM_OP_GPU_BUFFER_CREATE, "gpu.buffer_create" },
        { REAPER_PLATFORM_OP_GPU_SUBMIT, "gpu.submit" },
        { REAPER_PLATFORM_OP_SHADER_COMPILE, "gpu.shader_compile" },
        { REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN, "audio.stream_open" },
        { REAPER_PLATFORM_OP_AUDIO_SUBMIT, "audio.submit" },
        { REAPER_PLATFORM_OP_CRYPTO_HASH, "crypto.hash" },
        { REAPER_PLATFORM_OP_SIGNATURE_VERIFY, "crypto.signature_verify" },
        { REAPER_PLATFORM_OP_CLIPBOARD_READ, "desktop.clipboard_read" },
        { REAPER_PLATFORM_OP_CLIPBOARD_WRITE, "desktop.clipboard_write" },
        { REAPER_PLATFORM_OP_NOTIFY, "desktop.notify" },
        { REAPER_PLATFORM_OP_SENSOR_READ, "device.sensor_read" },
        { REAPER_PLATFORM_OP_VIDEO_DECODE, "media.video_decode" },
        { REAPER_PLATFORM_OP_TELEMETRY_EMIT, "runtime.telemetry_emit" },
        { REAPER_PLATFORM_OP_PROFILE_MARK, "runtime.profile_mark" },
        { REAPER_PLATFORM_OP_VIRTUALIZATION_START, "virtualization.start" },
        { REAPER_PLATFORM_OP_CONTAINER_CREATE, "container.create" },
        { REAPER_PLATFORM_OP_PACKAGE_INSTALL, "package.install" },
        { REAPER_PLATFORM_OP_LOG_WRITE, "system.log_write" },
        { REAPER_PLATFORM_OP_BACKUP_CREATE, "storage.backup_create" },
        { REAPER_PLATFORM_OP_ACCESSIBILITY_QUERY, "desktop.accessibility_query" },
        { REAPER_PLATFORM_OP_BIOMETRIC_AUTH, "security.biometric_auth" },
        { REAPER_PLATFORM_OP_LIBRARY_LOAD, "runtime.library_load" },
        { REAPER_PLATFORM_OP_KERNEL_REGISTER_READ, "kernel.register_read" },
        { REAPER_PLATFORM_OP_KERNEL_REGISTER_WRITE, "kernel.register_write" }
    };
    size_t index;
    for (index = 0u; index < sizeof names / sizeof names[0]; ++index) {
        if (names[index].id == operation) return names[index].name;
    }
    return "unknown-operation";
}
