#include "hyr/hyr_rollback.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

HyrStatus hyr_rollback_init(
    HyrRollbackBuffer *buffer,
    HyrRollbackEntry *storage,
    size_t capacity,
    uint64_t world_id) {
    if (buffer == NULL || storage == NULL || capacity == 0u ||
        capacity > 256u || world_id == 0u) return HYR_INVALID;
    memset(buffer, 0, sizeof(*buffer));
    memset(storage, 0, capacity * sizeof(*storage));
    buffer->entries = storage;
    buffer->capacity = capacity;
    buffer->world_id = world_id;
    return HYR_OK;
}

HyrStatus hyr_rollback_capture(HyrRollbackBuffer *buffer, const HyrWorld *world) {
    HyrRollbackEntry *entry;
    uint64_t hash;
    size_t index;
    if (buffer == NULL || world == NULL || buffer->entries == NULL ||
        buffer->capacity == 0u || world->world_id != buffer->world_id) {
        return HYR_INVALID;
    }
    if (hyr_world_state_hash(world, &hash) != HYR_OK) return HYR_INVALID;
    (void)hash;

    for (index = 0u; index < buffer->capacity; ++index) {
        entry = &buffer->entries[index];
        if (entry->valid == 1u && entry->tick == world->tick) {
            entry->snapshot = *world;
            return HYR_OK;
        }
    }

    entry = &buffer->entries[buffer->next_write];
    entry->snapshot = *world;
    entry->tick = world->tick;
    entry->valid = 1u;
    if (buffer->count < buffer->capacity) ++buffer->count;

    for (index = 1u; index <= buffer->capacity; ++index) {
        size_t candidate = (buffer->next_write + index) % buffer->capacity;
        if (buffer->entries[candidate].valid == 0u) {
            buffer->next_write = candidate;
            return HYR_OK;
        }
    }
    buffer->next_write = (buffer->next_write + 1u) % buffer->capacity;
    return HYR_OK;
}
HyrStatus hyr_rollback_restore(
    HyrRollbackBuffer *buffer,
    HyrWorld *world,
    uint64_t tick) {
    size_t index;
    if (buffer == NULL || world == NULL || buffer->entries == NULL ||
        world->world_id != buffer->world_id) return HYR_INVALID;
    for (index = 0u; index < buffer->capacity; ++index) {
        const HyrRollbackEntry *entry = &buffer->entries[index];
        if (entry->valid == 1u && entry->tick == tick) {
            if (entry->snapshot.world_id != world->world_id) return HYR_STALE;
            *world = entry->snapshot;
            return HYR_OK;
        }
    }
    return HYR_STALE;
}

HyrStatus hyr_rollback_discard_after(HyrRollbackBuffer *buffer, uint64_t tick) {
    size_t index;
    size_t kept = 0u;
    size_t first_empty = buffer != NULL ? buffer->capacity : 0u;
    if (buffer == NULL || buffer->entries == NULL) return HYR_INVALID;
    for (index = 0u; index < buffer->capacity; ++index) {
        HyrRollbackEntry *entry = &buffer->entries[index];
        if (entry->valid == 1u && entry->tick > tick) {
            entry->valid = 0u;
        }
        if (entry->valid == 1u) {
            ++kept;
        } else if (first_empty == buffer->capacity) {
            first_empty = index;
        }
    }
    buffer->count = kept;
    if (first_empty < buffer->capacity) buffer->next_write = first_empty;
    return HYR_OK;
}
HyrStatus hyr_input_timeline_init(
    HyrInputTimeline *timeline,
    HyrNetInputFrame *storage,
    size_t capacity) {
    if (timeline == NULL || storage == NULL || capacity == 0u ||
        capacity > 65536u) return HYR_INVALID;
    memset(timeline, 0, sizeof(*timeline));
    memset(storage, 0, capacity * sizeof(*storage));
    timeline->frames = storage;
    timeline->capacity = capacity;
    return HYR_OK;
}

HyrStatus hyr_input_timeline_submit(
    HyrInputTimeline *timeline,
    HyrNetInputFrame frame) {
    size_t index;
    size_t insert_at;
    if (timeline == NULL || timeline->frames == NULL ||
        frame.player_id >= HYR_ROLLBACK_MAX_PLAYERS || frame.sequence == 0u) return HYR_INVALID;

    if (frame.sequence <= timeline->latest_sequence[frame.player_id]) return HYR_STALE;
    if (timeline->count >= timeline->capacity) return HYR_CAPACITY;

    insert_at = timeline->count;
    for (index = 0u; index < timeline->count; ++index) {
        const HyrNetInputFrame *existing = &timeline->frames[index];
        if (existing->player_id == frame.player_id && existing->tick == frame.tick) {
            /* A corrected frame replaces the earlier value for that player/tick. */
            timeline->frames[index] = frame;
            timeline->latest_sequence[frame.player_id] = frame.sequence;
            return HYR_OK;
        }
        if (existing->tick > frame.tick ||
            (existing->tick == frame.tick && existing->player_id > frame.player_id)) {
            insert_at = index;
            break;
        }
    }
    for (index = timeline->count; index > insert_at; --index) {
        timeline->frames[index] = timeline->frames[index - 1u];
    }
    timeline->frames[insert_at] = frame;
    ++timeline->count;
    timeline->latest_sequence[frame.player_id] = frame.sequence;
    return HYR_OK;
}

HyrStatus hyr_input_timeline_get(
    const HyrInputTimeline *timeline,
    uint64_t tick,
    uint32_t player_id,
    HyrNetInputFrame *out_frame) {
    size_t index;
    if (timeline == NULL || timeline->frames == NULL || out_frame == NULL ||
        player_id >= HYR_ROLLBACK_MAX_PLAYERS) return HYR_INVALID;
    for (index = 0u; index < timeline->count; ++index) {
        const HyrNetInputFrame *frame = &timeline->frames[index];
        if (frame->tick == tick && frame->player_id == player_id) {
            *out_frame = *frame;
            return HYR_OK;
        }
    }
    return HYR_STALE;
}

HyrStatus hyr_input_timeline_discard_before(HyrInputTimeline *timeline, uint64_t tick) {
    size_t read_index;
    size_t write_index = 0u;
    if (timeline == NULL || timeline->frames == NULL) return HYR_INVALID;
    for (read_index = 0u; read_index < timeline->count; ++read_index) {
        if (timeline->frames[read_index].tick >= tick) {
            if (write_index != read_index) {
                timeline->frames[write_index] = timeline->frames[read_index];
            }
            ++write_index;
        }
    }
    timeline->count = write_index;
    return HYR_OK;
}

static void net_put_u16(uint8_t **cursor, uint16_t value) {
    *(*cursor)++ = (uint8_t)value;
    *(*cursor)++ = (uint8_t)(value >> 8);
}

static void net_put_u32(uint8_t **cursor, uint32_t value) {
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static void net_put_u64(uint8_t **cursor, uint64_t value) {
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        *(*cursor)++ = (uint8_t)(value >> shift);
    }
}

static uint16_t net_get_u16(const uint8_t **cursor) {
    uint16_t value = (uint16_t)((uint16_t)(*cursor)[0] |
        ((uint16_t)(*cursor)[1] << 8));
    *cursor += 2;
    return value;
}

static uint32_t net_get_u32(const uint8_t **cursor) {
    uint32_t value = (uint32_t)(*cursor)[0] |
        ((uint32_t)(*cursor)[1] << 8) |
        ((uint32_t)(*cursor)[2] << 16) |
        ((uint32_t)(*cursor)[3] << 24);
    *cursor += 4;
    return value;
}

static uint64_t net_get_u64(const uint8_t **cursor) {
    uint64_t value = 0u;
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        value |= (uint64_t)(*cursor)[0] << shift;
        ++(*cursor);
    }
    return value;
}

static uint32_t net_crc32(const uint8_t *bytes, size_t length) {
    uint32_t crc = UINT32_C(0xffffffff);
    size_t index;
    for (index = 0u; index < length; ++index) {
        uint32_t bit;
        crc ^= bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return ~crc;
}

static int net_frames_valid(const HyrNetInputFrame *frames, size_t count) {
    uint64_t latest_sequence[HYR_ROLLBACK_MAX_PLAYERS] = {0u};
    uint64_t previous_tick = 0u;
    uint32_t previous_player = 0u;
    size_t index;

    if (frames == NULL || count == 0u || count > HYR_NET_PACKET_MAX_FRAMES) {
        return 0;
    }
    for (index = 0u; index < count; ++index) {
        const HyrNetInputFrame *frame = &frames[index];
        if (frame->player_id >= HYR_ROLLBACK_MAX_PLAYERS || frame->sequence == 0u ||
            frame->sequence <= latest_sequence[frame->player_id]) {
            return 0;
        }
        if (index > 0u && (frame->tick < previous_tick ||
            (frame->tick == previous_tick && frame->player_id <= previous_player))) {
            return 0;
        }
        latest_sequence[frame->player_id] = frame->sequence;
        previous_tick = frame->tick;
        previous_player = frame->player_id;
    }
    return 1;
}

HyrStatus hyr_net_input_packet_encode(
    uint64_t session_id,
    uint64_t packet_sequence,
    const HyrNetInputFrame *frames,
    size_t frame_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes) {
    size_t payload_bytes;
    size_t required;
    uint8_t *cursor;
    size_t index;

    if (session_id == 0u || packet_sequence == 0u ||
        output == NULL || required_bytes == NULL ||
        !net_frames_valid(frames, frame_count)) return HYR_INVALID;
    {
        uintptr_t input_begin = (uintptr_t)frames;
        uintptr_t output_begin = (uintptr_t)output;
        size_t input_bytes = frame_count * sizeof(*frames);
        if (input_bytes > UINTPTR_MAX - input_begin ||
            output_capacity > UINTPTR_MAX - output_begin ||
            (input_begin < output_begin + output_capacity &&
             output_begin < input_begin + input_bytes)) {
            return HYR_INVALID;
        }
    }
    payload_bytes = frame_count * HYR_NET_PACKET_FRAME_BYTES;
    required = HYR_NET_PACKET_HEADER_BYTES + payload_bytes +
        HYR_NET_PACKET_TRAILER_BYTES;
    *required_bytes = required;
    if (output_capacity < required) return HYR_BUFFER_SMALL;

    cursor = output;
    memcpy(cursor, "HYRNET1\0", 8u);
    cursor += 8u;
    net_put_u32(&cursor, 1u);
    net_put_u32(&cursor, 0u);
    net_put_u64(&cursor, session_id);
    net_put_u64(&cursor, packet_sequence);
    net_put_u32(&cursor, (uint32_t)frame_count);
    net_put_u32(&cursor, (uint32_t)payload_bytes);

    for (index = 0u; index < frame_count; ++index) {
        const HyrNetInputFrame *frame = &frames[index];
        net_put_u64(&cursor, frame->tick);
        net_put_u64(&cursor, frame->sequence);
        net_put_u32(&cursor, frame->player_id);
        net_put_u32(&cursor, frame->buttons);
        net_put_u16(&cursor, (uint16_t)frame->axis_x);
        net_put_u16(&cursor, (uint16_t)frame->axis_y);
    }
    net_put_u32(&cursor, net_crc32(output, required - HYR_NET_PACKET_TRAILER_BYTES));
    return HYR_OK;
}

HyrStatus hyr_net_input_packet_decode(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint64_t expected_session_id,
    HyrNetInputFrame *out_frames,
    size_t frame_capacity,
    size_t *out_frame_count,
    HyrNetPacketInfo *out_info) {
    HyrNetInputFrame decoded[HYR_NET_PACKET_MAX_FRAMES];
    const uint8_t *cursor;
    uint32_t version;
    uint32_t flags;
    uint64_t session_id;
    uint64_t packet_sequence;
    uint32_t frame_count;
    uint32_t payload_bytes;
    uint32_t stored_crc;
    size_t expected_bytes;
    size_t index;

    if (encoded == NULL || expected_session_id == 0u ||
        out_frame_count == NULL || out_info == NULL ||
        (out_frames == NULL && frame_capacity != 0u)) return HYR_INVALID;
    if (encoded_bytes < HYR_NET_PACKET_HEADER_BYTES + HYR_NET_PACKET_TRAILER_BYTES) {
        return HYR_BUFFER_SMALL;
    }
    if (memcmp(encoded, "HYRNET1\0", 8u) != 0) return HYR_INVALID;
    cursor = encoded + 8u;
    version = net_get_u32(&cursor);
    flags = net_get_u32(&cursor);
    session_id = net_get_u64(&cursor);
    packet_sequence = net_get_u64(&cursor);
    frame_count = net_get_u32(&cursor);
    payload_bytes = net_get_u32(&cursor);

    if (version != 1u || flags != 0u ||
        session_id != expected_session_id || packet_sequence == 0u ||
        frame_count == 0u || frame_count > HYR_NET_PACKET_MAX_FRAMES ||
        payload_bytes != frame_count * HYR_NET_PACKET_FRAME_BYTES) {
        return session_id != expected_session_id ? HYR_STALE : HYR_INVALID;
    }
    expected_bytes = HYR_NET_PACKET_HEADER_BYTES + (size_t)payload_bytes +
        HYR_NET_PACKET_TRAILER_BYTES;
    if (encoded_bytes != expected_bytes) return HYR_INVALID;
    stored_crc = (uint32_t)encoded[expected_bytes - 4u] |
        ((uint32_t)encoded[expected_bytes - 3u] << 8) |
        ((uint32_t)encoded[expected_bytes - 2u] << 16) |
        ((uint32_t)encoded[expected_bytes - 1u] << 24);
    if (net_crc32(encoded, expected_bytes - 4u) != stored_crc) return HYR_INVALID;

    *out_frame_count = frame_count;
    if (frame_capacity < frame_count) return HYR_BUFFER_SMALL;

    for (index = 0u; index < frame_count; ++index) {
        uint16_t raw_x;
        uint16_t raw_y;
        int32_t signed_x;
        int32_t signed_y;
        decoded[index].tick = net_get_u64(&cursor);
        decoded[index].sequence = net_get_u64(&cursor);
        decoded[index].player_id = net_get_u32(&cursor);
        decoded[index].buttons = net_get_u32(&cursor);
        raw_x = net_get_u16(&cursor);
        raw_y = net_get_u16(&cursor);
        signed_x = raw_x <= INT16_MAX ? (int32_t)raw_x : (int32_t)raw_x - 65536;
        signed_y = raw_y <= INT16_MAX ? (int32_t)raw_y : (int32_t)raw_y - 65536;
        decoded[index].axis_x = (int16_t)signed_x;
        decoded[index].axis_y = (int16_t)signed_y;
    }
    if (!net_frames_valid(decoded, frame_count)) return HYR_INVALID;

    memcpy(out_frames, decoded, (size_t)frame_count * sizeof(decoded[0]));
    *out_info = (HyrNetPacketInfo){session_id, packet_sequence, frame_count};
    return HYR_OK;
}
