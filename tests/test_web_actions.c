#include "reaper/web_actions.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned calls;
    uint64_t last_sequence;
    uint32_t last_node_id;
    int should_succeed;
} ActionState;

static int record_action(void *context, const ReaperWebEvent *event) {
    ActionState *state = (ActionState *)context;
    state->calls += 1u;
    state->last_sequence = event->sequence;
    state->last_node_id = event->node_id;
    return state->should_succeed;
}

static ReaperWebEvent make_event(
    uint32_t handler_id,
    uint16_t event_kind,
    uint16_t payload_kind
) {
    ReaperWebEvent event;
    memset(&event, 0, sizeof(event));
    event.sequence = 1u;
    event.node_id = 7u;
    event.handler_id = handler_id;
    event.event_kind = event_kind;
    event.payload_kind = payload_kind;
    return event;
}

static void test_dispatch_and_capability_admission(void) {
    ActionState navigation = {0u, 0u, 0u, 1};
    ActionState clipboard = {0u, 0u, 0u, 1};
    const ReaperWebActionEntry entries[] = {
        {
            .handler_id = 12u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
            .payload_kind = REAPER_WEB_PAYLOAD_NONE,
            .required_capabilities = REAPER_WEB_CAP_NAVIGATE,
            .invoke = record_action,
            .context = &navigation
        },
        {
            .handler_id = 42u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_INPUT),
            .payload_kind = REAPER_WEB_PAYLOAD_TEXT,
            .required_capabilities = REAPER_WEB_CAP_CLIPBOARD_WRITE,
            .invoke = record_action,
            .context = &clipboard
        }
    };
    const ReaperWebActionTable table = {
        REAPER_WEB_ACTION_ABI_VERSION, entries,
        sizeof(entries) / sizeof(entries[0])
    };
    ReaperWebActionRuntime runtime = {0};
    ReaperWebActionError error = {REAPER_WEB_ACTION_INVALID_ARGUMENT, 99u, 99u};
    ReaperWebEvent event = make_event(12u, REAPER_WEB_EVENT_CLICK, REAPER_WEB_PAYLOAD_NONE);

    assert(reaper_web_action_runtime_init(
        &runtime, &table, REAPER_WEB_CAP_NAVIGATE, &error) == REAPER_WEB_ACTION_OK);
    assert(error.status == REAPER_WEB_ACTION_OK);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) == REAPER_WEB_ACTION_OK);
    assert(navigation.calls == 1u);
    assert(navigation.last_sequence == 1u && navigation.last_node_id == 7u);

    event = make_event(42u, REAPER_WEB_EVENT_INPUT, REAPER_WEB_PAYLOAD_TEXT);
    event.payload_size = 6u;
    memcpy(event.payload, "hello!", 6u);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_CAPABILITY_DENIED);
    assert(clipboard.calls == 0u);

    assert(reaper_web_action_runtime_set_capabilities(
        &runtime, REAPER_WEB_CAP_NAVIGATE | REAPER_WEB_CAP_CLIPBOARD_WRITE) ==
        REAPER_WEB_ACTION_OK);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) == REAPER_WEB_ACTION_OK);
    assert(clipboard.calls == 1u);
}

static void test_rejects_unknown_handlers_and_wrong_event_shapes(void) {
    ActionState state = {0u, 0u, 0u, 1};
    const ReaperWebActionEntry entries[] = {
        {
            .handler_id = 22u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CHANGE),
            .payload_kind = REAPER_WEB_PAYLOAD_BOOLEAN,
            .invoke = record_action,
            .context = &state
        }
    };
    const ReaperWebActionTable table = {
        REAPER_WEB_ACTION_ABI_VERSION, entries, 1u
    };
    ReaperWebActionRuntime runtime = {0};
    ReaperWebActionError error;
    ReaperWebEvent event = make_event(99u, REAPER_WEB_EVENT_CHANGE, REAPER_WEB_PAYLOAD_BOOLEAN);
    event.payload_size = 1u;
    event.payload[0] = 0u;

    assert(reaper_web_action_runtime_init(&runtime, &table, 0u, &error) == REAPER_WEB_ACTION_OK);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_HANDLER_NOT_FOUND);

    event.handler_id = 22u;
    event.event_kind = REAPER_WEB_EVENT_CLICK;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_EVENT_NOT_ALLOWED);

    event.event_kind = REAPER_WEB_EVENT_CHANGE;
    event.payload_kind = REAPER_WEB_PAYLOAD_TEXT;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_PAYLOAD_MISMATCH);

    event.payload_kind = REAPER_WEB_PAYLOAD_BOOLEAN;
    event.payload_size = 1u;
    event.payload[0] = 2u;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_INVALID_EVENT);
    assert(state.calls == 0u);
}

static void test_rejects_malformed_payloads(void) {
    ActionState state = {0u, 0u, 0u, 1};
    const ReaperWebActionEntry entries[] = {
        {
            .handler_id = 5u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_INPUT),
            .payload_kind = REAPER_WEB_PAYLOAD_F64,
            .invoke = record_action,
            .context = &state
        },
        {
            .handler_id = 6u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_INPUT),
            .payload_kind = REAPER_WEB_PAYLOAD_TEXT,
            .invoke = record_action,
            .context = &state
        },
        {
            .handler_id = 7u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_INPUT),
            .payload_kind = REAPER_WEB_PAYLOAD_BYTES,
            .invoke = record_action,
            .context = &state
        }
    };
    const ReaperWebActionTable table = {
        REAPER_WEB_ACTION_ABI_VERSION, entries,
        sizeof(entries) / sizeof(entries[0])
    };
    ReaperWebActionRuntime runtime = {0};
    ReaperWebActionError error;
    ReaperWebEvent event = make_event(5u, REAPER_WEB_EVENT_INPUT, REAPER_WEB_PAYLOAD_F64);
    double invalid_number = NAN;

    assert(reaper_web_action_runtime_init(&runtime, &table, 0u, &error) == REAPER_WEB_ACTION_OK);
    event.payload_size = (uint32_t)sizeof(invalid_number);
    memcpy(event.payload, &invalid_number, sizeof(invalid_number));
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_INVALID_EVENT);

    event = make_event(6u, REAPER_WEB_EVENT_INPUT, REAPER_WEB_PAYLOAD_TEXT);
    event.payload_size = 2u;
    event.payload[0] = 0xc0u;
    event.payload[1] = 0xafu;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_INVALID_EVENT);

    event = make_event(7u, REAPER_WEB_EVENT_INPUT, REAPER_WEB_PAYLOAD_BYTES);
    event.payload_size = REAPER_WEB_EVENT_PAYLOAD_CAPACITY + 1u;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_INVALID_EVENT);
    event.payload_handle = UINT64_C(0x1234);
    event.payload_size = REAPER_WEB_ACTION_MAX_EXTERNAL_PAYLOAD_BYTES + 1u;
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_INVALID_EVENT);
    assert(state.calls == 0u);
}

static void test_table_validation_and_failure_propagation(void) {
    ActionState state = {0u, 0u, 0u, 0};
    ReaperWebActionError error;
    ReaperWebActionRuntime runtime = {0};
    ReaperWebEvent event = make_event(30u, REAPER_WEB_EVENT_CLICK, REAPER_WEB_PAYLOAD_NONE);

    const ReaperWebActionEntry duplicate_entries[] = {
        {.handler_id = 30u, .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state},
        {.handler_id = 30u, .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state}
    };
    const ReaperWebActionTable duplicate_table = {
        REAPER_WEB_ACTION_ABI_VERSION, duplicate_entries, 2u
    };
    assert(reaper_web_action_runtime_init(&runtime, &duplicate_table, 0u, &error) ==
           REAPER_WEB_ACTION_DUPLICATE_HANDLER);

    const ReaperWebActionEntry unsorted_entries[] = {
        {.handler_id = 31u, .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state},
        {.handler_id = 30u, .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state}
    };
    const ReaperWebActionTable unsorted_table = {
        REAPER_WEB_ACTION_ABI_VERSION, unsorted_entries, 2u
    };
    assert(reaper_web_action_table_validate(&unsorted_table, &error) ==
           REAPER_WEB_ACTION_INVALID_ENTRY);

    const ReaperWebActionEntry invalid_entry[] = {
        {.handler_id = 30u, .event_mask = UINT32_C(0x80000000),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state}
    };
    const ReaperWebActionTable invalid_table = {
        REAPER_WEB_ACTION_ABI_VERSION, invalid_entry, 1u
    };
    assert(reaper_web_action_table_validate(&invalid_table, &error) ==
           REAPER_WEB_ACTION_INVALID_ENTRY);

    const ReaperWebActionEntry valid_entry[] = {
        {.handler_id = 30u, .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_CLICK),
         .payload_kind = REAPER_WEB_PAYLOAD_NONE, .invoke = record_action, .context = &state}
    };
    const ReaperWebActionTable valid_table = {
        REAPER_WEB_ACTION_ABI_VERSION, valid_entry, 1u
    };
    assert(reaper_web_action_runtime_init(&runtime, &valid_table, 0u, &error) ==
           REAPER_WEB_ACTION_OK);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_HANDLER_FAILED);
    assert(state.calls == 1u);

    assert(reaper_web_action_runtime_set_capabilities(&runtime, UINT64_C(1) << 63u) ==
           REAPER_WEB_ACTION_INVALID_ARGUMENT);
    assert(runtime.granted_capabilities == 0u);
}

static void test_pointer_move_dispatch(void) {
    ActionState state = {0u, 0u, 0u, 1};
    const ReaperWebActionEntry entries[] = {
        {
            .handler_id = 55u,
            .event_mask = REAPER_WEB_ACTION_EVENT_BIT(REAPER_WEB_EVENT_POINTER_MOVE),
            .payload_kind = REAPER_WEB_PAYLOAD_NONE,
            .required_capabilities = 0u,
            .invoke = record_action,
            .context = &state
        }
    };
    const ReaperWebActionTable table = {
        REAPER_WEB_ACTION_ABI_VERSION, entries, 1u
    };
    ReaperWebActionRuntime runtime = {0};
    ReaperWebActionError error;
    ReaperWebEvent event = make_event(
        55u, REAPER_WEB_EVENT_POINTER_MOVE, REAPER_WEB_PAYLOAD_NONE
    );

    assert(reaper_web_action_runtime_init(&runtime, &table, 0u, &error) ==
           REAPER_WEB_ACTION_OK);
    assert(reaper_web_action_dispatch(&runtime, &event, &error) ==
           REAPER_WEB_ACTION_OK);
    assert(state.calls == 1u && state.last_node_id == 7u);
}

int main(void) {
    test_dispatch_and_capability_admission();
    test_rejects_unknown_handlers_and_wrong_event_shapes();
    test_rejects_malformed_payloads();
    test_table_validation_and_failure_propagation();
    test_pointer_move_dispatch();
    puts("Reaper web native action tests passed.");
    return 0;
}
