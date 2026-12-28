#include "reaper/video_engine.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned next_index;
    unsigned open_count;
    unsigned close_count;
    int corrupt_frame;
} FakeDecoder;

static uint8_t pixels[16] = {0};

static int fake_open(void *context, const RveSourceV1 *source, void **stream) {
    FakeDecoder *decoder = (FakeDecoder *)context;
    assert(source->uri != NULL);
    ++decoder->open_count;
    *stream = decoder;
    return 0;
}

static int fake_info(void *context, void *stream, RveVideoInfoV1 *info) {
    (void)context;
    assert(stream != NULL);
    info->width = 2u;
    info->height = 2u;
    info->pixel_format = RVE_PIXEL_RGBA8;
    info->color_space = RVE_COLOR_SRGB;
    info->frame_rate = (RveRational){24, 1};
    info->time_base = (RveRational){1, 24};
    info->duration_ticks = 48;
    info->frame_count = 2u;
    return 0;
}

static int fake_next(void *context, void *stream, RveFrameV1 *frame) {
    FakeDecoder *decoder = (FakeDecoder *)context;
    assert(stream == context);
    if (decoder->next_index >= 2u) return 0;
    frame->width = 2u;
    frame->height = 2u;
    frame->pixel_format = RVE_PIXEL_RGBA8;
    frame->color_space = RVE_COLOR_SRGB;
    frame->plane_count = 1u;
    frame->pts_ticks = (int64_t)decoder->next_index;
    frame->duration_ticks = 1;
    frame->planes[0] = pixels;
    frame->strides[0] = decoder->corrupt_frame ? 4u : 8u;
    frame->plane_sizes[0] = sizeof(pixels);
    ++decoder->next_index;
    return 1;
}

static int fake_seek(void *context, void *stream, int64_t ticks) {
    FakeDecoder *decoder = (FakeDecoder *)context;
    assert(stream == context);
    decoder->next_index = (unsigned)ticks;
    return 0;
}

static void fake_close(void *context, void *stream) {
    FakeDecoder *decoder = (FakeDecoder *)context;
    assert(stream == context);
    ++decoder->close_count;
}

static RveBackendV1 make_backend(FakeDecoder *decoder) {
    RveBackendV1 backend = {0};
    backend.struct_size = (uint32_t)sizeof(backend);
    backend.abi_version = RVE_ABI_V1;
    backend.capabilities = RVE_CAP_VIDEO_DECODE | RVE_CAP_SEEK;
    backend.name = "test-decoder";
    backend.context = decoder;
    backend.open = fake_open;
    backend.get_info = fake_info;
    backend.next_frame = fake_next;
    backend.seek = fake_seek;
    backend.close = fake_close;
    return backend;
}

static RveSourceV1 make_source(void) {
    RveSourceV1 source = {0};
    source.struct_size = (uint32_t)sizeof(source);
    source.abi_version = RVE_ABI_V1;
    source.uri = "file:///fixtures/two-frames.rgba";
    source.mime_type = "video/x-test-rgba";
    source.max_width = 1920u;
    source.max_height = 1080u;
    source.flags = RVE_SOURCE_READ_ONLY;
    source.max_input_bytes = 1024u * 1024u;
    return source;
}

static void test_open_read_eof_seek_close(void) {
    FakeDecoder decoder = {0};
    RveBackendV1 backend = make_backend(&decoder);
    RveSourceV1 source = make_source();
    RveSessionV1 session = {0};
    RveFrameV1 frame;
    assert(rve_backend_validate(&backend) == RVE_STATUS_OK);
    assert(rve_source_validate(&source) == RVE_STATUS_OK);
    assert(rve_session_open(&session, &backend, &source) == RVE_STATUS_OK);
    assert(session.info.width == 2u && session.state == RVE_SESSION_OPEN);
    assert(rve_session_next_frame(&session, &frame) == RVE_STATUS_OK);
    assert(frame.planes[0] == pixels && session.frames_read == 1u);
    assert(rve_session_next_frame(&session, &frame) == RVE_STATUS_OK);
    assert(rve_session_next_frame(&session, &frame) == RVE_STATUS_END_OF_STREAM);
    assert(session.state == RVE_SESSION_EOF);
    assert(rve_session_seek(&session, 0) == RVE_STATUS_OK);
    assert(rve_session_next_frame(&session, &frame) == RVE_STATUS_OK);
    rve_session_close(&session);
    assert(decoder.open_count == 1u && decoder.close_count == 1u);
    assert(session.state == RVE_SESSION_CLOSED);
}

static void test_rejects_invalid_source_and_frame(void) {
    FakeDecoder decoder = {0};
    RveBackendV1 backend = make_backend(&decoder);
    RveSourceV1 source = make_source();
    RveSessionV1 session = {0};
    RveFrameV1 frame;
    decoder.corrupt_frame = 1;
    source.max_width = RVE_MAX_DIMENSION + 1u;
    assert(rve_source_validate(&source) == RVE_STATUS_INVALID_ARGUMENT);
    source = make_source();
    assert(rve_session_open(&session, &backend, &source) == RVE_STATUS_OK);
    assert(rve_session_next_frame(&session, &frame) == RVE_STATUS_INVALID_ARGUMENT);
    assert(session.state == RVE_SESSION_FAILED);
    rve_session_close(&session);
}

int main(void) {
    test_open_read_eof_seek_close();
    test_rejects_invalid_source_and_frame();
    puts("video engine tests passed");
    return 0;
}
