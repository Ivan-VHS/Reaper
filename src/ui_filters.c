#include "reaper/ui_filters.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int finite_between(double value, double low, double high) {
    return isfinite(value) && value >= low && value <= high;
}

int reaper_ui_rgba8_surface_valid(const ReaperUiRgba8Surface *surface) {
    size_t row;
    if (surface == NULL || surface->pixels == NULL ||
        surface->width == 0u || surface->height == 0u ||
        surface->width > REAPER_UI_FILTER_MAX_EDGE ||
        surface->height > REAPER_UI_FILTER_MAX_EDGE) return 0;
    row = (size_t)surface->width * 4u;
    return surface->stride >= row &&
           surface->stride <= REAPER_UI_FILTER_MAX_BYTES / surface->height &&
           surface->stride * surface->height <= REAPER_UI_FILTER_MAX_BYTES;
}

void reaper_ui_filter_graph_init(ReaperUiFilterGraph *graph) {
    if (graph != NULL) memset(graph, 0, sizeof *graph);
}

static int valid_node(const ReaperUiFilterPrimitive *node, size_t count) {
    size_t i;
    if (node == NULL || node->kind < REAPER_UI_FILTER_GAUSSIAN_BLUR ||
        node->kind > REAPER_UI_FILTER_LUMINANCE_MASK ||
        node->input_a < -1 || node->input_b < -1 ||
        (node->input_a >= 0 && (size_t)node->input_a >= count) ||
        (node->input_b >= 0 && (size_t)node->input_b >= count)) return 0;
    switch (node->kind) {
        case REAPER_UI_FILTER_GAUSSIAN_BLUR:
            return finite_between(node->parameters.blur.sigma_x, 0.0, 32.0) &&
                   finite_between(node->parameters.blur.sigma_y, 0.0, 32.0);
        case REAPER_UI_FILTER_COLOR_MATRIX:
            for (i = 0u; i < 20u; ++i)
                if (!finite_between(node->parameters.color_matrix.values[i], -64.0, 64.0)) return 0;
            return 1;
        case REAPER_UI_FILTER_OFFSET:
            return finite_between(node->parameters.offset.dx, -4096.0, 4096.0) &&
                   finite_between(node->parameters.offset.dy, -4096.0, 4096.0);
        case REAPER_UI_FILTER_COMPOSITE:
            return node->parameters.composite.operation >= REAPER_UI_COMPOSITE_OVER &&
                   node->parameters.composite.operation <= REAPER_UI_COMPOSITE_XOR;
        case REAPER_UI_FILTER_BLEND:
            return node->parameters.blend.mode >= REAPER_UI_BLEND_NORMAL &&
                   node->parameters.blend.mode <= REAPER_UI_BLEND_DIFFERENCE;
        case REAPER_UI_FILTER_ALPHA_MASK:
        case REAPER_UI_FILTER_LUMINANCE_MASK:
            return node->parameters.mask.invert == 0 || node->parameters.mask.invert == 1;
        case REAPER_UI_FILTER_FLOOD:
        case REAPER_UI_FILTER_SOURCE_ALPHA:
            return node->input_a == -1;
        default:
            return 0;
    }
}

ReaperUiFilterResult reaper_ui_filter_graph_add(ReaperUiFilterGraph *graph,
                                                 const ReaperUiFilterPrimitive *node) {
    if (graph == NULL || node == NULL) return REAPER_UI_FILTER_INVALID_ARGUMENT;
    if (graph->count >= REAPER_UI_FILTER_MAX_NODES) return REAPER_UI_FILTER_CAPACITY_EXCEEDED;
    if (!valid_node(node, graph->count)) return REAPER_UI_FILTER_INVALID_GRAPH;
    graph->nodes[graph->count++] = *node;
    return REAPER_UI_FILTER_OK;
}

static int surface_create(ReaperUiRgba8Surface *out, uint32_t width, uint32_t height,
                          size_t *allocated) {
    size_t bytes = (size_t)width * 4u * height;
    if (out == NULL || allocated == NULL || bytes > REAPER_UI_FILTER_MAX_BYTES - *allocated)
        return 0;
    out->pixels = (uint8_t *)calloc(1u, bytes);
    if (out->pixels == NULL) return 0;
    out->width = width;
    out->height = height;
    out->stride = (size_t)width * 4u;
    *allocated += bytes;
    return 1;
}

static void surface_release(ReaperUiRgba8Surface *surface) {
    if (surface == NULL) return;
    free(surface->pixels);
    memset(surface, 0, sizeof *surface);
}

static const ReaperUiRgba8Surface *resolve_input(
    int32_t index, const ReaperUiRgba8Surface *source,
    const ReaperUiRgba8Surface outputs[REAPER_UI_FILTER_MAX_NODES]) {
    return index < 0 ? source : &outputs[(size_t)index];
}

static uint8_t channel(double value) {
    if (value <= 0.0) return 0u;
    if (value >= 255.0) return 255u;
    return (uint8_t)floor(value + 0.5);
}

static void copy_surface(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out) {
    uint32_t y;
    size_t row = (size_t)source->width * 4u;
    for (y = 0u; y < source->height; ++y)
        memcpy(out->pixels + (size_t)y * out->stride,
               source->pixels + (size_t)y * source->stride, row);
}

static int blur_pass(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out,
                     double sigma, int horizontal) {
    double weights[193];
    int radius = sigma <= 0.000001 ? 0 : (int)ceil(3.0 * sigma);
    int k;
    double total = 0.0;
    uint32_t x, y;
    unsigned c;
    if (radius > 96) return 0;
    if (radius == 0) { copy_surface(source, out); return 1; }
    for (k = -radius; k <= radius; ++k) {
        double weight = exp(-((double)k * (double)k) / (2.0 * sigma * sigma));
        weights[k + radius] = weight;
        total += weight;
    }
    if (!isfinite(total) || total <= 0.0) return 0;
    for (y = 0u; y < source->height; ++y) {
        for (x = 0u; x < source->width; ++x) {
            uint8_t *dst = out->pixels + (size_t)y * out->stride + (size_t)x * 4u;
            for (c = 0u; c < 4u; ++c) {
                double sum = 0.0;
                for (k = -radius; k <= radius; ++k) {
                    int sx = (int)x + (horizontal ? k : 0);
                    int sy = (int)y + (horizontal ? 0 : k);
                    if (sx < 0) sx = 0;
                    if (sy < 0) sy = 0;
                    if (sx >= (int)source->width) sx = (int)source->width - 1;
                    if (sy >= (int)source->height) sy = (int)source->height - 1;
                    sum += source->pixels[(size_t)sy * source->stride + (size_t)sx * 4u + c] *
                           weights[k + radius];
                }
                dst[c] = channel(sum / total);
            }
        }
    }
    return 1;
}

static int execute_blur(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out,
                        double sigma_x, double sigma_y, size_t *allocated) {
    ReaperUiRgba8Surface temporary = {0};
    size_t temporary_bytes;
    if (!surface_create(&temporary, source->width, source->height, allocated)) return 0;
    temporary_bytes = temporary.stride * (size_t)temporary.height;
    if (!blur_pass(source, &temporary, sigma_x, 1) ||
        !blur_pass(&temporary, out, sigma_y, 0)) {
        surface_release(&temporary);
        if (*allocated >= temporary_bytes) *allocated -= temporary_bytes;
        return 0;
    }
    surface_release(&temporary);
    if (*allocated >= temporary_bytes) *allocated -= temporary_bytes;
    return 1;
}

static void execute_matrix(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out,
                           const double matrix[20]) {
    uint32_t x, y;
    for (y = 0u; y < source->height; ++y) for (x = 0u; x < source->width; ++x) {
        const uint8_t *in = source->pixels + (size_t)y * source->stride + (size_t)x * 4u;
        uint8_t *dst = out->pixels + (size_t)y * out->stride + (size_t)x * 4u;
        double v[5] = {in[0] / 255.0, in[1] / 255.0, in[2] / 255.0, in[3] / 255.0, 1.0};
        unsigned row, col;
        for (row = 0u; row < 4u; ++row) {
            double value = 0.0;
            for (col = 0u; col < 5u; ++col) value += matrix[row * 5u + col] * v[col];
            dst[row] = channel(value * 255.0);
        }
    }
}

static void execute_offset(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out,
                           double dx, double dy) {
    uint32_t x, y;
    for (y = 0u; y < out->height; ++y) for (x = 0u; x < out->width; ++x) {
        double sx = (double)x - dx, sy = (double)y - dy;
        int x0 = (int)floor(sx), y0 = (int)floor(sy);
        double fx = sx - x0, fy = sy - y0;
        unsigned c;
        for (c = 0u; c < 4u; ++c) {
            double value = 0.0;
            int ox, oy;
            for (oy = 0; oy <= 1; ++oy) for (ox = 0; ox <= 1; ++ox) {
                int px = x0 + ox, py = y0 + oy;
                double weight = (ox ? fx : 1.0 - fx) * (oy ? fy : 1.0 - fy);
                if (px >= 0 && py >= 0 && px < (int)source->width && py < (int)source->height)
                    value += source->pixels[(size_t)py * source->stride + (size_t)px * 4u + c] * weight;
            }
            out->pixels[(size_t)y * out->stride + (size_t)x * 4u + c] = channel(value);
        }
    }
}

static void execute_flood(ReaperUiRgba8Surface *out, const ReaperUiFilterPrimitive *node) {
    uint32_t x, y;
    const uint8_t rgba[4] = {node->parameters.flood.r, node->parameters.flood.g,
                             node->parameters.flood.b, node->parameters.flood.a};
    for (y = 0u; y < out->height; ++y) for (x = 0u; x < out->width; ++x)
        memcpy(out->pixels + (size_t)y * out->stride + (size_t)x * 4u, rgba, 4u);
}

static double blend_channel(double s, double d, ReaperUiBlendMode mode) {
    switch (mode) {
        case REAPER_UI_BLEND_MULTIPLY: return s * d;
        case REAPER_UI_BLEND_SCREEN: return s + d - s * d;
        case REAPER_UI_BLEND_OVERLAY: return d <= 0.5 ? 2.0 * s * d : 1.0 - 2.0 * (1.0 - s) * (1.0 - d);
        case REAPER_UI_BLEND_DARKEN: return fmin(s, d);
        case REAPER_UI_BLEND_LIGHTEN: return fmax(s, d);
        case REAPER_UI_BLEND_DIFFERENCE: return fabs(s - d);
        default: return s;
    }
}

static void execute_composite(const ReaperUiRgba8Surface *a, const ReaperUiRgba8Surface *b,
                              ReaperUiRgba8Surface *out, ReaperUiCompositeOperator operation,
                              int blend) {
    uint32_t x, y;
    for (y = 0u; y < out->height; ++y) for (x = 0u; x < out->width; ++x) {
        const uint8_t *s = a->pixels + (size_t)y * a->stride + (size_t)x * 4u;
        const uint8_t *d = b->pixels + (size_t)y * b->stride + (size_t)x * 4u;
        uint8_t *o = out->pixels + (size_t)y * out->stride + (size_t)x * 4u;
        double sa = s[3] / 255.0, da = d[3] / 255.0, oa = 0.0;
        unsigned c;
        if (blend) {
            oa = sa + da - sa * da;
            for (c = 0u; c < 3u; ++c) {
                double sc = s[c] / 255.0, dc = d[c] / 255.0;
                double mixed = blend_channel(sc, dc, operation == REAPER_UI_COMPOSITE_OVER
                    ? REAPER_UI_BLEND_NORMAL : (ReaperUiBlendMode)operation);
                double premul = (1.0 - sa) * dc * da + (1.0 - da) * sc * sa + sa * da * mixed;
                o[c] = channel(oa > 0.0 ? premul / oa * 255.0 : 0.0);
            }
        } else {
            switch (operation) {
                case REAPER_UI_COMPOSITE_IN: oa = sa * da; break;
                case REAPER_UI_COMPOSITE_OUT: oa = sa * (1.0 - da); break;
                case REAPER_UI_COMPOSITE_ATOP: oa = da; break;
                case REAPER_UI_COMPOSITE_XOR: oa = sa * (1.0 - da) + da * (1.0 - sa); break;
                default: oa = sa + da * (1.0 - sa); break;
            }
            for (c = 0u; c < 3u; ++c) {
                double sc = s[c] / 255.0, dc = d[c] / 255.0, premul;
                switch (operation) {
                    case REAPER_UI_COMPOSITE_IN: premul = sc * sa * da; break;
                    case REAPER_UI_COMPOSITE_OUT: premul = sc * sa * (1.0 - da); break;
                    case REAPER_UI_COMPOSITE_ATOP: premul = sc * sa * da + dc * da * (1.0 - sa); break;
                    case REAPER_UI_COMPOSITE_XOR: premul = sc * sa * (1.0 - da) + dc * da * (1.0 - sa); break;
                    default: premul = sc * sa + dc * da * (1.0 - sa); break;
                }
                o[c] = channel(oa > 0.0 ? premul / oa * 255.0 : 0.0);
            }
        }
        o[3] = channel(oa * 255.0);
    }
}

static void execute_mask(const ReaperUiRgba8Surface *source, const ReaperUiRgba8Surface *mask,
                         ReaperUiRgba8Surface *out, int luminance, int invert) {
    uint32_t x, y;
    for (y = 0u; y < out->height; ++y) for (x = 0u; x < out->width; ++x) {
        const uint8_t *s = source->pixels + (size_t)y * source->stride + (size_t)x * 4u;
        const uint8_t *m = mask->pixels + (size_t)y * mask->stride + (size_t)x * 4u;
        uint8_t *o = out->pixels + (size_t)y * out->stride + (size_t)x * 4u;
        double alpha = m[3] / 255.0;
        if (luminance) alpha *= (0.2126 * m[0] + 0.7152 * m[1] + 0.0722 * m[2]) / 255.0;
        if (invert) alpha = 1.0 - alpha;
        memcpy(o, s, 3u);
        o[3] = channel((double)s[3] * alpha);
    }
}

static void execute_source_alpha(const ReaperUiRgba8Surface *source, ReaperUiRgba8Surface *out) {
    uint32_t x, y;
    for (y = 0u; y < out->height; ++y) for (x = 0u; x < out->width; ++x) {
        const uint8_t alpha = source->pixels[(size_t)y * source->stride + (size_t)x * 4u + 3u];
        uint8_t *o = out->pixels + (size_t)y * out->stride + (size_t)x * 4u;
        o[0] = o[1] = o[2] = 255u; o[3] = alpha;
    }
}

ReaperUiFilterResult reaper_ui_filter_graph_apply(const ReaperUiFilterGraph *graph,
                                                   const ReaperUiRgba8Surface *source,
                                                   ReaperUiRgba8Surface *destination) {
    ReaperUiRgba8Surface outputs[REAPER_UI_FILTER_MAX_NODES] = {{0}};
    size_t allocated = 0u, i;
    ReaperUiFilterResult result = REAPER_UI_OK;
    if (graph == NULL || !reaper_ui_rgba8_surface_valid(source) ||
        !reaper_ui_rgba8_surface_valid(destination) || graph->count == 0u ||
        graph->count > REAPER_UI_FILTER_MAX_NODES ||
        source->width != destination->width || source->height != destination->height)
        return REAPER_UI_FILTER_INVALID_ARGUMENT;
    for (i = 0u; i < graph->count; ++i) {
        const ReaperUiFilterPrimitive *node = &graph->nodes[i];
        const ReaperUiRgba8Surface *a;
        const ReaperUiRgba8Surface *b;
        ReaperUiRgba8Surface *out = &outputs[i];
        if (!valid_node(node, i)) {
            result = REAPER_UI_FILTER_INVALID_GRAPH; goto cleanup;
        }
        a = resolve_input(node->input_a, source, outputs);
        b = node->input_b < 0 ? source : &outputs[(size_t)node->input_b];
        if (!surface_create(out, source->width, source->height, &allocated)) {
            result = REAPER_UI_FILTER_OUT_OF_MEMORY; goto cleanup;
        }
        if ((node->input_a >= 0 && outputs[(size_t)node->input_a].pixels == NULL) ||
            (node->input_b >= 0 && outputs[(size_t)node->input_b].pixels == NULL) ||
            (node->kind != REAPER_UI_FILTER_FLOOD && node->kind != REAPER_UI_FILTER_SOURCE_ALPHA &&
             !same_surface_extent(a, source)) ||
            ((node->kind == REAPER_UI_FILTER_COMPOSITE || node->kind == REAPER_UI_FILTER_BLEND ||
              node->kind == REAPER_UI_FILTER_ALPHA_MASK || node->kind == REAPER_UI_FILTER_LUMINANCE_MASK) &&
             !same_surface_extent(b, source))) {
            result = REAPER_UI_FILTER_INVALID_GRAPH; goto cleanup;
        }
        switch (node->kind) {
            case REAPER_UI_FILTER_GAUSSIAN_BLUR:
                if (!execute_blur(a, out, node->parameters.blur.sigma_x,
                                  node->parameters.blur.sigma_y, &allocated)) {
                    result = REAPER_UI_FILTER_OUT_OF_MEMORY; goto cleanup;
                }
                break;
            case REAPER_UI_FILTER_COLOR_MATRIX:
                execute_matrix(a, out, node->parameters.color_matrix.values); break;
            case REAPER_UI_FILTER_OFFSET:
                execute_offset(a, out, node->parameters.offset.dx, node->parameters.offset.dy); break;
            case REAPER_UI_FILTER_FLOOD:
                execute_flood(out, node); break;
            case REAPER_UI_FILTER_SOURCE_ALPHA:
                execute_source_alpha(source, out); break;
            case REAPER_UI_FILTER_COMPOSITE:
                execute_composite(a, b, out, node->parameters.composite.operation, 0); break;
            case REAPER_UI_FILTER_BLEND:
                execute_composite(a, b, out, (ReaperUiCompositeOperator)node->parameters.blend.mode, 1); break;
            case REAPER_UI_FILTER_ALPHA_MASK:
            case REAPER_UI_FILTER_LUMINANCE_MASK:
                execute_mask(a, b, out, node->kind == REAPER_UI_FILTER_LUMINANCE_MASK,
                             node->parameters.mask.invert); break;
            default: result = REAPER_UI_FILTER_UNSUPPORTED; goto cleanup;
        }
    }
    copy_surface(&outputs[graph->count - 1u], destination);
cleanup:
    for (i = 0u; i < graph->count; ++i) surface_release(&outputs[i]);
    return result;
}

ReaperUiFilterResult reaper_ui_filter_mask_combine(uint8_t *destination, const uint8_t *source,
                                                    size_t count, unsigned operation) {
    size_t i;
    if (destination == NULL || source == NULL || count == 0u || count > REAPER_UI_FILTER_MAX_BYTES ||
        operation > 3u) return REAPER_UI_FILTER_INVALID_ARGUMENT;
    for (i = 0u; i < count; ++i) {
        unsigned a = destination[i], b = source[i], value;
        switch (operation) {
            case 0u: value = a + b - (a * b + 127u) / 255u; break;
            case 1u: value = (a * b + 127u) / 255u; break;
            case 2u: value = (a * (255u - b) + 127u) / 255u; break;
            default: value = (a * (255u - b) + b * (255u - a) + 127u) / 255u; break;
        }
        destination[i] = (uint8_t)value;
    }
    return REAPER_UI_FILTER_OK;
}

const char *reaper_ui_filter_result_name(ReaperUiFilterResult result) {
    switch (result) {
        case REAPER_UI_FILTER_OK: return "ok";
        case REAPER_UI_FILTER_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_FILTER_CAPACITY_EXCEEDED: return "capacity-exceeded";
        case REAPER_UI_FILTER_OUT_OF_MEMORY: return "out-of-memory";
        case REAPER_UI_FILTER_INVALID_GRAPH: return "invalid-graph";
        case REAPER_UI_FILTER_UNSUPPORTED: return "unsupported";
        default: return "unknown";
    }
}
