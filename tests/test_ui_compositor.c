#include "reaper/ui_compositor.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_complex_svg(void) {
    const ReaperUiCompGradientStop stops[] = {
        {0.0, {255u, 230u, 0u, 255u}},
        {0.55, {232u, 180u, 48u, 240u}},
        {1.0, {30u, 32u, 36u, 255u}}
    };
    const ReaperUiCompPathSegment path[] = {
        {REAPER_UI_COMP_PATH_MOVE, 34.0, 120.0, 0, 0, 0, 0},
        {REAPER_UI_COMP_PATH_CUBIC, 70.0, 30.0, 150.0, 30.0, 190.0, 120.0},
        {REAPER_UI_COMP_PATH_LINE, 154.0, 120.0, 0, 0, 0, 0},
        {REAPER_UI_COMP_PATH_QUAD, 95.0, 160.0, 34.0, 120.0, 0, 0},
        {REAPER_UI_COMP_PATH_CLOSE, 0, 0, 0, 0, 0, 0}
    };
    ReaperUiCompCommand commands[3];
    ReaperUiCompositorDesc description;
    char *svg = (char *)malloc(32768u);
    size_t bytes = 0u;
    assert(svg != NULL);
    memset(commands, 0, sizeof commands);

    commands[0].kind = REAPER_UI_COMP_ROUNDED_RECT;
    commands[0].bounds = (ReaperUiCompRect){16.0, 16.0, 288.0, 168.0};
    commands[0].corner_radius = 18.0;
    commands[0].opacity = 1.0;
    commands[0].fill.kind = REAPER_UI_COMP_PAINT_LINEAR;
    commands[0].fill.x1 = 16.0;
    commands[0].fill.y1 = 16.0;
    commands[0].fill.x2 = 304.0;
    commands[0].fill.y2 = 184.0;
    commands[0].fill.stops = stops;
    commands[0].fill.stop_count = 3u;
    commands[0].stroke = (ReaperUiCompStroke){{240u, 240u, 240u, 100u}, 1.0};
    commands[0].shadow = (ReaperUiCompShadow){1, 0.0, 8.0, 12.0, 2.0, {0u, 0u, 0u, 120u}};
    commands[0].has_clip = 1;
    commands[0].clip = (ReaperUiCompRect){0.0, 0.0, 320.0, 200.0};

    commands[1].kind = REAPER_UI_COMP_PATH;
    commands[1].opacity = 0.92;
    commands[1].fill.kind = REAPER_UI_COMP_PAINT_RADIAL;
    commands[1].fill.x1 = 100.0;
    commands[1].fill.y1 = 92.0;
    commands[1].fill.x2 = 100.0;
    commands[1].fill.y2 = 92.0;
    commands[1].fill.radius = 92.0;
    commands[1].fill.stops = stops;
    commands[1].fill.stop_count = 3u;
    commands[1].path = path;
    commands[1].path_count = sizeof path / sizeof path[0];
    commands[1].fill_rule = REAPER_UI_COMP_FILL_EVENODD;
    commands[1].has_transform = 1;
    commands[1].transform = (ReaperUiCompTransform){1.0, 0.0, 0.0, 1.0, 18.0, 0.0};

    commands[2].kind = REAPER_UI_COMP_ELLIPSE;
    commands[2].bounds = (ReaperUiCompRect){220.0, 48.0, 52.0, 52.0};
    commands[2].opacity = 0.8;
    commands[2].fill.kind = REAPER_UI_COMP_PAINT_SOLID;
    commands[2].fill.color = (ReaperUiCompColor){245u, 245u, 240u, 220u};
    commands[2].blend = REAPER_UI_COMP_BLEND_SCREEN;

    description.abi_version = REAPER_UI_COMPOSITOR_ABI_V1;
    description.width = 320.0;
    description.height = 200.0;
    description.background = (ReaperUiCompColor){12u, 14u, 16u, 255u};
    description.commands = commands;
    description.command_count = 3u;

    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_OK);
    assert(reaper_ui_compositor_render_svg(&description, svg, 32768u, &bytes) == REAPER_UI_COMP_OK);
    assert(bytes > 0u && strlen(svg) == bytes);
    assert(strstr(svg, "linearGradient") != NULL);
    assert(strstr(svg, "radialGradient") != NULL);
    assert(strstr(svg, "feGaussianBlur") != NULL);
    assert(strstr(svg, "clipPath") != NULL);
    assert(strstr(svg, "matrix(1.000000 0.000000 0.000000 1.000000 18.000000 0.000000)") != NULL);
    assert(strstr(svg, "fill-rule=\"evenodd\"") != NULL);
    assert(strstr(svg, "mix-blend-mode:screen") != NULL);
    assert(strstr(svg, "</svg>") != NULL);
    free(svg);
}

static void test_rejects_unsafe_or_malformed_data(void) {
    ReaperUiCompCommand command;
    ReaperUiCompositorDesc description;
    char output[256];
    size_t bytes = 0u;
    memset(&command, 0, sizeof command);
    command.kind = REAPER_UI_COMP_IMAGE;
    command.bounds = (ReaperUiCompRect){0.0, 0.0, 64.0, 64.0};
    command.opacity = 1.0;
    command.asset_key = "assets/preview.svg";
    description.abi_version = REAPER_UI_COMPOSITOR_ABI_V1;
    description.width = 64.0;
    description.height = 64.0;
    description.background = (ReaperUiCompColor){0u, 0u, 0u, 0u};
    description.commands = &command;
    description.command_count = 1u;
    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_OK);
    command.asset_key = "assets/../../secret.svg";
    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_UNSAFE_ASSET);
    command.asset_key = "https://example.invalid/image.svg";
    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_UNSAFE_ASSET);

    command.kind = REAPER_UI_COMP_RECT;
    command.asset_key = NULL;
    command.bounds.width = -1.0;
    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_INVALID_COMMAND);

    command.bounds = (ReaperUiCompRect){0.0, 0.0, 10.0, 10.0};
    command.opacity = 1.5;
    assert(reaper_ui_compositor_validate(&description) == REAPER_UI_COMP_INVALID_COMMAND);

    command.opacity = 1.0;
    assert(reaper_ui_compositor_render_svg(&description, output, sizeof output, &bytes) == REAPER_UI_COMP_OK);
    assert(bytes > 0u);
    assert(reaper_ui_compositor_render_svg(&description, output, 8u, &bytes) == REAPER_UI_COMP_BUFFER_TOO_SMALL);
}

int main(void) {
    test_complex_svg();
    test_rejects_unsafe_or_malformed_data();
    puts("ui compositor: ok");
    return 0;
}
