#include "reaper/web_frontend.h"

#include <math.h>
#include <string.h>

static int event_kind_valid(uint16_t kind) {
    return kind >= REAPER_WEB_EVENT_CLICK && kind <= REAPER_WEB_EVENT_POINTER_UP;
}

static int queue_valid(const ReaperWebEventQueue *queue) {
    return queue != NULL &&
           queue->storage != NULL &&
           queue->capacity > 0u &&
           queue->capacity <= REAPER_WEB_EVENT_QUEUE_MAX_CAPACITY &&
           queue->head < queue->capacity &&
           queue->count <= queue->capacity &&
           queue->next_sequence != 0u;
}

static int event_valid(const ReaperWebEvent *event) {
    double number;

    if (event == NULL || event->node_id == 0u || event->handler_id == 0u ||
        !event_kind_valid(event->event_kind) ||
        event_kind_valid(event->event_kind) == 0) {
        return 0;
    }

    switch (event->payload_kind) {
        case REAPER_WEB_PAYLOAD_NONE:
            return event->payload_size == 0u && event->payload_handle == 0u;
        case REAPER_WEB_PAYLOAD_BOOLEAN:
            return event->payload_size == 1u && event->payload_handle == 0u &&
                   event->payload[0] <= 1u;
        case REAPER_WEB_PAYLOAD_I64:
            return event->payload_size == sizeof(int64_t) && event->payload_handle == 0u;
        case REAPER_WEB_PAYLOAD_F64:
            if (event->payload_size != sizeof(double) || event->payload_handle != 0u) return 0;
            memcpy(&number, event->payload, sizeof(number));
            return isfinite(number) != 0;
        case REAPER_WEB_PAYLOAD_TEXT:
        case REAPER_WEB_PAYLOAD_BYTES:
            if (event->payload_size <= REAPER_WEB_EVENT_PAYLOAD_CAPACITY) {
                return event->payload_handle == 0u;
            }
            return event->payload_handle != 0u;
        default:
            return 0;
    }
}

int reaper_web_event_queue_init(
    ReaperWebEventQueue *queue,
    ReaperWebEvent *storage,
    size_t capacity
) {
    if (queue == NULL || storage == NULL || capacity == 0u ||
        capacity > REAPER_WEB_EVENT_QUEUE_MAX_CAPACITY) {
        return 0;
    }

    memset(storage, 0, capacity * sizeof(*storage));
    queue->storage = storage;
    queue->capacity = capacity;
    queue->head = 0u;
    queue->count = 0u;
    queue->next_sequence = 1u;
    return 1;
}

int reaper_web_event_queue_push(
    ReaperWebEventQueue *queue,
    const ReaperWebEvent *event,
    uint64_t *sequence_out
) {
    size_t tail;
    ReaperWebEvent stored;

    if (!queue_valid(queue) || !event_valid(event) || sequence_out == NULL ||
        queue->count == queue->capacity || queue->next_sequence == UINT64_MAX) {
        return 0;
    }

    tail = (queue->head + queue->count) % queue->capacity;
    stored = *event;
    stored.sequence = queue->next_sequence;

    queue->storage[tail] = stored;
    *sequence_out = queue->next_sequence;
    queue->next_sequence += 1u;
    queue->count += 1u;
    return 1;
}

int reaper_web_event_queue_pop(
    ReaperWebEventQueue *queue,
    ReaperWebEvent *event_out
) {
    if (!queue_valid(queue) || event_out == NULL || queue->count == 0u) {
        return 0;
    }

    *event_out = queue->storage[queue->head];
    memset(&queue->storage[queue->head], 0, sizeof(queue->storage[queue->head]));
    queue->head = (queue->head + 1u) % queue->capacity;
    queue->count -= 1u;
    return 1;
}

size_t reaper_web_event_queue_count(const ReaperWebEventQueue *queue) {
    return queue_valid(queue) ? queue->count : 0u;
}
