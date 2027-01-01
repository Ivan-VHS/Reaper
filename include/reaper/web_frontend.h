#ifndef REAPER_WEB_FRONTEND_H
#define REAPER_WEB_FRONTEND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_WEB_FRONTEND_ABI_VERSION 1u
#define REAPER_WEB_EVENT_PAYLOAD_CAPACITY 256u
#define REAPER_WEB_EVENT_QUEUE_MAX_CAPACITY 65536u

typedef enum {
    REAPER_WEB_EVENT_CLICK = 1,
    REAPER_WEB_EVENT_INPUT = 2,
    REAPER_WEB_EVENT_CHANGE = 3,
    REAPER_WEB_EVENT_SUBMIT = 4,
    REAPER_WEB_EVENT_FOCUS = 5,
    REAPER_WEB_EVENT_BLUR = 6,
    REAPER_WEB_EVENT_KEY_DOWN = 7,
    REAPER_WEB_EVENT_KEY_UP = 8,
    REAPER_WEB_EVENT_POINTER_DOWN = 9,
    REAPER_WEB_EVENT_POINTER_UP = 10,
    REAPER_WEB_EVENT_POINTER_MOVE = 11
} ReaperWebEventKind;

typedef enum {
    REAPER_WEB_PAYLOAD_NONE = 0,
    REAPER_WEB_PAYLOAD_BOOLEAN = 1,
    REAPER_WEB_PAYLOAD_I64 = 2,
    REAPER_WEB_PAYLOAD_F64 = 3,
    REAPER_WEB_PAYLOAD_TEXT = 4,
    REAPER_WEB_PAYLOAD_BYTES = 5
} ReaperWebPayloadKind;

/*
 * A host event is copied into the queue. Handler IDs are stable compiler
 * symbols, never JavaScript source or function pointers. Text payloads must
 * be valid UTF-8 before crossing this boundary. Larger text/byte payloads
 * carry an opaque host-owned payload_handle instead of being copied inline.
 * The host keeps that buffer alive while the event is queued and dispatched.
 */
typedef struct {
    uint64_t sequence;
    uint32_t node_id;
    uint32_t handler_id;
    uint16_t event_kind;
    uint16_t payload_kind;
    uint32_t payload_size;
    uint64_t payload_handle;
    uint8_t payload[REAPER_WEB_EVENT_PAYLOAD_CAPACITY];
} ReaperWebEvent;

/*
 * Single-owner bounded mailbox. The caller owns storage and serializes access;
 * this type deliberately provides no implicit threading or browser authority.
 */
typedef struct {
    ReaperWebEvent *storage;
    size_t capacity;
    size_t head;
    size_t count;
    uint64_t next_sequence;
} ReaperWebEventQueue;

/* Initialize a queue over caller-owned storage. */
int reaper_web_event_queue_init(
    ReaperWebEventQueue *queue,
    ReaperWebEvent *storage,
    size_t capacity
);

/*
 * Push copies event payload and assigns a monotonic sequence number.
 * On failure, the queue and sequence_out remain unchanged.
 */
int reaper_web_event_queue_push(
    ReaperWebEventQueue *queue,
    const ReaperWebEvent *event,
    uint64_t *sequence_out
);

/* Pop the oldest event. Returns 0 for an empty or invalid queue. */
int reaper_web_event_queue_pop(
    ReaperWebEventQueue *queue,
    ReaperWebEvent *event_out
);

/* Returns zero for an invalid queue. */
size_t reaper_web_event_queue_count(const ReaperWebEventQueue *queue);

#ifdef __cplusplus
}
#endif

#endif
