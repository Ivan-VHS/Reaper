#include "reaper/web_frontend.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ReaperWebEvent storage[2];
    ReaperWebEventQueue queue = {0};
    ReaperWebEvent click = {0};
    ReaperWebEvent input = {0};
    ReaperWebEvent pointer = {0};
    ReaperWebEvent received = {0};
    uint64_t sequence = 999u;
    double value = 0.75;

    assert(!reaper_web_event_queue_init(NULL, storage, 2u));
    assert(!reaper_web_event_queue_init(&queue, NULL, 2u));
    assert(!reaper_web_event_queue_init(&queue, storage, 0u));
    assert(!reaper_web_event_queue_init(&queue, storage, REAPER_WEB_EVENT_QUEUE_MAX_CAPACITY + 1u));
    assert(reaper_web_event_queue_init(&queue, storage, 2u));
    assert(reaper_web_event_queue_count(&queue) == 0u);

    click.node_id = 10u;
    click.handler_id = 101u;
    click.event_kind = REAPER_WEB_EVENT_CLICK;
    click.payload_kind = REAPER_WEB_PAYLOAD_NONE;
    assert(reaper_web_event_queue_push(&queue, &click, &sequence));
    assert(sequence == 1u && reaper_web_event_queue_count(&queue) == 1u);

    input.node_id = 11u;
    input.handler_id = 102u;
    input.event_kind = REAPER_WEB_EVENT_INPUT;
    input.payload_kind = REAPER_WEB_PAYLOAD_TEXT;
    input.payload_size = 5u;
    memcpy(input.payload, "hello", 5u);
    assert(reaper_web_event_queue_push(&queue, &input, &sequence));
    assert(sequence == 2u && reaper_web_event_queue_count(&queue) == 2u);

    sequence = 999u;
    assert(!reaper_web_event_queue_push(&queue, &click, &sequence));
    assert(sequence == 999u && reaper_web_event_queue_count(&queue) == 2u);

    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.sequence == 1u);
    assert(received.node_id == 10u && received.handler_id == 101u);
    assert(received.event_kind == REAPER_WEB_EVENT_CLICK);
    assert(reaper_web_event_queue_count(&queue) == 1u);

    pointer.node_id = 12u;
    pointer.handler_id = 103u;
    pointer.event_kind = REAPER_WEB_EVENT_POINTER_UP;
    pointer.payload_kind = REAPER_WEB_PAYLOAD_F64;
    pointer.payload_size = (uint32_t)sizeof(value);
    memcpy(pointer.payload, &value, sizeof(value));
    assert(reaper_web_event_queue_push(&queue, &pointer, &sequence));
    assert(sequence == 3u);

    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.sequence == 2u && received.payload_size == 5u);
    assert(memcmp(received.payload, "hello", 5u) == 0);
    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.sequence == 3u && received.node_id == 12u);

    pointer.event_kind = REAPER_WEB_EVENT_POINTER_MOVE;
    pointer.payload_kind = REAPER_WEB_PAYLOAD_NONE;
    pointer.payload_size = 0u;
    pointer.payload_handle = 0u;
    memset(pointer.payload, 0, sizeof(pointer.payload));
    assert(reaper_web_event_queue_push(&queue, &pointer, &sequence));
    assert(sequence == 4u);
    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.event_kind == REAPER_WEB_EVENT_POINTER_MOVE);
    assert(received.sequence == 4u && received.handler_id == 103u);
    assert(!reaper_web_event_queue_pop(&queue, &received));
    assert(reaper_web_event_queue_count(&queue) == 0u);

    pointer.event_kind = REAPER_WEB_EVENT_POINTER_MOVE;
    pointer.payload_kind = REAPER_WEB_PAYLOAD_NONE;
    pointer.payload_size = 0u;
    pointer.payload_handle = 0u;
    memset(pointer.payload, 0, sizeof(pointer.payload));
    assert(reaper_web_event_queue_push(&queue, &pointer, &sequence));
    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.event_kind == REAPER_WEB_EVENT_POINTER_MOVE);

    click.event_kind = 0u;
    assert(!reaper_web_event_queue_push(&queue, &click, &sequence));

    click.event_kind = REAPER_WEB_EVENT_CLICK;
    click.node_id = 0u;
    assert(!reaper_web_event_queue_push(&queue, &click, &sequence));

    click.node_id = 10u;
    click.payload_kind = REAPER_WEB_PAYLOAD_BOOLEAN;
    click.payload_size = 1u;
    click.payload[0] = 2u;
    assert(!reaper_web_event_queue_push(&queue, &click, &sequence));

    click.payload[0] = 1u;
    assert(reaper_web_event_queue_push(&queue, &click, &sequence));
    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.payload_kind == REAPER_WEB_PAYLOAD_BOOLEAN && received.payload[0] == 1u);

    pointer.payload_size = (uint32_t)sizeof(double);
    value = NAN;
    memcpy(pointer.payload, &value, sizeof(value));
    assert(!reaper_web_event_queue_push(&queue, &pointer, &sequence));

    pointer.payload_kind = REAPER_WEB_PAYLOAD_BYTES;
    pointer.payload_size = REAPER_WEB_EVENT_PAYLOAD_CAPACITY + 1u;
    pointer.payload_handle = 0u;
    assert(!reaper_web_event_queue_push(&queue, &pointer, &sequence));
    pointer.payload_handle = UINT64_C(0x100000001);
    assert(reaper_web_event_queue_push(&queue, &pointer, &sequence));
    assert(reaper_web_event_queue_pop(&queue, &received));
    assert(received.payload_size == REAPER_WEB_EVENT_PAYLOAD_CAPACITY + 1u);
    assert(received.payload_handle == UINT64_C(0x100000001));

    click.payload_handle = UINT64_C(7);
    click.payload_kind = REAPER_WEB_PAYLOAD_BOOLEAN;
    click.payload_size = 1u;
    click.payload[0] = 1u;
    assert(!reaper_web_event_queue_push(&queue, &click, &sequence));

    queue.head = queue.capacity;
    assert(reaper_web_event_queue_count(&queue) == 0u);
    assert(!reaper_web_event_queue_pop(&queue, &received));

    puts("Reaper web frontend event queue tests passed.");
    return 0;
}
