#ifndef REAPER_VIDEO_ENGINE_H
#define REAPER_VIDEO_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RVE_ABI_V1 1u
#define RVE_MAX_DIMENSION 16384u
#define RVE_MAX_URI_BYTES 4096u
#define RVE_MAX_MIME_BYTES 128u
#define RVE_MAX_PLANES 3u

typedef enum {
    RVE_STATUS_OK = 0,
    RVE_STATUS_INVALID_ARGUMENT,
    RVE_STATUS_UNSUPPORTED_ABI,
    RVE_STATUS_INVALID_STATE,
    RVE_STATUS_UNSUPPORTED_FORMAT,
    RVE_STATUS_UNSUPPORTED_OPERATION,
    RVE_STATUS_CAPABILITY_DENIED,
    RVE_STATUS_END_OF_STREAM,
    RVE_STATUS_BACKEND_FAILURE
} RveStatus;

typedef enum {
    RVE_PIXEL_RGBA8 = 1,
    RVE_PIXEL_BGRA8,
    RVE_PIXEL_RGBA16F,
    RVE_PIXEL_NV12,
    RVE_PIXEL_YUV420P,
    RVE_PIXEL_P010
} RvePixelFormat;

typedef enum {
    RVE_COLOR_UNKNOWN = 0,
    RVE_COLOR_SRGB,
    RVE_COLOR_BT709,
    RVE_COLOR_BT2020_PQ,
    RVE_COLOR_BT2020_HLG,
    RVE_COLOR_LINEAR_SRGB
} RveColorSpace;

enum {
    RVE_CAP_VIDEO_DECODE = 1u << 0,
    RVE_CAP_SEEK = 1u << 1,
    RVE_CAP_HARDWARE_DECODE = 1u << 2,
    RVE_CAP_ZERO_COPY = 1u << 3,
    RVE_CAP_HDR = 1u << 4,
    RVE_CAP_ASYNC = 1u << 5
};

enum {
    RVE_SOURCE_READ_ONLY = 1u << 0,
    RVE_FRAME_KEYFRAME = 1u << 0,
    RVE_FRAME_HARDWARE = 1u << 1
};

typedef struct {
    int64_t numerator;
    int64_t denominator;
} RveRational;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    const char *uri;
    const char *mime_type;
    uint32_t max_width;
    uint32_t max_height;
    uint32_t flags;
    uint32_t reserved2;
    uint64_t max_input_bytes;
} RveSourceV1;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t width;
    uint32_t height;
    RvePixelFormat pixel_format;
    RveColorSpace color_space;
    RveRational frame_rate;
    RveRational time_base;
    int64_t duration_ticks;
    uint64_t frame_count;
    uint32_t flags;
    uint32_t reserved2;
} RveVideoInfoV1;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t plane_count;
    uint32_t width;
    uint32_t height;
    RvePixelFormat pixel_format;
    RveColorSpace color_space;
    int64_t pts_ticks;
    int64_t duration_ticks;
    const uint8_t *planes[RVE_MAX_PLANES];
    size_t strides[RVE_MAX_PLANES];
    size_t plane_sizes[RVE_MAX_PLANES];
    uint32_t flags;
    uint32_t reserved;
} RveFrameV1;

/* The backend owns stream resources. Reaper owns validation and session state. */
typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t capabilities;
    const char *name;
    void *context;
    int (*open)(void *context, const RveSourceV1 *source, void **stream);
    int (*get_info)(void *context, void *stream, RveVideoInfoV1 *info);
    /* next_frame: 1 = frame, 0 = end of stream, negative = backend failure. */
    int (*next_frame)(void *context, void *stream, RveFrameV1 *frame);
    int (*seek)(void *context, void *stream, int64_t pts_ticks);
    void (*close)(void *context, void *stream);
} RveBackendV1;

typedef enum {
    RVE_SESSION_CLOSED = 0,
    RVE_SESSION_OPEN,
    RVE_SESSION_EOF,
    RVE_SESSION_FAILED
} RveSessionState;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t state;
    const RveBackendV1 *backend;
    void *stream;
    RveVideoInfoV1 info;
    uint64_t frames_read;
} RveSessionV1;

RveStatus rve_source_validate(const RveSourceV1 *source);
RveStatus rve_backend_validate(const RveBackendV1 *backend);
RveStatus rve_video_info_validate(const RveVideoInfoV1 *info);
RveStatus rve_frame_validate(const RveFrameV1 *frame);
RveStatus rve_session_open(RveSessionV1 *session, const RveBackendV1 *backend,
                           const RveSourceV1 *source);
RveStatus rve_session_next_frame(RveSessionV1 *session, RveFrameV1 *frame);
RveStatus rve_session_seek(RveSessionV1 *session, int64_t pts_ticks);
void rve_session_close(RveSessionV1 *session);
const char *rve_status_name(RveStatus status);

#ifdef __cplusplus
}
#endif

#endif
