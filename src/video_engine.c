#include "reaper/video_engine.h"

#include <string.h>

static int bounded_text(const char *text, size_t max_bytes, int allow_empty) {
    size_t index;
    if (text == NULL) return 0;
    if (!allow_empty && text[0] == '\0') return 0;
    for (index = 0u; index <= max_bytes; ++index) {
        unsigned char ch = (unsigned char)text[index];
        if (ch == 0u) return 1;
        if (index == max_bytes || ch < 0x20u || ch == 0x7fu) return 0;
    }
    return 0;
}

static int rational_valid(RveRational value) {
    return value.numerator > 0 && value.denominator > 0 &&
           value.denominator <= 1000000000LL;
}

static int pixel_format_valid(RvePixelFormat format) {
    return format >= RVE_PIXEL_RGBA8 && format <= RVE_PIXEL_P010;
}

RveStatus rve_source_validate(const RveSourceV1 *source) {
    if (source == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (source->struct_size != (uint32_t)sizeof(*source) ||
        source->abi_version != RVE_ABI_V1 || source->reserved != 0u ||
        source->reserved2 != 0u) return RVE_STATUS_UNSUPPORTED_ABI;
    if (!bounded_text(source->uri, RVE_MAX_URI_BYTES, 0) ||
        (source->mime_type != NULL &&
         !bounded_text(source->mime_type, RVE_MAX_MIME_BYTES, 1))) {
        return RVE_STATUS_INVALID_ARGUMENT;
    }
    if (source->max_width == 0u || source->max_height == 0u ||
        source->max_width > RVE_MAX_DIMENSION ||
        source->max_height > RVE_MAX_DIMENSION || source->max_input_bytes == 0u ||
        (source->flags & ~(uint32_t)RVE_SOURCE_READ_ONLY) != 0u) {
        return RVE_STATUS_INVALID_ARGUMENT;
    }
    return RVE_STATUS_OK;
}

RveStatus rve_backend_validate(const RveBackendV1 *backend) {
    if (backend == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (backend->struct_size != (uint32_t)sizeof(*backend) ||
        backend->abi_version != RVE_ABI_V1 || backend->reserved != 0u) {
        return RVE_STATUS_UNSUPPORTED_ABI;
    }
    if (!bounded_text(backend->name, 64u, 0) ||
        (backend->capabilities & ~((uint32_t)(RVE_CAP_VIDEO_DECODE | RVE_CAP_SEEK |
          RVE_CAP_HARDWARE_DECODE | RVE_CAP_ZERO_COPY | RVE_CAP_HDR | RVE_CAP_ASYNC))) != 0u ||
        (backend->capabilities & RVE_CAP_VIDEO_DECODE) == 0u ||
        backend->open == NULL || backend->get_info == NULL ||
        backend->next_frame == NULL || backend->close == NULL ||
        (((backend->capabilities & RVE_CAP_SEEK) != 0u) != (backend->seek != NULL))) {
        return RVE_STATUS_INVALID_ARGUMENT;
    }
    return RVE_STATUS_OK;
}

RveStatus rve_video_info_validate(const RveVideoInfoV1 *info) {
    if (info == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (info->struct_size != (uint32_t)sizeof(*info) ||
        info->abi_version != RVE_ABI_V1 || info->reserved != 0u ||
        info->reserved2 != 0u) return RVE_STATUS_UNSUPPORTED_ABI;
    if (info->width == 0u || info->height == 0u ||
        info->width > RVE_MAX_DIMENSION || info->height > RVE_MAX_DIMENSION ||
        !pixel_format_valid(info->pixel_format) ||
        info->color_space < RVE_COLOR_UNKNOWN || info->color_space > RVE_COLOR_LINEAR_SRGB ||
        !rational_valid(info->frame_rate) || !rational_valid(info->time_base) ||
        info->duration_ticks < 0) return RVE_STATUS_INVALID_ARGUMENT;
    return RVE_STATUS_OK;
}

static RveStatus validate_plane(const RveFrameV1 *frame, uint16_t plane,
                                size_t minimum_row_bytes, size_t rows) {
    size_t required;
    if (frame->planes[plane] == NULL || frame->strides[plane] < minimum_row_bytes ||
        rows == 0u) return RVE_STATUS_INVALID_ARGUMENT;
    if (frame->strides[plane] > SIZE_MAX / rows) return RVE_STATUS_INVALID_ARGUMENT;
    required = frame->strides[plane] * rows;
    if (frame->plane_sizes[plane] < required) return RVE_STATUS_INVALID_ARGUMENT;
    return RVE_STATUS_OK;
}

RveStatus rve_frame_validate(const RveFrameV1 *frame) {
    size_t width;
    size_t height;
    size_t chroma_width;
    size_t chroma_height;
    RveStatus status;
    if (frame == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (frame->struct_size != (uint32_t)sizeof(*frame) ||
        frame->abi_version != RVE_ABI_V1 || frame->reserved != 0u) {
        return RVE_STATUS_UNSUPPORTED_ABI;
    }
    if (frame->width == 0u || frame->height == 0u ||
        frame->width > RVE_MAX_DIMENSION || frame->height > RVE_MAX_DIMENSION ||
        !pixel_format_valid(frame->pixel_format) ||
        frame->color_space < RVE_COLOR_UNKNOWN || frame->color_space > RVE_COLOR_LINEAR_SRGB ||
        frame->duration_ticks < 0 ||
        (frame->flags & ~(uint32_t)(RVE_FRAME_KEYFRAME | RVE_FRAME_HARDWARE)) != 0u) {
        return RVE_STATUS_INVALID_ARGUMENT;
    }
    width = (size_t)frame->width;
    height = (size_t)frame->height;
    chroma_width = (width + 1u) / 2u;
    chroma_height = (height + 1u) / 2u;
    switch (frame->pixel_format) {
        case RVE_PIXEL_RGBA8:
        case RVE_PIXEL_BGRA8:
            if (frame->plane_count != 1u || width > SIZE_MAX / 4u) return RVE_STATUS_INVALID_ARGUMENT;
            return validate_plane(frame, 0u, width * 4u, height);
        case RVE_PIXEL_RGBA16F:
            if (frame->plane_count != 1u || width > SIZE_MAX / 8u) return RVE_STATUS_INVALID_ARGUMENT;
            return validate_plane(frame, 0u, width * 8u, height);
        case RVE_PIXEL_NV12:
            if (frame->plane_count != 2u || chroma_width > SIZE_MAX / 2u) return RVE_STATUS_INVALID_ARGUMENT;
            status = validate_plane(frame, 0u, width, height);
            if (status != RVE_STATUS_OK) return status;
            return validate_plane(frame, 1u, chroma_width * 2u, chroma_height);
        case RVE_PIXEL_YUV420P:
            if (frame->plane_count != 3u) return RVE_STATUS_INVALID_ARGUMENT;
            status = validate_plane(frame, 0u, width, height);
            if (status != RVE_STATUS_OK) return status;
            status = validate_plane(frame, 1u, chroma_width, chroma_height);
            if (status != RVE_STATUS_OK) return status;
            return validate_plane(frame, 2u, chroma_width, chroma_height);
        case RVE_PIXEL_P010:
            if (frame->plane_count != 2u || width > SIZE_MAX / 2u || chroma_width > SIZE_MAX / 4u) return RVE_STATUS_INVALID_ARGUMENT;
            status = validate_plane(frame, 0u, width * 2u, height);
            if (status != RVE_STATUS_OK) return status;
            return validate_plane(frame, 1u, chroma_width * 4u, chroma_height);
        default:
            return RVE_STATUS_UNSUPPORTED_FORMAT;
    }
}

RveStatus rve_session_open(RveSessionV1 *session, const RveBackendV1 *backend,
                           const RveSourceV1 *source) {
    RveStatus status;
    void *stream = NULL;
    RveVideoInfoV1 info;
    if (session == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (session->state != RVE_SESSION_CLOSED && session->state != 0u) {
        return RVE_STATUS_INVALID_STATE;
    }
    status = rve_backend_validate(backend);
    if (status != RVE_STATUS_OK) return status;
    status = rve_source_validate(source);
    if (status != RVE_STATUS_OK) return status;
    if (backend->open(backend->context, source, &stream) != 0 || stream == NULL) {
        if (stream != NULL) backend->close(backend->context, stream);
        return RVE_STATUS_BACKEND_FAILURE;
    }
    memset(&info, 0, sizeof(info));
    info.struct_size = (uint32_t)sizeof(info);
    info.abi_version = RVE_ABI_V1;
    if (backend->get_info(backend->context, stream, &info) != 0) {
        backend->close(backend->context, stream);
        return RVE_STATUS_BACKEND_FAILURE;
    }
    status = rve_video_info_validate(&info);
    if (status != RVE_STATUS_OK || info.width > source->max_width ||
        info.height > source->max_height ||
        ((info.color_space == RVE_COLOR_BT2020_PQ || info.color_space == RVE_COLOR_BT2020_HLG) &&
         (backend->capabilities & RVE_CAP_HDR) == 0u)) {
        backend->close(backend->context, stream);
        return status == RVE_STATUS_OK ? RVE_STATUS_INVALID_ARGUMENT : status;
    }
    memset(session, 0, sizeof(*session));
    session->struct_size = (uint32_t)sizeof(*session);
    session->abi_version = RVE_ABI_V1;
    session->state = RVE_SESSION_OPEN;
    session->backend = backend;
    session->stream = stream;
    session->info = info;
    return RVE_STATUS_OK;
}

RveStatus rve_session_next_frame(RveSessionV1 *session, RveFrameV1 *frame) {
    int result;
    RveStatus status;
    if (session == NULL || frame == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (session->struct_size != (uint32_t)sizeof(*session) ||
        session->abi_version != RVE_ABI_V1) return RVE_STATUS_UNSUPPORTED_ABI;
    if (session->state == RVE_SESSION_EOF) return RVE_STATUS_END_OF_STREAM;
    if (session->state != RVE_SESSION_OPEN || session->backend == NULL || session->stream == NULL) {
        return RVE_STATUS_INVALID_STATE;
    }
    memset(frame, 0, sizeof(*frame));
    frame->struct_size = (uint32_t)sizeof(*frame);
    frame->abi_version = RVE_ABI_V1;
    result = session->backend->next_frame(session->backend->context, session->stream, frame);
    if (result == 0) {
        session->state = RVE_SESSION_EOF;
        return RVE_STATUS_END_OF_STREAM;
    }
    if (result < 0) {
        session->state = RVE_SESSION_FAILED;
        return RVE_STATUS_BACKEND_FAILURE;
    }
    status = rve_frame_validate(frame);
    if (status != RVE_STATUS_OK || frame->width != session->info.width ||
        frame->height != session->info.height ||
        frame->pixel_format != session->info.pixel_format ||
        frame->color_space != session->info.color_space ||
        ((frame->flags & RVE_FRAME_HARDWARE) != 0u &&
         (session->backend->capabilities & RVE_CAP_HARDWARE_DECODE) == 0u)) {
        session->state = RVE_SESSION_FAILED;
        return status == RVE_STATUS_OK ? RVE_STATUS_INVALID_ARGUMENT : status;
    }
    ++session->frames_read;
    return RVE_STATUS_OK;
}

RveStatus rve_session_seek(RveSessionV1 *session, int64_t pts_ticks) {
    if (session == NULL) return RVE_STATUS_INVALID_ARGUMENT;
    if (session->struct_size != (uint32_t)sizeof(*session) ||
        session->abi_version != RVE_ABI_V1) return RVE_STATUS_UNSUPPORTED_ABI;
    if ((session->state != RVE_SESSION_OPEN && session->state != RVE_SESSION_EOF) ||
        session->backend == NULL || session->stream == NULL) return RVE_STATUS_INVALID_STATE;
    if ((session->backend->capabilities & RVE_CAP_SEEK) == 0u ||
        session->backend->seek == NULL) return RVE_STATUS_UNSUPPORTED_OPERATION;
    if (pts_ticks < 0 || (session->info.duration_ticks > 0 &&
        pts_ticks > session->info.duration_ticks)) return RVE_STATUS_INVALID_ARGUMENT;
    if (session->backend->seek(session->backend->context, session->stream, pts_ticks) != 0) {
        return RVE_STATUS_BACKEND_FAILURE;
    }
    session->state = RVE_SESSION_OPEN;
    session->frames_read = 0u;
    return RVE_STATUS_OK;
}

void rve_session_close(RveSessionV1 *session) {
    if (session == NULL) return;
    if (session->struct_size == (uint32_t)sizeof(*session) &&
        session->abi_version == RVE_ABI_V1 && session->backend != NULL &&
        session->stream != NULL && session->backend->close != NULL) {
        session->backend->close(session->backend->context, session->stream);
    }
    memset(session, 0, sizeof(*session));
}

const char *rve_status_name(RveStatus status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "unsupported-abi", "invalid-state",
        "unsupported-format", "unsupported-operation", "capability-denied",
        "end-of-stream", "backend-failure"
    };
    if ((unsigned)status >= (sizeof(names) / sizeof(names[0]))) return "unknown-status";
    return names[(unsigned)status];
}
