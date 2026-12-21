#include "reaper/toolforge_host.h"

#include <stdio.h>

#define HOST_OP(id, label, target) { REAPER_TOOLFORGE_HOST_##id, label, target }

static const ReaperToolforgeHostOperationInfo OPERATIONS[] = {
    HOST_OP(PROCESS_SPAWN, "process.spawn", REAPER_SYSTEM_PROCESS_SPAWN),
    HOST_OP(PROCESS_WAIT, "process.wait", REAPER_SYSTEM_PROCESS_WAIT),
    HOST_OP(PROCESS_SIGNAL, "process.signal", REAPER_SYSTEM_PROCESS_SIGNAL),
    HOST_OP(PROCESS_EXIT, "process.exit", REAPER_SYSTEM_PROCESS_EXIT),
    HOST_OP(PROCESS_CURRENT_ID, "process.current_id", REAPER_SYSTEM_PROCESS_CURRENT_ID),
    HOST_OP(PROCESS_PARENT_ID, "process.parent_id", REAPER_SYSTEM_PROCESS_PARENT_ID),
    HOST_OP(THREAD_SPAWN, "thread.spawn", REAPER_SYSTEM_THREAD_SPAWN),
    HOST_OP(THREAD_JOIN, "thread.join", REAPER_SYSTEM_THREAD_JOIN),
    HOST_OP(THREAD_DETACH, "thread.detach", REAPER_SYSTEM_THREAD_DETACH),
    HOST_OP(THREAD_YIELD, "thread.yield", REAPER_SYSTEM_THREAD_YIELD),
    HOST_OP(THREAD_SLEEP, "thread.sleep", REAPER_SYSTEM_THREAD_SLEEP),
    HOST_OP(THREAD_SET_PRIORITY, "thread.set_priority", REAPER_SYSTEM_THREAD_SET_PRIORITY),
    HOST_OP(SYNC_MUTEX_CREATE, "sync.mutex_create", REAPER_SYSTEM_SYNC_MUTEX_CREATE),
    HOST_OP(SYNC_MUTEX_LOCK, "sync.mutex_lock", REAPER_SYSTEM_SYNC_MUTEX_LOCK),
    HOST_OP(SYNC_MUTEX_UNLOCK, "sync.mutex_unlock", REAPER_SYSTEM_SYNC_MUTEX_UNLOCK),
    HOST_OP(SYNC_SEMAPHORE_POST, "sync.semaphore_post", REAPER_SYSTEM_SYNC_SEMAPHORE_POST),
    HOST_OP(SYNC_SEMAPHORE_WAIT, "sync.semaphore_wait", REAPER_SYSTEM_SYNC_SEMAPHORE_WAIT),
    HOST_OP(SYNC_EVENT_SIGNAL, "sync.event_signal", REAPER_SYSTEM_SYNC_EVENT_SIGNAL),
    HOST_OP(FS_OPEN, "fs.open", REAPER_SYSTEM_FS_OPEN),
    HOST_OP(FS_READ, "fs.read", REAPER_SYSTEM_FS_READ),
    HOST_OP(FS_WRITE, "fs.write", REAPER_SYSTEM_FS_WRITE),
    HOST_OP(FS_SEEK, "fs.seek", REAPER_SYSTEM_FS_SEEK),
    HOST_OP(FS_STAT, "fs.stat", REAPER_SYSTEM_FS_STAT),
    HOST_OP(FS_CLOSE, "fs.close", REAPER_SYSTEM_FS_CLOSE),
    HOST_OP(CLOCK_MONOTONIC_NS, "clock.monotonic_ns", REAPER_SYSTEM_CLOCK_MONOTONIC_NS),
    HOST_OP(CLOCK_REALTIME_NS, "clock.realtime_ns", REAPER_SYSTEM_CLOCK_REALTIME_NS),
    HOST_OP(TIMER_CREATE, "timer.create", REAPER_SYSTEM_TIMER_CREATE),
    HOST_OP(TIMER_WAIT, "timer.wait", REAPER_SYSTEM_TIMER_WAIT),
    HOST_OP(SLEEP_UNTIL, "clock.sleep_until", REAPER_SYSTEM_SLEEP_UNTIL),
    HOST_OP(DEADLINE_AFTER, "clock.deadline_after", REAPER_SYSTEM_DEADLINE_AFTER),
    HOST_OP(NET_SOCKET_OPEN, "net.socket_open", REAPER_SYSTEM_NET_SOCKET_OPEN),
    HOST_OP(NET_CONNECT, "net.connect", REAPER_SYSTEM_NET_CONNECT),
    HOST_OP(NET_SEND, "net.send", REAPER_SYSTEM_NET_SEND),
    HOST_OP(NET_RECEIVE, "net.receive", REAPER_SYSTEM_NET_RECEIVE),
    HOST_OP(NET_SHUTDOWN, "net.shutdown", REAPER_SYSTEM_NET_SHUTDOWN),
    HOST_OP(NET_RESOLVE, "net.resolve", REAPER_SYSTEM_NET_RESOLVE),
    HOST_OP(CRYPTO_RANDOM_FILL, "crypto.random_fill", REAPER_SYSTEM_CRYPTO_RANDOM_FILL),
    HOST_OP(CRYPTO_SHA256, "crypto.sha256", REAPER_SYSTEM_CRYPTO_SHA256),
    HOST_OP(CRYPTO_HMAC_SHA256, "crypto.hmac_sha256", REAPER_SYSTEM_CRYPTO_HMAC_SHA256),
    HOST_OP(CRYPTO_CONSTANT_TIME_EQUAL, "crypto.constant_time_equal", REAPER_SYSTEM_CRYPTO_CONSTANT_TIME_EQUAL),
    HOST_OP(CRYPTO_ZEROIZE, "crypto.zeroize", REAPER_SYSTEM_CRYPTO_ZEROIZE),
    HOST_OP(CRYPTO_KEY_IMPORT, "crypto.key_import", REAPER_SYSTEM_CRYPTO_KEY_IMPORT),
    HOST_OP(DESKTOP_OUTPUT_ENUMERATE, "desktop.output.enumerate", REAPER_SYSTEM_DESKTOP_OUTPUT_ENUMERATE),
    HOST_OP(DESKTOP_SURFACE_CREATE, "desktop.surface.create", REAPER_SYSTEM_DESKTOP_SURFACE_CREATE),
    HOST_OP(DESKTOP_SURFACE_COMMIT, "desktop.surface.commit", REAPER_SYSTEM_DESKTOP_SURFACE_COMMIT),
    HOST_OP(DESKTOP_WINDOW_CREATE, "desktop.window.create", REAPER_SYSTEM_DESKTOP_WINDOW_CREATE),
    HOST_OP(DESKTOP_WINDOW_CONFIGURE, "desktop.window.configure", REAPER_SYSTEM_DESKTOP_WINDOW_CONFIGURE),
    HOST_OP(DESKTOP_WINDOW_DESTROY, "desktop.window.destroy", REAPER_SYSTEM_DESKTOP_WINDOW_DESTROY),
    HOST_OP(DESKTOP_WINDOW_FOCUS, "desktop.window.focus", REAPER_SYSTEM_DESKTOP_WINDOW_FOCUS),
    HOST_OP(DESKTOP_INPUT_READ, "desktop.input.read", REAPER_SYSTEM_DESKTOP_INPUT_READ),
    HOST_OP(DESKTOP_SESSION_SWITCH, "desktop.session.switch", REAPER_SYSTEM_DESKTOP_SESSION_SWITCH),
    HOST_OP(DESKTOP_NOTIFICATION_POST, "desktop.notification.post", REAPER_SYSTEM_DESKTOP_NOTIFICATION_POST)
};

size_t reaper_toolforge_host_operation_count(void) {
    return sizeof OPERATIONS / sizeof OPERATIONS[0];
}

const ReaperToolforgeHostOperationInfo *reaper_toolforge_host_operation_at(size_t index) {
    if (index >= reaper_toolforge_host_operation_count()) {
        return NULL;
    }
    return &OPERATIONS[index];
}

const ReaperToolforgeHostOperationInfo *reaper_toolforge_host_operation_find(
    ReaperToolforgeHostOperation operation
) {
    size_t index;
    for (index = 0U; index < reaper_toolforge_host_operation_count(); ++index) {
        if (OPERATIONS[index].operation == operation) {
            return &OPERATIONS[index];
        }
    }
    return NULL;
}

ReaperSystemStatus reaper_toolforge_host_invoke(
    const ReaperSystemHost *host,
    ReaperToolforgeHostOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperSystemError *error
) {
    const ReaperToolforgeHostOperationInfo *info =
        reaper_toolforge_host_operation_find(operation);

    if (info == NULL) {
        if (output_size != NULL) {
            *output_size = 0U;
        }
        if (error != NULL) {
            error->status = REAPER_SYSTEM_UNKNOWN_OPERATION;
            error->operation = REAPER_SYSTEM_OP_INVALID;
            (void)snprintf(error->message, sizeof error->message,
                           "%s", "operation is not registered in Reaper Toolforge v1");
        }
        return REAPER_SYSTEM_UNKNOWN_OPERATION;
    }

    return reaper_system_invoke(host, info->system_operation, input, input_size,
                                output, output_capacity, output_size, error);
}
