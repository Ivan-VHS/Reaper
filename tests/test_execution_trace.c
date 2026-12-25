#include "reaper/execution_trace.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperExecutionTraceEvent sample(uint8_t stage, const char *message) {
    ReaperExecutionTraceEvent event = {0};
    event.source_line = 4u;
    event.source_column = 7u;
    event.event_code = 42u;
    event.stage = stage;
    event.severity = REAPER_TRACE_INFO;
    (void)snprintf(event.source_path, sizeof event.source_path, "%s", "examples/flow.rpr");
    (void)snprintf(event.symbol, sizeof event.symbol, "%s", "flow.main");
    (void)snprintf(event.message, sizeof event.message, "%s", message);
    return event;
}

int main(void) {
    ReaperExecutionTraceEvent storage[2];
    ReaperExecutionTrace trace;
    ReaperExecutionTraceEvent readback;
    ReaperExecutionTraceEvent event = sample(REAPER_TRACE_PARSE, "parsed flow declaration");
    uint64_t sequence = 0u;

    assert(reaper_execution_trace_init(&trace, storage, 2u) == REAPER_TRACE_OK);
    assert(reaper_execution_trace_append(&trace, &event, &sequence) == REAPER_TRACE_OK);
    assert(sequence == 1u);
    event = sample(REAPER_TRACE_VERIFY, "typed IR invariants accepted");
    assert(reaper_execution_trace_append(&trace, &event, &sequence) == REAPER_TRACE_OK);
    assert(sequence == 2u && trace.length == 2u);
    assert(reaper_execution_trace_read(&trace, 0u, &readback) == REAPER_TRACE_OK);
    assert(readback.sequence == 1u && readback.stage == REAPER_TRACE_PARSE);
    assert(reaper_execution_trace_append(&trace, &event, &sequence) == REAPER_TRACE_LIMIT);
    assert(sequence == 0u && trace.length == 2u);

    event = sample(REAPER_TRACE_PARSE, "invalid path");
    (void)snprintf(event.source_path, sizeof event.source_path, "%s", "../outside.rpr");
    assert(reaper_execution_trace_init(&trace, storage, 2u) == REAPER_TRACE_OK);
    assert(reaper_execution_trace_append(&trace, &event, NULL) == REAPER_TRACE_INVALID_EVENT);
    event = sample(REAPER_TRACE_PARSE, "invalid symbol");
    (void)snprintf(event.symbol, sizeof event.symbol, "%s", "bad symbol");
    assert(reaper_execution_trace_append(&trace, &event, NULL) == REAPER_TRACE_INVALID_EVENT);
    event = sample(REAPER_TRACE_PARSE, "valid again");
    event.source_column = 0u;
    assert(reaper_execution_trace_append(&trace, &event, NULL) == REAPER_TRACE_INVALID_EVENT);
    assert(reaper_execution_trace_read(&trace, 0u, &readback) == REAPER_TRACE_NOT_FOUND);
    assert(strcmp(reaper_execution_trace_status_name(REAPER_TRACE_OK), "ok") == 0);
    puts("Reaper execution trace tests passed.");
    return 0;
}
