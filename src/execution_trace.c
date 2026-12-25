#include "reaper/execution_trace.h"

#include <string.h>

static int stage_valid(uint8_t value) {
    return value >= REAPER_TRACE_LEX && value <= REAPER_TRACE_DIAGNOSTIC;
}

static int severity_valid(uint8_t value) {
    return value >= REAPER_TRACE_INFO && value <= REAPER_TRACE_FATAL;
}

static int bounded_text(const char *value, size_t capacity, int allow_spaces) {
    size_t index;
    if (value == NULL || capacity < 2u || value[0] == '\0') return 0;
    for (index = 0u; index < capacity; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch == 0u) return index != 0u;
        if (ch < 0x20u || ch > 0x7eu) return 0;
        if (!allow_spaces && ch == (unsigned char)' ') return 0;
    }
    return 0;
}

static int relative_source_path_valid(const char *path) {
    size_t index = 0u;
    size_t component_start = 0u;
    if (!bounded_text(path, REAPER_EXECUTION_TRACE_PATH_MAX, 0)) return 0;
    if (path[0] == '/' || path[0] == '\\') return 0;
    for (;;) {
        const char ch = path[index];
        if (ch == '\0' || ch == '/') {
            const size_t component_length = index - component_start;
            if (component_length == 0u ||
                (component_length == 1u && path[component_start] == '.') ||
                (component_length == 2u && path[component_start] == '.' &&
                 path[component_start + 1u] == '.')) return 0;
            if (ch == '\0') break;
            component_start = index + 1u;
        }
        if (ch == '\\' || ch == ':') return 0;
        ++index;
    }
    return 1;
}

static int event_valid(const ReaperExecutionTraceEvent *event) {
    return event != NULL && event->source_line != 0u && event->source_column != 0u &&
        event->event_code != 0u && stage_valid(event->stage) &&
        severity_valid(event->severity) &&
        relative_source_path_valid(event->source_path) &&
        bounded_text(event->symbol, REAPER_EXECUTION_TRACE_SYMBOL_MAX, 0) &&
        bounded_text(event->message, REAPER_EXECUTION_TRACE_MESSAGE_MAX, 1);
}

ReaperTraceStatus reaper_execution_trace_init(
    ReaperExecutionTrace *trace,
    ReaperExecutionTraceEvent *storage,
    size_t capacity
) {
    if (trace == NULL || storage == NULL || capacity == 0u ||
        capacity > REAPER_EXECUTION_TRACE_MAX_EVENTS) return REAPER_TRACE_INVALID_ARGUMENT;
    trace->events = storage;
    trace->length = 0u;
    trace->capacity = capacity;
    trace->next_sequence = 1u;
    return REAPER_TRACE_OK;
}

ReaperTraceStatus reaper_execution_trace_append(
    ReaperExecutionTrace *trace,
    const ReaperExecutionTraceEvent *event,
    uint64_t *assigned_sequence
) {
    ReaperExecutionTraceEvent *target;
    if (assigned_sequence != NULL) *assigned_sequence = 0u;
    if (trace == NULL || trace->events == NULL || trace->capacity == 0u ||
        trace->capacity > REAPER_EXECUTION_TRACE_MAX_EVENTS ||
        trace->length > trace->capacity || trace->next_sequence == 0u) {
        return REAPER_TRACE_INVALID_ARGUMENT;
    }
    if (!event_valid(event)) return REAPER_TRACE_INVALID_EVENT;
    if (trace->length == trace->capacity) return REAPER_TRACE_LIMIT;
    if (trace->next_sequence == UINT64_MAX) return REAPER_TRACE_LIMIT;
    target = &trace->events[trace->length];
    *target = *event;
    target->sequence = trace->next_sequence;
    if (assigned_sequence != NULL) *assigned_sequence = target->sequence;
    ++trace->length;
    ++trace->next_sequence;
    return REAPER_TRACE_OK;
}

ReaperTraceStatus reaper_execution_trace_read(
    const ReaperExecutionTrace *trace,
    size_t index,
    ReaperExecutionTraceEvent *out_event
) {
    if (trace == NULL || trace->events == NULL || out_event == NULL ||
        trace->length > trace->capacity || trace->capacity > REAPER_EXECUTION_TRACE_MAX_EVENTS) {
        return REAPER_TRACE_INVALID_ARGUMENT;
    }
    if (index >= trace->length) return REAPER_TRACE_NOT_FOUND;
    *out_event = trace->events[index];
    return REAPER_TRACE_OK;
}

const char *reaper_execution_trace_status_name(ReaperTraceStatus status) {
    switch (status) {
        case REAPER_TRACE_OK: return "ok";
        case REAPER_TRACE_INVALID_ARGUMENT: return "invalid argument";
        case REAPER_TRACE_INVALID_EVENT: return "invalid trace event";
        case REAPER_TRACE_LIMIT: return "trace limit reached";
        case REAPER_TRACE_NOT_FOUND: return "trace event not found";
        default: return "unknown execution trace status";
    }
}
