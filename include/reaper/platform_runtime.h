#ifndef REAPER_PLATFORM_RUNTIME_H
#define REAPER_PLATFORM_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PLATFORM_ABI_VERSION 1u
#define REAPER_PLATFORM_MAX_HANDLES 64u
#define REAPER_PLATFORM_MAX_PAYLOAD 65536u
#define REAPER_PLATFORM_CONTEXT_MAGIC UINT32_C(0x52504C31)

typedef enum {
    REAPER_PLATFORM_OK = 0,
    REAPER_PLATFORM_INVALID_ARGUMENT,
    REAPER_PLATFORM_ABI_MISMATCH,
    REAPER_PLATFORM_PERMISSION_DENIED,
    REAPER_PLATFORM_HOST_UNAVAILABLE,
    REAPER_PLATFORM_LIMIT_EXCEEDED,
    REAPER_PLATFORM_STALE_HANDLE,
    REAPER_PLATFORM_HANDLE_TABLE_FULL,
    REAPER_PLATFORM_HOST_FAILURE,
    REAPER_PLATFORM_OUTPUT_OVERFLOW,
    REAPER_PLATFORM_UNSUPPORTED_OPERATION
} ReaperPlatformStatus;

#define REAPER_PLATFORM_CAP_CLOCK              (UINT64_C(1) << 0)
#define REAPER_PLATFORM_CAP_FILESYSTEM_READ    (UINT64_C(1) << 1)
#define REAPER_PLATFORM_CAP_FILESYSTEM_WRITE   (UINT64_C(1) << 2)
#define REAPER_PLATFORM_CAP_PROCESS            (UINT64_C(1) << 3)
#define REAPER_PLATFORM_CAP_NETWORK            (UINT64_C(1) << 4)
#define REAPER_PLATFORM_CAP_IPC                (UINT64_C(1) << 5)
#define REAPER_PLATFORM_CAP_MEMORY_MAP         (UINT64_C(1) << 6)
#define REAPER_PLATFORM_CAP_DEVICE_DISCOVERY   (UINT64_C(1) << 7)
#define REAPER_PLATFORM_CAP_DEVICE_IO           (UINT64_C(1) << 8)
#define REAPER_PLATFORM_CAP_DRIVER_ADMIN       (UINT64_C(1) << 9)
#define REAPER_PLATFORM_CAP_DMA                (UINT64_C(1) << 10)
#define REAPER_PLATFORM_CAP_INTERRUPTS         (UINT64_C(1) << 11)
#define REAPER_PLATFORM_CAP_SCHEDULER          (UINT64_C(1) << 12)
#define REAPER_PLATFORM_CAP_SERVICES           (UINT64_C(1) << 13)
#define REAPER_PLATFORM_CAP_POWER              (UINT64_C(1) << 14)
#define REAPER_PLATFORM_CAP_GUI                (UINT64_C(1) << 15)
#define REAPER_PLATFORM_CAP_DISPLAY            (UINT64_C(1) << 16)
#define REAPER_PLATFORM_CAP_GPU                (UINT64_C(1) << 17)
#define REAPER_PLATFORM_CAP_AUDIO              (UINT64_C(1) << 18)
#define REAPER_PLATFORM_CAP_CRYPTO             (UINT64_C(1) << 19)
#define REAPER_PLATFORM_CAP_CLIPBOARD          (UINT64_C(1) << 20)
#define REAPER_PLATFORM_CAP_NOTIFICATIONS      (UINT64_C(1) << 21)
#define REAPER_PLATFORM_CAP_SENSORS            (UINT64_C(1) << 22)
#define REAPER_PLATFORM_CAP_VIDEO              (UINT64_C(1) << 23)
#define REAPER_PLATFORM_CAP_TELEMETRY          (UINT64_C(1) << 24)
#define REAPER_PLATFORM_CAP_PROFILING          (UINT64_C(1) << 25)
#define REAPER_PLATFORM_CAP_VIRTUALIZATION     (UINT64_C(1) << 26)
#define REAPER_PLATFORM_CAP_CONTAINERS         (UINT64_C(1) << 27)
#define REAPER_PLATFORM_CAP_PACKAGES           (UINT64_C(1) << 28)
#define REAPER_PLATFORM_CAP_LOGGING            (UINT64_C(1) << 29)
#define REAPER_PLATFORM_CAP_BACKUP             (UINT64_C(1) << 30)
#define REAPER_PLATFORM_CAP_ACCESSIBILITY      (UINT64_C(1) << 31)
#define REAPER_PLATFORM_CAP_BIOMETRICS         (UINT64_C(1) << 32)
#define REAPER_PLATFORM_CAP_DYNAMIC_LIBRARY    (UINT64_C(1) << 33)
#define REAPER_PLATFORM_CAP_SYSTEM_INFO        (UINT64_C(1) << 34)
#define REAPER_PLATFORM_CAP_SYSTEM_CONFIG      (UINT64_C(1) << 35)
#define REAPER_PLATFORM_CAP_SYSTEM_CALL        (UINT64_C(1) << 36)
#define REAPER_PLATFORM_CAP_FILESYSTEM_ADMIN   (UINT64_C(1) << 37)
#define REAPER_PLATFORM_CAP_KERNEL_INSPECT     (UINT64_C(1) << 38)

typedef enum {
    REAPER_PLATFORM_HANDLE_NONE = 0,
    REAPER_PLATFORM_HANDLE_FILE,
    REAPER_PLATFORM_HANDLE_PROCESS,
    REAPER_PLATFORM_HANDLE_SOCKET,
    REAPER_PLATFORM_HANDLE_CHANNEL,
    REAPER_PLATFORM_HANDLE_MAPPING,
    REAPER_PLATFORM_HANDLE_DEVICE,
    REAPER_PLATFORM_HANDLE_DMA,
    REAPER_PLATFORM_HANDLE_INTERRUPT,
    REAPER_PLATFORM_HANDLE_TASK,
    REAPER_PLATFORM_HANDLE_WINDOW,
    REAPER_PLATFORM_HANDLE_GPU_BUFFER,
    REAPER_PLATFORM_HANDLE_AUDIO_STREAM,
    REAPER_PLATFORM_HANDLE_VM,
    REAPER_PLATFORM_HANDLE_CONTAINER,
    REAPER_PLATFORM_HANDLE_MODULE,
    REAPER_PLATFORM_HANDLE_DRIVER
} ReaperPlatformHandleKind;

typedef enum {
    REAPER_PLATFORM_OP_CLOCK_MONOTONIC = 1,
    REAPER_PLATFORM_OP_RTC_READ,
    REAPER_PLATFORM_OP_FILE_OPEN_READ,
    REAPER_PLATFORM_OP_FILE_OPEN_WRITE,
    REAPER_PLATFORM_OP_FILE_READ,
    REAPER_PLATFORM_OP_FILE_WRITE,
    REAPER_PLATFORM_OP_HANDLE_CLOSE,
    REAPER_PLATFORM_OP_PROCESS_SPAWN,
    REAPER_PLATFORM_OP_PROCESS_WAIT,
    REAPER_PLATFORM_OP_SOCKET_OPEN,
    REAPER_PLATFORM_OP_SOCKET_SEND,
    REAPER_PLATFORM_OP_SOCKET_RECEIVE,
    REAPER_PLATFORM_OP_IPC_OPEN,
    REAPER_PLATFORM_OP_IPC_SEND,
    REAPER_PLATFORM_OP_IPC_RECEIVE,
    REAPER_PLATFORM_OP_MEMORY_MAP,
    REAPER_PLATFORM_OP_MEMORY_UNMAP,
    REAPER_PLATFORM_OP_DEVICE_ENUMERATE,
    REAPER_PLATFORM_OP_DEVICE_OPEN,
    REAPER_PLATFORM_OP_MMIO_READ,
    REAPER_PLATFORM_OP_MMIO_WRITE,
    REAPER_PLATFORM_OP_DRIVER_QUERY,
    REAPER_PLATFORM_OP_DRIVER_BIND,
    REAPER_PLATFORM_OP_DMA_ALLOCATE,
    REAPER_PLATFORM_OP_DMA_RELEASE,
    REAPER_PLATFORM_OP_INTERRUPT_SUBSCRIBE,
    REAPER_PLATFORM_OP_INTERRUPT_WAIT,
    REAPER_PLATFORM_OP_TASK_SUBMIT,
    REAPER_PLATFORM_OP_TASK_CANCEL,
    REAPER_PLATFORM_OP_SERVICE_CONTROL,
    REAPER_PLATFORM_OP_POWER_QUERY,
    REAPER_PLATFORM_OP_POWER_REQUEST,
    REAPER_PLATFORM_OP_SYSCALL_DISPATCH,
    REAPER_PLATFORM_OP_CONFIG_READ,
    REAPER_PLATFORM_OP_CONFIG_WRITE,
    REAPER_PLATFORM_OP_FILESYSTEM_MOUNT,
    REAPER_PLATFORM_OP_FILESYSTEM_UNMOUNT,
    REAPER_PLATFORM_OP_GUI_WINDOW_CREATE,
    REAPER_PLATFORM_OP_GUI_EVENT_POLL,
    REAPER_PLATFORM_OP_DISPLAY_QUERY,
    REAPER_PLATFORM_OP_DISPLAY_SET_MODE,
    REAPER_PLATFORM_OP_GPU_BUFFER_CREATE,
    REAPER_PLATFORM_OP_GPU_SUBMIT,
    REAPER_PLATFORM_OP_SHADER_COMPILE,
    REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN,
    REAPER_PLATFORM_OP_AUDIO_SUBMIT,
    REAPER_PLATFORM_OP_CRYPTO_HASH,
    REAPER_PLATFORM_OP_SIGNATURE_VERIFY,
    REAPER_PLATFORM_OP_CLIPBOARD_READ,
    REAPER_PLATFORM_OP_CLIPBOARD_WRITE,
    REAPER_PLATFORM_OP_NOTIFY,
    REAPER_PLATFORM_OP_SENSOR_READ,
    REAPER_PLATFORM_OP_VIDEO_DECODE,
    REAPER_PLATFORM_OP_TELEMETRY_EMIT,
    REAPER_PLATFORM_OP_PROFILE_MARK,
    REAPER_PLATFORM_OP_VIRTUALIZATION_START,
    REAPER_PLATFORM_OP_CONTAINER_CREATE,
    REAPER_PLATFORM_OP_PACKAGE_INSTALL,
    REAPER_PLATFORM_OP_LOG_WRITE,
    REAPER_PLATFORM_OP_BACKUP_CREATE,
    REAPER_PLATFORM_OP_ACCESSIBILITY_QUERY,
    REAPER_PLATFORM_OP_BIOMETRIC_AUTH,
    REAPER_PLATFORM_OP_LIBRARY_LOAD,
    REAPER_PLATFORM_OP_KERNEL_REGISTER_READ,
    REAPER_PLATFORM_OP_KERNEL_REGISTER_WRITE
} ReaperPlatformOperation;

typedef struct {
    uint32_t operation;
    uint32_t flags;
    uint64_t handle;
    uint64_t arg0;
    uint64_t arg1;
    const void *input;
    uint32_t input_size;
    uint32_t reserved;
} ReaperPlatformRequest;

typedef struct {
    uint64_t value;
    uint64_t handle;
    void *output;
    uint32_t output_capacity;
    uint32_t output_size;
    uint32_t flags;
    uint32_t reserved;
} ReaperPlatformResponse;

typedef ReaperPlatformStatus (*ReaperPlatformDispatchFn)(
    void *userdata, const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response);

typedef struct {
    uint64_t host_handle;
    uint64_t capability;
    uint32_t generation;
    uint32_t kind;
    uint8_t active;
    uint8_t reserved[7];
} ReaperPlatformHandleEntry;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t magic;
    uint32_t max_payload_bytes;
    uint32_t max_handles;
    uint32_t initialized;
    uint64_t capabilities;
    ReaperPlatformDispatchFn dispatch;
    void *userdata;
    uint64_t calls_total;
    uint64_t calls_denied;
    uint64_t calls_failed;
    uint64_t bytes_in;
    uint64_t bytes_out;
    ReaperPlatformStatus last_status;
    ReaperPlatformHandleEntry handles[REAPER_PLATFORM_MAX_HANDLES];
} ReaperPlatformContext;

typedef struct {
    uint64_t calls_total;
    uint64_t calls_denied;
    uint64_t calls_failed;
    uint64_t bytes_in;
    uint64_t bytes_out;
    uint32_t open_handles;
    ReaperPlatformStatus last_status;
} ReaperPlatformMetrics;

/* Contexts are caller-owned. Calls on one context must be externally serialized. */
ReaperPlatformStatus reaper_platform_init(
    ReaperPlatformContext *context, uint64_t capabilities,
    uint32_t max_payload_bytes, uint32_t max_handles,
    ReaperPlatformDispatchFn dispatch, void *userdata);
ReaperPlatformStatus reaper_platform_call(
    ReaperPlatformContext *context, const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response);
ReaperPlatformStatus reaper_platform_close(ReaperPlatformContext *context, uint64_t handle);
ReaperPlatformStatus reaper_platform_get_metrics(
    const ReaperPlatformContext *context, ReaperPlatformMetrics *metrics);
const char *reaper_platform_status_name(ReaperPlatformStatus status);
const char *reaper_platform_operation_name(uint32_t operation);

#ifdef __cplusplus
}
#endif
#endif
