#ifndef HYR_ROLLBACK_H
#define HYR_ROLLBACK_H

#include "hyr/hyr.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_ROLLBACK_MAX_PLAYERS 8u

typedef struct HyrRollbackEntry {
    uint64_t tick;
    uint32_t valid;
    HyrWorld snapshot;
} HyrRollbackEntry;

/* Caller supplies entries. Keep all texture buffers referenced by snapshots
 * alive and immutable until those entries are discarded or the buffer closes. */
typedef struct HyrRollbackBuffer {
    HyrRollbackEntry *entries;
    size_t capacity;
    size_t next_write;
    size_t count;
    uint64_t world_id;
} HyrRollbackBuffer;

typedef struct HyrNetInputFrame {
    uint64_t tick;
    uint64_t sequence;
    uint32_t player_id;
    uint32_t buttons;
    int16_t axis_x;
    int16_t axis_y;
} HyrNetInputFrame;

typedef struct HyrInputTimeline {
    HyrNetInputFrame *frames;
    size_t capacity;
    size_t count;
    uint64_t latest_sequence[HYR_ROLLBACK_MAX_PLAYERS];
} HyrInputTimeline;

#define HYR_NET_PACKET_MAX_FRAMES 64u
#define HYR_NET_PACKET_HEADER_BYTES 40u
#define HYR_NET_PACKET_FRAME_BYTES 28u
#define HYR_NET_PACKET_TRAILER_BYTES 4u
#define HYR_NET_PACKET_MAX_BYTES (HYR_NET_PACKET_HEADER_BYTES + \
    HYR_NET_PACKET_MAX_FRAMES * HYR_NET_PACKET_FRAME_BYTES + \
    HYR_NET_PACKET_TRAILER_BYTES)

typedef struct HyrNetPacketInfo {
    uint64_t session_id;
    uint64_t packet_sequence;
    uint32_t frame_count;
} HyrNetPacketInfo;

/* Versioned little-endian input-frame packet. CRC32 detects accidental
 * corruption only; the transport host must authenticate the sender and packet. */
HyrStatus hyr_net_input_packet_encode(
    uint64_t session_id,
    uint64_t packet_sequence,
    const HyrNetInputFrame *frames,
    size_t frame_count,
    uint8_t *output,
    size_t output_capacity,
    size_t *required_bytes);
HyrStatus hyr_net_input_packet_decode(
    const uint8_t *encoded,
    size_t encoded_bytes,
    uint64_t expected_session_id,
    HyrNetInputFrame *out_frames,
    size_t frame_capacity,
    size_t *out_frame_count,
    HyrNetPacketInfo *out_info);

HyrStatus hyr_rollback_init(
    HyrRollbackBuffer *buffer,
    HyrRollbackEntry *storage,
    size_t capacity,
    uint64_t world_id);
HyrStatus hyr_rollback_capture(HyrRollbackBuffer *buffer, const HyrWorld *world);
HyrStatus hyr_rollback_restore(HyrRollbackBuffer *buffer, HyrWorld *world, uint64_t tick);
HyrStatus hyr_rollback_discard_after(HyrRollbackBuffer *buffer, uint64_t tick);
HyrStatus hyr_input_timeline_init(
    HyrInputTimeline *timeline,
    HyrNetInputFrame *storage,
    size_t capacity);
HyrStatus hyr_input_timeline_submit(
    HyrInputTimeline *timeline,
    HyrNetInputFrame frame);
HyrStatus hyr_input_timeline_get(
    const HyrInputTimeline *timeline,
    uint64_t tick,
    uint32_t player_id,
    HyrNetInputFrame *out_frame);
HyrStatus hyr_input_timeline_discard_before(HyrInputTimeline *timeline, uint64_t tick);

#ifdef __cplusplus
}
#endif
#endif
