#include "reaper/gui_video_bridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned decoded; unsigned presented; } FakeState;
static uint8_t pixels[16] = {0};

static int decoder_open(void *context, const RveSourceV1 *source, void **stream) {
    (void)source; *stream = context; return 0;
}
static int decoder_info(void *context, void *stream, RveVideoInfoV1 *info) {
    (void)context; (void)stream;
    info->width=2u; info->height=2u; info->pixel_format=RVE_PIXEL_RGBA8;
    info->color_space=RVE_COLOR_SRGB; info->frame_rate=(RveRational){30,1};
    info->time_base=(RveRational){1,30}; info->duration_ticks=30; return 0;
}
static int decoder_next(void *context, void *stream, RveFrameV1 *frame) {
    FakeState *state=(FakeState *)context; (void)stream;
    if(state->decoded++) return 0;
    frame->width=2u; frame->height=2u; frame->pixel_format=RVE_PIXEL_RGBA8;
    frame->color_space=RVE_COLOR_SRGB; frame->plane_count=1u;
    frame->planes[0]=pixels; frame->strides[0]=8u; frame->plane_sizes[0]=sizeof(pixels);
    frame->duration_ticks=1; return 1;
}
static void decoder_close(void *context, void *stream) { assert(context==stream); }
static int presenter(void *context,uint32_t node_id,const RguiRect *rect,const RveFrameV1 *frame) {
    FakeState *state=(FakeState *)context;
    assert(node_id==2u && rect->width==320.0 && frame->width==2u);
    ++state->presented; return 0;
}
int main(void) {
    FakeState state={0};
    RveBackendV1 backend={0}; RveSourceV1 source={0}; RveSessionV1 session={0};
    RguiDocument document; RguiNode player; RguiVideoPresenterV1 output={0};
    RguiRect rect={0.0,0.0,320.0,180.0};
    backend.struct_size=(uint32_t)sizeof(backend); backend.abi_version=RVE_ABI_V1;
    backend.capabilities=RVE_CAP_VIDEO_DECODE; backend.name="bridge-test"; backend.context=&state;
    backend.open=decoder_open; backend.get_info=decoder_info; backend.next_frame=decoder_next; backend.close=decoder_close;
    source.struct_size=(uint32_t)sizeof(source); source.abi_version=RVE_ABI_V1;
    source.uri="memory://frame"; source.max_width=1920u; source.max_height=1080u; source.max_input_bytes=4096u;
    assert(rve_session_open(&session,&backend,&source)==RVE_STATUS_OK);
    assert(rgui_document_init(&document,1u,RGUI_COMPONENT_APPLICATION_WINDOW,640.0,360.0)==RGUI_STATUS_OK);
    assert(rgui_node_init(&player,2u,1u,RGUI_COMPONENT_VIDEO_PLAYER)==RGUI_STATUS_OK);
    player.frame=rect; player.flags=RGUI_NODE_VISIBLE|RGUI_NODE_ENABLED;
    assert(rgui_document_add(&document,&player)==RGUI_STATUS_OK);
    output.struct_size=(uint32_t)sizeof(output); output.abi_version=RGUI_VIDEO_BRIDGE_ABI_V1;
    output.context=&state; output.present_frame=presenter;
    assert(rgui_video_widget_present(&document,2u,&rect,&session,&output)==RGUI_VIDEO_STATUS_OK);
    assert(state.presented==1u);
    assert(rgui_video_widget_present(&document,2u,&rect,&session,&output)==RGUI_VIDEO_STATUS_END_OF_STREAM);
    rve_session_close(&session);
    puts("GUI video bridge tests passed");
    return 0;
}
