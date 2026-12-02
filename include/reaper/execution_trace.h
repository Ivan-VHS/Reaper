#ifndef REAPER_EXECUTION_TRACE_H
#define REAPER_EXECUTION_TRACE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_EXECUTION_TRACE_MAX_EVENTS 2048u
#define REAPER_EXECUTION_TRACE_PATH_MAX 128u
#define REAPER_EXECUTION_TRACE_SYMBOL_MAX 64u
#define REAPER_EXECUTION_TRACE_MESSAGE_MAX 128u

typedef enum {
    REAPER_TRACE_LEX = 1,
    REAPER_TRACE_PARSE = 2,
    REAPER_TRACE_TYPECHECK = 3,
    REAPER_TRACE_LOWER = 4,
    REAPER_TRACE_VERIFY = 5,
    REAPER_TRACE_VM = 6,
    REAPER_TRACE_NATIVE = 7,
    REAPER_TRACE_DIAGNOSTIC = 8
} ReaperTraceStage;

typedef enum {
    REAPER_TRACE_INFO = 1,
    REAPER_TRACE_WARNING = 2,
    REAPER_TRACE_ERROR = 3,
    REAPER_TRACE_FATAL = 4
} ReaperTraceSeverity;

typedef enum {
    REAPER_TRACE_OK = 0,
    REAPER_TRACE_INVALID_ARGUMENT,
    REAPER_TRACE_INVALID_EVENT,
    REAPER_TRACE_LIMIT,
    REAPER_TRACE_NOT_FOUND
} ReaperTraceStatus;

typedef struct {
    uint64_t sequence;
    uint32_t source_line;
    uint32_t source_column;
    uint32_t event_code;
    uint8_t stage;
    uint8_t severity;
    char source_path[REAPER_EXECUTION_TRACE_PATH_MAX];
    char symbol[REAPER_EXECUTION_TRACE_SYMBOL_MAX];
    char message[REAPER_EXECUTION_TRACE_MESSAGE_MAX];
} ReaperExecutionTraceEvent;

typedef struct {
    ReaperExecutionTraceEvent *events;
    size_t length;
    size_t capacity;
    uint64_t next_sequence;
} ReaperExecutionTrace;

/* Bounded deterministic trace; caller owns storage and source text. */
ReaperTraceStatus reaper_execution_trace_init(
    ReaperExecutionTrace *trace,
    ReaperExecutionTraceEvent *storage,
    size_t capacity
);
ReaperTraceStatus reaper_execution_trace_append(
    ReaperExecutionTrace *trace,
    const ReaperExecutionTraceEvent *event,
    uint64_t *assigned_sequence
);
ReaperTraceStatus reaper_execution_trace_read(
    const ReaperExecutionTrace *trace,
    size_t index,
    ReaperExecutionTraceEvent *out_event
);
const char *reaper_execution_trace_status_name(ReaperTraceStatus status);

#ifdef __cplusplus
}
#endif
#endif
