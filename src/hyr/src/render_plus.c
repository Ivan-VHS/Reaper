#include "hyr/hyr_render_plus.h"

#include <float.h>
#include <math.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define Q8_ONE INT64_C(256)
#define Q16_ONE INT64_C(65536)
#define PI_F 3.14159265358979323846f
#define MAX_SCREEN_Q8 (INT32_C(32768) * INT32_C(256))

static int finite_float(float value) { return isfinite(value) != 0; }

static int surface_valid(const HyrRenderSurface *surface) {
    size_t pixels;
    if (surface == NULL || surface->pixels == NULL || surface->width == 0u ||
        surface->height == 0u || surface->width > HYR_RENDER_MAX_DIMENSION ||
        surface->height > HYR_RENDER_MAX_DIMENSION || surface->pitch_pixels < surface->width) {
        return 0;
    }
    if ((size_t)surface->pitch_pixels > SIZE_MAX / (size_t)surface->height) return 0;
    pixels = (size_t)surface->pitch_pixels * (size_t)surface->height;
    return pixels <= surface->buffer_bytes / sizeof(uint32_t);
}

static int texture_valid(const HyrRenderTexture *texture) {
    size_t pixels;
    if (texture == NULL || texture->pixels == NULL || texture->width == 0u ||
        texture->height == 0u || texture->width > HYR_RENDER_MAX_DIMENSION ||
        texture->height > HYR_RENDER_MAX_DIMENSION || texture->pitch_pixels < texture->width) {
        return 0;
    }
    if ((size_t)texture->pitch_pixels > SIZE_MAX / (size_t)texture->height) return 0;
    pixels = (size_t)texture->pitch_pixels * (size_t)texture->height;
    return pixels <= texture->buffer_bytes / sizeof(uint32_t);
}

static uint32_t channel(uint32_t color, unsigned shift) { return (color >> shift) & 255u; }
static uint32_t clamp_u8(uint64_t value) { return value > 255u ? 255u : (uint32_t)value; }

static uint32_t blend_source_over(uint32_t dst, uint32_t src) {
    uint32_t sa = channel(src, 24u), da = channel(dst, 24u), inv = 255u - sa;
    uint32_t oa = sa + (da * inv + 127u) / 255u;
    uint32_t out = oa << 24;
    unsigned shift;
    if (oa == 0u) return 0u;
    for (shift = 0u; shift <= 16u; shift += 8u) {
        uint64_t premul = (uint64_t)channel(src, shift) * sa +
            ((uint64_t)channel(dst, shift) * da * inv + 127u) / 255u;
        out |= (uint32_t)((premul + oa / 2u) / oa) << shift;
    }
    return out;
}

static uint32_t lerp_color(uint32_t a, uint32_t b, uint32_t t, uint32_t denominator) {
    uint32_t out = 0u;
    unsigned shift;
    for (shift = 0u; shift <= 24u; shift += 8u) {
        uint64_t av = channel(a, shift), bv = channel(b, shift);
        uint64_t value = av * (denominator - t) + bv * t;
        out |= (uint32_t)((value + denominator / 2u) / denominator) << shift;
    }
    return out;
}

static int rect_valid(Hyr2DRect rect) { return rect.width > 0 && rect.height > 0; }

HyrRenderStatus hyr2d_clip_rect(const HyrRenderSurface *surface, Hyr2DRect rect, Hyr2DRect *out_rect) {
    int64_t left, top, right, bottom;
    if (!surface_valid(surface) || out_rect == NULL || !rect_valid(rect)) return HYR_RENDER_INVALID;
    left = rect.x; top = rect.y;
    right = left + rect.width; bottom = top + rect.height;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > surface->width) right = surface->width;
    if (bottom > surface->height) bottom = surface->height;
    if (left >= right || top >= bottom) {
        *out_rect = (Hyr2DRect){0, 0, 0, 0};
        return HYR_RENDER_OK;
    }
    *out_rect = (Hyr2DRect){(int32_t)left, (int32_t)top, (int32_t)(right - left), (int32_t)(bottom - top)};
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_clear_rect(HyrRenderSurface surface, Hyr2DRect rect, uint32_t argb) {
    Hyr2DRect clipped;
    HyrRenderStatus status = hyr2d_clip_rect(&surface, rect, &clipped);
    int32_t y;
    if (status != HYR_RENDER_OK) return status;
    for (y = clipped.y; y < clipped.y + clipped.height; ++y) {
        uint32_t *row = surface.pixels + (size_t)y * surface.pitch_pixels + (size_t)clipped.x;
        int32_t x;
        for (x = 0; x < clipped.width; ++x) row[x] = argb;
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_fill_gradient_v(HyrRenderSurface surface, Hyr2DRect rect, uint32_t top_argb, uint32_t bottom_argb) {
    Hyr2DRect clipped;
    HyrRenderStatus status = hyr2d_clip_rect(&surface, rect, &clipped);
    int32_t y;
    if (status != HYR_RENDER_OK) return status;
    if (clipped.width == 0 || clipped.height == 0) return HYR_RENDER_OK;
    for (y = clipped.y; y < clipped.y + clipped.height; ++y) {
        int64_t local = (int64_t)y - rect.y;
        uint32_t denominator = rect.height > 1 ? (uint32_t)(rect.height - 1) : 1u;
        uint32_t t = rect.height > 1 ? (uint32_t)((local * denominator) / (rect.height - 1)) : 0u;
        uint32_t color = lerp_color(top_argb, bottom_argb, t, denominator);
        uint32_t *row = surface.pixels + (size_t)y * surface.pitch_pixels + (size_t)clipped.x;
        int32_t x;
        for (x = 0; x < clipped.width; ++x) row[x] = color;
    }
    return HYR_RENDER_OK;
}

static void plot_coverage(HyrRenderSurface surface, int32_t x, int32_t y, uint32_t argb, float coverage) {
    uint32_t alpha, src;
    size_t at;
    if (x < 0 || y < 0 || (uint32_t)x >= surface.width || (uint32_t)y >= surface.height || coverage <= 0.0f) return;
    if (coverage > 1.0f) coverage = 1.0f;
    alpha = (uint32_t)floorf((float)channel(argb, 24u) * coverage + 0.5f);
    src = (argb & UINT32_C(0x00ffffff)) | (alpha << 24);
    at = (size_t)y * surface.pitch_pixels + (size_t)x;
    surface.pixels[at] = blend_source_over(surface.pixels[at], src);
}

HyrRenderStatus hyr2d_line_aa(HyrRenderSurface surface, Hyr2DPointQ8 a, Hyr2DPointQ8 b, uint32_t argb) {
    double x0, y0, x1, y1, dx, dy, t0 = 0.0, t1 = 1.0;
    double p[4], q[4];
    int steep;
    if (!surface_valid(&surface)) return HYR_RENDER_INVALID;
    x0 = (double)a.x / 256.0; y0 = (double)a.y / 256.0;
    x1 = (double)b.x / 256.0; y1 = (double)b.y / 256.0;
    dx = x1 - x0; dy = y1 - y0;
    /* Liang-Barsky clipping prevents work proportional to off-screen coordinates. */
    p[0] = -dx; q[0] = x0;
    p[1] = dx;  q[1] = (double)surface.width - 1.0 - x0;
    p[2] = -dy; q[2] = y0;
    p[3] = dy;  q[3] = (double)surface.height - 1.0 - y0;
    for (unsigned i = 0u; i < 4u; ++i) {
        if (fabs(p[i]) < DBL_EPSILON) { if (q[i] < 0.0) return HYR_RENDER_OK; }
        else {
            double r = q[i] / p[i];
            if (p[i] < 0.0) { if (r > t1) return HYR_RENDER_OK; if (r > t0) t0 = r; }
            else { if (r < t0) return HYR_RENDER_OK; if (r < t1) t1 = r; }
        }
    }
    if (t0 > t1) return HYR_RENDER_OK;
    x1 = x0 + t1 * dx; y1 = y0 + t1 * dy;
    x0 += t0 * dx; y0 += t0 * dy;
    steep = fabs(y1 - y0) > fabs(x1 - x0);
    if (steep) { double tmp = x0; x0 = y0; y0 = tmp; tmp = x1; x1 = y1; y1 = tmp; }
    if (x0 > x1) { double tmp = x0; x0 = x1; x1 = tmp; tmp = y0; y0 = y1; y1 = tmp; }
    dx = x1 - x0; dy = y1 - y0;
    if (fabs(dx) < DBL_EPSILON) { plot_coverage(surface, (int32_t)floor(x0), (int32_t)floor(y0), argb, 1.0f); return HYR_RENDER_OK; }
    {
        double gradient = dy / dx;
        int32_t first = (int32_t)floor(x0), last = (int32_t)floor(x1);
        double intery = y0 + gradient * ((double)first + 1.0 - x0);
        for (int32_t x = first; x <= last; ++x) {
            int32_t y = (int32_t)floor(intery);
            float upper = (float)(1.0 - (intery - floor(intery)));
            float lower = (float)(intery - floor(intery));
            if (steep) { plot_coverage(surface, y, x, argb, upper); plot_coverage(surface, y + 1, x, argb, lower); }
            else { plot_coverage(surface, x, y, argb, upper); plot_coverage(surface, x, y + 1, argb, lower); }
            intery += gradient;
        }
    }
    return HYR_RENDER_OK;
}

static int64_t orient_q8(Hyr2DPointQ8 a, Hyr2DPointQ8 b, Hyr2DPointQ8 p) {
    return ((int64_t)b.x - a.x) * ((int64_t)p.y - a.y) - ((int64_t)b.y - a.y) * ((int64_t)p.x - a.x);
}
static int top_left_edge(Hyr2DPointQ8 a, Hyr2DPointQ8 b) {
    int64_t dx = (int64_t)b.x - a.x, dy = (int64_t)b.y - a.y;
    return dy < 0 || (dy == 0 && dx > 0);
}

HyrRenderStatus hyr2d_fill_triangle(HyrRenderSurface surface, Hyr2DPointQ8 a, Hyr2DPointQ8 b, Hyr2DPointQ8 c, uint32_t argb) {
    int64_t area, min_x, min_y, max_x, max_y;
    Hyr2DRect bounds;
    if (!surface_valid(&surface) || llabs((long long)a.x) > MAX_SCREEN_Q8 || llabs((long long)a.y) > MAX_SCREEN_Q8 ||
        llabs((long long)b.x) > MAX_SCREEN_Q8 || llabs((long long)b.y) > MAX_SCREEN_Q8 ||
        llabs((long long)c.x) > MAX_SCREEN_Q8 || llabs((long long)c.y) > MAX_SCREEN_Q8) return HYR_RENDER_INVALID;
    area = orient_q8(a, b, c);
    if (area == 0) return HYR_RENDER_OK;
    if (area < 0) { Hyr2DPointQ8 temp = b; b = c; c = temp; area = -area; }
    min_x = a.x; if (b.x < min_x) min_x = b.x; if (c.x < min_x) min_x = c.x;
    min_y = a.y; if (b.y < min_y) min_y = b.y; if (c.y < min_y) min_y = c.y;
    max_x = a.x; if (b.x > max_x) max_x = b.x; if (c.x > max_x) max_x = c.x;
    max_y = a.y; if (b.y > max_y) max_y = b.y; if (c.y > max_y) max_y = c.y;
    bounds.x = (int32_t)(min_x / Q8_ONE); bounds.y = (int32_t)(min_y / Q8_ONE);
    bounds.width = (int32_t)((max_x / Q8_ONE) - bounds.x + 1); bounds.height = (int32_t)((max_y / Q8_ONE) - bounds.y + 1);
    {
        Hyr2DRect clipped;
        HyrRenderStatus status = hyr2d_clip_rect(&surface, bounds, &clipped);
        if (status != HYR_RENDER_OK) return status;
        for (int32_t y = clipped.y; y < clipped.y + clipped.height; ++y) {
            for (int32_t x = clipped.x; x < clipped.x + clipped.width; ++x) {
                Hyr2DPointQ8 p = {(int32_t)((int64_t)x * Q8_ONE + 128), (int32_t)((int64_t)y * Q8_ONE + 128)};
                int64_t e0 = orient_q8(a, b, p), e1 = orient_q8(b, c, p), e2 = orient_q8(c, a, p);
                if ((e0 > 0 || (e0 == 0 && top_left_edge(a, b))) &&
                    (e1 > 0 || (e1 == 0 && top_left_edge(b, c))) &&
                    (e2 > 0 || (e2 == 0 && top_left_edge(c, a)))) {
                    size_t at = (size_t)y * surface.pitch_pixels + (size_t)x;
                    surface.pixels[at] = blend_source_over(surface.pixels[at], argb);
                }
            }
        }
    }
    return HYR_RENDER_OK;
}

static int src_rect_valid(const HyrRenderTexture *src, Hyr2DRect rect) {
    return texture_valid(src) && rect_valid(rect) && rect.x >= 0 && rect.y >= 0 &&
        (int64_t)rect.x + rect.width <= src->width && (int64_t)rect.y + rect.height <= src->height;
}

static HyrRenderStatus blit_nearest_internal(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect sr, Hyr2DRect dr) {
    Hyr2DRect clip;
    HyrRenderStatus status;
    if (!surface_valid(&dst) || !src_rect_valid(src, sr) || !rect_valid(dr) || src->pixels == dst.pixels) return HYR_RENDER_INVALID;
    status = hyr2d_clip_rect(&dst, dr, &clip);
    if (status != HYR_RENDER_OK || clip.width == 0 || clip.height == 0) return status;
    for (int32_t y = clip.y; y < clip.y + clip.height; ++y) {
        uint32_t sy = (uint32_t)sr.y + (uint32_t)((((int64_t)y - dr.y) * sr.height) / dr.height);
        for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
            uint32_t sx = (uint32_t)sr.x + (uint32_t)((((int64_t)x - dr.x) * sr.width) / dr.width);
            size_t si = (size_t)sy * src->pitch_pixels + sx;
            size_t di = (size_t)y * dst.pitch_pixels + (size_t)x;
            dst.pixels[di] = blend_source_over(dst.pixels[di], src->pixels[si]);
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_blit_nearest(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect src_rect, Hyr2DRect dst_rect) {
    return blit_nearest_internal(dst, src, src_rect, dst_rect);
}

static uint32_t bilinear_pixel(uint32_t p00, uint32_t p10, uint32_t p01, uint32_t p11, uint32_t fx, uint32_t fy) {
    uint64_t ix = UINT64_C(65536) - fx, iy = UINT64_C(65536) - fy;
    uint64_t weights[4] = {ix * iy, (uint64_t)fx * iy, ix * fy, (uint64_t)fx * fy};
    uint32_t pixels[4] = {p00, p10, p01, p11};
    uint64_t alpha_sum = 0u;
    uint32_t out = 0u;
    for (unsigned i = 0u; i < 4u; ++i) alpha_sum += (uint64_t)channel(pixels[i], 24u) * weights[i];
    if (alpha_sum == 0u) return 0u;
    {
        uint32_t alpha = (uint32_t)((alpha_sum + (UINT64_C(1) << 31)) >> 32);
        out |= alpha << 24;
        for (unsigned shift = 0u; shift <= 16u; shift += 8u) {
            uint64_t premultiplied = 0u;
            for (unsigned i = 0u; i < 4u; ++i) {
                premultiplied += (uint64_t)channel(pixels[i], shift) * channel(pixels[i], 24u) * weights[i];
            }
            out |= (uint32_t)((premultiplied + alpha_sum / 2u) / alpha_sum) << shift;
        }
    }
    return out;
}

HyrRenderStatus hyr2d_blit_bilinear(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect sr, Hyr2DRect dr) {
    Hyr2DRect clip;
    HyrRenderStatus status;
    if (!surface_valid(&dst) || !src_rect_valid(src, sr) || !rect_valid(dr) || src->pixels == dst.pixels) return HYR_RENDER_INVALID;
    status = hyr2d_clip_rect(&dst, dr, &clip);
    if (status != HYR_RENDER_OK || clip.width == 0 || clip.height == 0) return status;
    for (int32_t y = clip.y; y < clip.y + clip.height; ++y) {
        int64_t syq = ((int64_t)sr.y << 16) + (int64_t)((((uint64_t)(2 * ((int64_t)y - dr.y) + 1) * (uint64_t)(uint32_t)sr.height) << 15) / (uint32_t)dr.height) - 32768;
        int64_t syi = syq >= 0 ? syq >> 16 : -(((-syq) + 65535) >> 16);
        uint32_t fy = syq >= 0 ? (uint32_t)(syq & 65535) : 0u;
        int64_t sy0 = syi, sy1 = syi + 1;
        if (sy0 < sr.y) { sy0 = sr.y; fy = 0u; }
        if (sy1 >= (int64_t)sr.y + sr.height) { sy1 = (int64_t)sr.y + sr.height - 1; if (syi >= sy1) fy = 0u; }
        for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
            int64_t sxq = ((int64_t)sr.x << 16) + (int64_t)((((uint64_t)(2 * ((int64_t)x - dr.x) + 1) * (uint64_t)(uint32_t)sr.width) << 15) / (uint32_t)dr.width) - 32768;
            int64_t sxi = sxq >= 0 ? sxq >> 16 : -(((-sxq) + 65535) >> 16);
            uint32_t fx = sxq >= 0 ? (uint32_t)(sxq & 65535) : 0u;
            int64_t sx0 = sxi, sx1 = sxi + 1;
            uint32_t p;
            if (sx0 < sr.x) { sx0 = sr.x; fx = 0u; }
            if (sx1 >= (int64_t)sr.x + sr.width) { sx1 = (int64_t)sr.x + sr.width - 1; if (sxi >= sx1) fx = 0u; }
            p = bilinear_pixel(src->pixels[(size_t)sy0 * src->pitch_pixels + (size_t)sx0],
                               src->pixels[(size_t)sy0 * src->pitch_pixels + (size_t)sx1],
                               src->pixels[(size_t)sy1 * src->pitch_pixels + (size_t)sx0],
                               src->pixels[(size_t)sy1 * src->pitch_pixels + (size_t)sx1], fx, fy);
            {
                size_t di = (size_t)y * dst.pitch_pixels + (size_t)x;
                dst.pixels[di] = blend_source_over(dst.pixels[di], p);
            }
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_blit_affine(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect dr, Hyr2DAffineQ16 transform) {
    Hyr2DRect clip;
    HyrRenderStatus status;
    if (!surface_valid(&dst) || !texture_valid(src) || !rect_valid(dr) || src->pixels == dst.pixels) return HYR_RENDER_INVALID;
    status = hyr2d_clip_rect(&dst, dr, &clip);
    if (status != HYR_RENDER_OK || clip.width == 0 || clip.height == 0) return status;
    for (int32_t y = clip.y; y < clip.y + clip.height; ++y) {
        for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
            int64_t px = (int64_t)x * Q16_ONE + Q16_ONE / 2;
            int64_t py = (int64_t)y * Q16_ONE + Q16_ONE / 2;
            int64_t sx = ((int64_t)transform.m00 * px + (int64_t)transform.m01 * py) / Q16_ONE + transform.m02;
            int64_t sy = ((int64_t)transform.m10 * px + (int64_t)transform.m11 * py) / Q16_ONE + transform.m12;
            if (sx >= 0 && sy >= 0 && sx < ((int64_t)src->width << 16) && sy < ((int64_t)src->height << 16)) {
                uint32_t ix = (uint32_t)(sx >> 16), iy = (uint32_t)(sy >> 16);
                size_t si = (size_t)iy * src->pitch_pixels + ix, di = (size_t)y * dst.pitch_pixels + (size_t)x;
                dst.pixels[di] = blend_source_over(dst.pixels[di], src->pixels[si]);
            }
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_nine_slice(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect sr, Hyr2DRect dr, uint32_t left, uint32_t top, uint32_t right, uint32_t bottom) {
    uint32_t sl, st, srgt, sb, dl, dt, drgt, db;
    HyrRenderStatus status;
    if (!surface_valid(&dst) || !src_rect_valid(src, sr) || !rect_valid(dr) ||
        (int64_t)dr.x + dr.width > INT32_MAX || (int64_t)dr.y + dr.height > INT32_MAX ||
        left + (uint64_t)right > (uint32_t)sr.width || top + (uint64_t)bottom > (uint32_t)sr.height) return HYR_RENDER_INVALID;
    sl = left; srgt = right; st = top; sb = bottom;
    dl = sl; drgt = srgt; dt = st; db = sb;
    if ((uint64_t)dl + drgt > (uint32_t)dr.width) {
        uint64_t total = (uint64_t)dl + drgt;
        dl = total ? (uint32_t)((uint64_t)(uint32_t)dr.width * dl / total) : 0u;
        drgt = (uint32_t)dr.width - dl;
    }
    if ((uint64_t)dt + db > (uint32_t)dr.height) {
        uint64_t total = (uint64_t)dt + db;
        dt = total ? (uint32_t)((uint64_t)(uint32_t)dr.height * dt / total) : 0u;
        db = (uint32_t)dr.height - dt;
    }
    {
        uint32_t sx[4] = {(uint32_t)sr.x, (uint32_t)sr.x + sl, (uint32_t)(sr.x + sr.width) - srgt, (uint32_t)(sr.x + sr.width)};
        uint32_t sy[4] = {(uint32_t)sr.y, (uint32_t)sr.y + st, (uint32_t)(sr.y + sr.height) - sb, (uint32_t)(sr.y + sr.height)};
        int32_t dx[4] = {dr.x, dr.x + (int32_t)dl, dr.x + dr.width - (int32_t)drgt, dr.x + dr.width};
        int32_t dy[4] = {dr.y, dr.y + (int32_t)dt, dr.y + dr.height - (int32_t)db, dr.y + dr.height};
        for (unsigned row = 0u; row < 3u; ++row) {
            for (unsigned col = 0u; col < 3u; ++col) {
                Hyr2DRect srect = {(int32_t)sx[col], (int32_t)sy[row], (int32_t)(sx[col + 1u] - sx[col]), (int32_t)(sy[row + 1u] - sy[row])};
                Hyr2DRect drect = {dx[col], dy[row], dx[col + 1u] - dx[col], dy[row + 1u] - dy[row]};
                if (rect_valid(srect) && rect_valid(drect)) {
                    status = blit_nearest_internal(dst, src, srect, drect);
                    if (status != HYR_RENDER_OK) return status;
                }
            }
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_downsample_box2x(HyrRenderSurface dst, const HyrRenderTexture *src) {
    uint32_t expected_w, expected_h;
    if (!surface_valid(&dst) || !texture_valid(src) || src->pixels == dst.pixels) return HYR_RENDER_INVALID;
    expected_w = (src->width + 1u) / 2u; expected_h = (src->height + 1u) / 2u;
    if (dst.width != expected_w || dst.height != expected_h) return HYR_RENDER_INVALID;
    for (uint32_t y = 0u; y < dst.height; ++y) {
        for (uint32_t x = 0u; x < dst.width; ++x) {
            uint32_t sum[4] = {0u, 0u, 0u, 0u}, samples = 0u;
            for (uint32_t oy = 0u; oy < 2u; ++oy) for (uint32_t ox = 0u; ox < 2u; ++ox) {
                uint32_t sx = x * 2u + ox, sy = y * 2u + oy;
                if (sx < src->width && sy < src->height) {
                    uint32_t p = src->pixels[(size_t)sy * src->pitch_pixels + sx];
                    for (unsigned c = 0u; c < 4u; ++c) sum[c] += channel(p, c * 8u);
                    ++samples;
                }
            }
            {
                uint32_t out = 0u;
                for (unsigned c = 0u; c < 4u; ++c) out |= (sum[c] + samples / 2u) / samples << (c * 8u);
                dst.pixels[(size_t)y * dst.pitch_pixels + x] = out;
            }
        }
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_composite(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect sr, int32_t dst_x, int32_t dst_y, Hyr2DBlendMode mode) {
    Hyr2DRect dr = {dst_x, dst_y, sr.width, sr.height}, clip;
    HyrRenderStatus status;
    if (!surface_valid(&dst) || !src_rect_valid(src, sr) || src->pixels == dst.pixels || mode > HYR2D_BLEND_SCREEN) return HYR_RENDER_INVALID;
    status = hyr2d_clip_rect(&dst, dr, &clip);
    if (status != HYR_RENDER_OK || clip.width == 0 || clip.height == 0) return status;
    for (int32_t y = clip.y; y < clip.y + clip.height; ++y) for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
        uint32_t s = src->pixels[(size_t)((int64_t)sr.y + (int64_t)y - dst_y) * src->pitch_pixels + (size_t)((int64_t)sr.x + (int64_t)x - dst_x)];
        size_t di = (size_t)y * dst.pitch_pixels + (size_t)x;
        uint32_t d = dst.pixels[di], sa = channel(s, 24u), da = channel(d, 24u), out = 0u;
        if (mode == HYR2D_BLEND_SOURCE_OVER) out = blend_source_over(d, s);
        else {
            uint32_t alpha = sa + (da * (255u - sa) + 127u) / 255u;
            for (unsigned c = 0u; c < 3u; ++c) {
                unsigned shift = c * 8u;
                uint32_t sv = channel(s, shift), dv = channel(d, shift), mixed;
                if (mode == HYR2D_BLEND_ADD) mixed = clamp_u8((uint64_t)dv + ((uint64_t)sv * sa + 127u) / 255u);
                else {
                    uint32_t blend = mode == HYR2D_BLEND_MULTIPLY ? (sv * dv + 127u) / 255u : 255u - (((255u - sv) * (255u - dv) + 127u) / 255u);
                    mixed = (dv * (255u - sa) + blend * sa + 127u) / 255u;
                }
                out |= mixed << shift;
            }
            out |= alpha << 24;
        }
        dst.pixels[di] = out;
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr2d_draw_sdf(HyrRenderSurface dst, const uint8_t *mask, size_t mask_bytes, uint32_t mw, uint32_t mh, uint32_t pitch, int32_t dx, int32_t dy, uint8_t edge, uint8_t softness, uint32_t argb) {
    Hyr2DRect rect, clip;
    if (!surface_valid(&dst) || mask == NULL || mw == 0u || mh == 0u || mw > HYR_RENDER_MAX_DIMENSION || mh > HYR_RENDER_MAX_DIMENSION || pitch < mw ||
        (size_t)pitch > SIZE_MAX / mh || (size_t)pitch * mh > mask_bytes || (uint64_t)(uint32_t)(dx < 0 ? 0 : dx) + mw > INT32_MAX || (uint64_t)(uint32_t)(dy < 0 ? 0 : dy) + mh > INT32_MAX) return HYR_RENDER_INVALID;
    rect = (Hyr2DRect){dx, dy, (int32_t)mw, (int32_t)mh};
    if (hyr2d_clip_rect(&dst, rect, &clip) != HYR_RENDER_OK) return HYR_RENDER_INVALID;
    for (int32_t y = clip.y; y < clip.y + clip.height; ++y) for (int32_t x = clip.x; x < clip.x + clip.width; ++x) {
        uint8_t sample = mask[(size_t)((int64_t)y - dy) * pitch + (size_t)((int64_t)x - dx)];
        float coverage;
        if (softness == 0u) coverage = sample >= edge ? 1.0f : 0.0f;
        else {
            int low = (int)edge - (int)softness / 2, high = (int)edge + ((int)softness + 1) / 2;
            if ((int)sample <= low) coverage = 0.0f;
            else if ((int)sample >= high) coverage = 1.0f;
            else coverage = (float)((int)sample - low) / (float)(high - low);
        }
        plot_coverage(dst, x, y, argb, coverage);
    }
    return HYR_RENDER_OK;
}

/* ------------------------------- 3D ----------------------------------- */

static int vec4_finite(Hyr3DVec4 v) { return finite_float(v.x) && finite_float(v.y) && finite_float(v.z) && finite_float(v.w); }
static int vec3_finite(Hyr3DVec3 v) { return finite_float(v.x) && finite_float(v.y) && finite_float(v.z); }

HyrRenderStatus hyr3d_mat4_multiply(const float a[16], const float b[16], float out[16]) {
    float temp[16];
    if (a == NULL || b == NULL || out == NULL) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 16u; ++i) if (!finite_float(a[i]) || !finite_float(b[i])) return HYR_RENDER_INVALID;
    for (unsigned col = 0u; col < 4u; ++col) for (unsigned row = 0u; row < 4u; ++row) {
        double sum = 0.0;
        for (unsigned k = 0u; k < 4u; ++k) sum += (double)a[k * 4u + row] * b[col * 4u + k];
        if (!isfinite(sum) || fabs(sum) > FLT_MAX) return HYR_RENDER_OVERFLOW;
        temp[col * 4u + row] = (float)sum;
    }
    memcpy(out, temp, sizeof(temp));
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_mat4_transform(const float matrix[16], Hyr3DVec4 p, Hyr3DVec4 *out) {
    Hyr3DVec4 result;
    float v[4] = {p.x, p.y, p.z, p.w}, r[4] = {0};
    if (matrix == NULL || out == NULL || !vec4_finite(p)) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 16u; ++i) if (!finite_float(matrix[i])) return HYR_RENDER_INVALID;
    for (unsigned row = 0u; row < 4u; ++row) for (unsigned col = 0u; col < 4u; ++col) r[row] += matrix[col * 4u + row] * v[col];
    result = (Hyr3DVec4){r[0], r[1], r[2], r[3]};
    if (!vec4_finite(result)) return HYR_RENDER_OVERFLOW;
    *out = result;
    return HYR_RENDER_OK;
}

static float plane_length(Hyr3DPlane p) { return sqrtf(p.x * p.x + p.y * p.y + p.z * p.z); }
static Hyr3DPlane plane_normalize(Hyr3DPlane p) {
    float len = plane_length(p);
    return (Hyr3DPlane){p.x / len, p.y / len, p.z / len, p.w / len};
}

HyrRenderStatus hyr3d_frustum_extract(const float m[16], Hyr3DFrustum *out) {
    Hyr3DPlane raw[6];
    if (m == NULL || out == NULL) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 16u; ++i) if (!finite_float(m[i])) return HYR_RENDER_INVALID;
    /* Column-major matrix; clip-space depth uses 0 <= z <= w. */
    raw[0] = (Hyr3DPlane){m[3] + m[0], m[7] + m[4], m[11] + m[8], m[15] + m[12]};
    raw[1] = (Hyr3DPlane){m[3] - m[0], m[7] - m[4], m[11] - m[8], m[15] - m[12]};
    raw[2] = (Hyr3DPlane){m[3] + m[1], m[7] + m[5], m[11] + m[9], m[15] + m[13]};
    raw[3] = (Hyr3DPlane){m[3] - m[1], m[7] - m[5], m[11] - m[9], m[15] - m[13]};
    raw[4] = (Hyr3DPlane){m[2], m[6], m[10], m[14]};
    raw[5] = (Hyr3DPlane){m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]};
    for (unsigned i = 0u; i < 6u; ++i) {
        float len = plane_length(raw[i]);
        if (!finite_float(len) || len < 1.0e-12f) return HYR_RENDER_INVALID;
        out->planes[i] = plane_normalize(raw[i]);
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_aabb_visible(const Hyr3DFrustum *frustum, Hyr3DVec3 min, Hyr3DVec3 max, int *visible) {
    if (frustum == NULL || visible == NULL || !vec3_finite(min) || !vec3_finite(max) || min.x > max.x || min.y > max.y || min.z > max.z) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 6u; ++i) {
        Hyr3DPlane p = frustum->planes[i];
        Hyr3DVec3 positive = {p.x >= 0.0f ? max.x : min.x, p.y >= 0.0f ? max.y : min.y, p.z >= 0.0f ? max.z : min.z};
        if (!finite_float(p.x) || !finite_float(p.y) || !finite_float(p.z) || !finite_float(p.w)) return HYR_RENDER_INVALID;
        if (p.x * positive.x + p.y * positive.y + p.z * positive.z + p.w < 0.0f) { *visible = 0; return HYR_RENDER_OK; }
    }
    *visible = 1;
    return HYR_RENDER_OK;
}

static float clip_distance(Hyr3DClipVertex v, unsigned plane) {
    switch (plane) {
        case 0u: return v.clip.x + v.clip.w;
        case 1u: return v.clip.w - v.clip.x;
        case 2u: return v.clip.y + v.clip.w;
        case 3u: return v.clip.w - v.clip.y;
        case 4u: return v.clip.z;
        default: return v.clip.w - v.clip.z;
    }
}
static Hyr3DClipVertex clip_lerp(Hyr3DClipVertex a, Hyr3DClipVertex b, float t) {
    Hyr3DClipVertex r;
    r.clip.x = a.clip.x + (b.clip.x - a.clip.x) * t;
    r.clip.y = a.clip.y + (b.clip.y - a.clip.y) * t;
    r.clip.z = a.clip.z + (b.clip.z - a.clip.z) * t;
    r.clip.w = a.clip.w + (b.clip.w - a.clip.w) * t;
    for (unsigned i = 0u; i < 4u; ++i) r.attributes[i] = a.attributes[i] + (b.attributes[i] - a.attributes[i]) * t;
    return r;
}

HyrRenderStatus hyr3d_clip_triangle(const Hyr3DClipVertex triangle[3], Hyr3DClipVertex *out_vertices, size_t capacity, size_t *required) {
    Hyr3DClipVertex a[HYR3D_CLIP_VERTEX_CAPACITY], b[HYR3D_CLIP_VERTEX_CAPACITY];
    size_t count = 3u;
    if (triangle == NULL || required == NULL || (out_vertices == NULL && capacity != 0u)) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 3u; ++i) {
        if (!vec4_finite(triangle[i].clip)) return HYR_RENDER_INVALID;
        for (unsigned j = 0u; j < 4u; ++j) if (!finite_float(triangle[i].attributes[j])) return HYR_RENDER_INVALID;
        a[i] = triangle[i];
    }
    for (unsigned plane = 0u; plane < 6u && count != 0u; ++plane) {
        size_t out_count = 0u;
        for (size_t i = 0u; i < count; ++i) {
            Hyr3DClipVertex current = a[i], previous = a[(i + count - 1u) % count];
            float dc = clip_distance(current, plane), dp = clip_distance(previous, plane);
            int current_inside, previous_inside;
            if (!finite_float(dc) || !finite_float(dp)) return HYR_RENDER_OVERFLOW;
            current_inside = dc >= 0.0f; previous_inside = dp >= 0.0f;
            if (current_inside != previous_inside) {
                float denominator = dp - dc;
                if (fabsf(denominator) < 1.0e-20f || out_count >= HYR3D_CLIP_VERTEX_CAPACITY) return HYR_RENDER_OVERFLOW;
                b[out_count] = clip_lerp(previous, current, dp / denominator);
                if (!vec4_finite(b[out_count].clip)) return HYR_RENDER_OVERFLOW;
                for (unsigned attr = 0u; attr < 4u; ++attr) if (!finite_float(b[out_count].attributes[attr])) return HYR_RENDER_OVERFLOW;
                ++out_count;
            }
            if (current_inside) {
                if (out_count >= HYR3D_CLIP_VERTEX_CAPACITY) return HYR_RENDER_OVERFLOW;
                b[out_count++] = current;
            }
        }
        count = out_count;
        memcpy(a, b, count * sizeof(a[0]));
    }
    *required = count;
    if (count > capacity) return HYR_RENDER_BUFFER_SMALL;
    if (count != 0u) memcpy(out_vertices, a, count * sizeof(a[0]));
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_perspective_interpolate(const float barycentric[3], const float reciprocal_w[3], const float attributes[3][4], float out_attributes[4]) {
    double denominator = 0.0, values[4] = {0.0, 0.0, 0.0, 0.0};
    if (barycentric == NULL || reciprocal_w == NULL || attributes == NULL || out_attributes == NULL) return HYR_RENDER_INVALID;
    for (unsigned i = 0u; i < 3u; ++i) {
        if (!finite_float(barycentric[i]) || barycentric[i] < 0.0f || !finite_float(reciprocal_w[i]) || reciprocal_w[i] <= 0.0f) return HYR_RENDER_INVALID;
        denominator += (double)barycentric[i] * reciprocal_w[i];
        for (unsigned c = 0u; c < 4u; ++c) {
            if (!finite_float(attributes[i][c])) return HYR_RENDER_INVALID;
            values[c] += (double)barycentric[i] * reciprocal_w[i] * attributes[i][c];
        }
    }
    if (!isfinite(denominator) || denominator <= 1.0e-20) return HYR_RENDER_INVALID;
    for (unsigned c = 0u; c < 4u; ++c) {
        double value = values[c] / denominator;
        if (!isfinite(value) || fabs(value) > FLT_MAX) return HYR_RENDER_OVERFLOW;
        out_attributes[c] = (float)value;
    }
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_depth24_test_and_write(uint32_t *depth, size_t count, size_t index, uint32_t value, int *passed) {
    if (depth == NULL || passed == NULL || index >= count || value > UINT32_C(0x00ffffff)) return HYR_RENDER_INVALID;
    if (value > depth[index]) { depth[index] = value; *passed = 1; }
    else *passed = 0;
    return HYR_RENDER_OK;
}

static uint32_t spread_bits16(uint32_t value) {
    value = (value | (value << 8)) & UINT32_C(0x00ff00ff);
    value = (value | (value << 4)) & UINT32_C(0x0f0f0f0f);
    value = (value | (value << 2)) & UINT32_C(0x33333333);
    value = (value | (value << 1)) & UINT32_C(0x55555555);
    return value;
}
HyrRenderStatus hyr3d_morton_offset(uint32_t width, uint32_t height, uint32_t x, uint32_t y, size_t *out_offset) {
    if (out_offset == NULL || width == 0u || height == 0u || width != height || width > 65536u ||
        (width & (width - 1u)) != 0u || x >= width || y >= height) return HYR_RENDER_INVALID;
    {
        uint64_t address = (uint64_t)(spread_bits16(x) | (spread_bits16(y) << 1));
        if (address > SIZE_MAX) return HYR_RENDER_OVERFLOW;
        *out_offset = (size_t)address;
    }
    return HYR_RENDER_OK;
}

static int top_left_3d(Hyr3DVertex a, Hyr3DVertex b) {
    int64_t dx = (int64_t)b.x_q8 - a.x_q8, dy = (int64_t)b.y_q8 - a.y_q8;
    return dy < 0 || (dy == 0 && dx > 0);
}
static int64_t edge_3d(Hyr3DVertex a, Hyr3DVertex b, int64_t x, int64_t y) {
    return ((int64_t)b.x_q8 - a.x_q8) * (y - a.y_q8) - ((int64_t)b.y_q8 - a.y_q8) * (x - a.x_q8);
}
static uint32_t perspective_color(Hyr3DVertex a, Hyr3DVertex b, Hyr3DVertex c, double wa, double wb, double wc) {
    double denom = wa * a.reciprocal_w + wb * b.reciprocal_w + wc * c.reciprocal_w;
    uint32_t out = 0u;
    if (denom <= 1.0e-30) return 0u;
    for (unsigned shift = 0u; shift <= 24u; shift += 8u) {
        double value = (wa * a.reciprocal_w * channel(a.color_argb, shift) + wb * b.reciprocal_w * channel(b.color_argb, shift) + wc * c.reciprocal_w * channel(c.color_argb, shift)) / denom;
        if (value < 0.0) value = 0.0;
        if (value > 255.0) value = 255.0;
        out |= (uint32_t)floor(value + 0.5) << shift;
    }
    return out;
}

HyrRenderStatus hyr3d_raster_triangle(Hyr3DTarget target, Hyr3DVertex a, Hyr3DVertex b, Hyr3DVertex c) {
    size_t required_pixels;
    int64_t area, min_x, min_y, max_x, max_y;
    if (target.color_argb == NULL || target.depth24 == NULL || target.width == 0u || target.height == 0u ||
        target.width > HYR_RENDER_MAX_DIMENSION || target.height > HYR_RENDER_MAX_DIMENSION || target.pitch_pixels < target.width ||
        (size_t)target.pitch_pixels > SIZE_MAX / target.height) return HYR_RENDER_INVALID;
    required_pixels = (size_t)target.pitch_pixels * target.height;
    if (required_pixels > target.color_bytes / sizeof(uint32_t) || required_pixels > target.depth_bytes / sizeof(uint32_t) ||
        a.depth24 > UINT32_C(0x00ffffff) || b.depth24 > UINT32_C(0x00ffffff) || c.depth24 > UINT32_C(0x00ffffff) ||
        !finite_float(a.reciprocal_w) || !finite_float(b.reciprocal_w) || !finite_float(c.reciprocal_w) ||
        a.reciprocal_w <= 0.0f || b.reciprocal_w <= 0.0f || c.reciprocal_w <= 0.0f ||
        llabs((long long)a.x_q8) > MAX_SCREEN_Q8 || llabs((long long)a.y_q8) > MAX_SCREEN_Q8 ||
        llabs((long long)b.x_q8) > MAX_SCREEN_Q8 || llabs((long long)b.y_q8) > MAX_SCREEN_Q8 ||
        llabs((long long)c.x_q8) > MAX_SCREEN_Q8 || llabs((long long)c.y_q8) > MAX_SCREEN_Q8) return HYR_RENDER_INVALID;
    area = edge_3d(a, b, c.x_q8, c.y_q8);
    if (area == 0) return HYR_RENDER_OK;
    if (area < 0) { Hyr3DVertex temp = b; b = c; c = temp; area = -area; }
    min_x = a.x_q8; if (b.x_q8 < min_x) min_x = b.x_q8; if (c.x_q8 < min_x) min_x = c.x_q8;
    min_y = a.y_q8; if (b.y_q8 < min_y) min_y = b.y_q8; if (c.y_q8 < min_y) min_y = c.y_q8;
    max_x = a.x_q8; if (b.x_q8 > max_x) max_x = b.x_q8; if (c.x_q8 > max_x) max_x = c.x_q8;
    max_y = a.y_q8; if (b.y_q8 > max_y) max_y = b.y_q8; if (c.y_q8 > max_y) max_y = c.y_q8;
    {
        int64_t x0 = min_x / Q8_ONE, y0 = min_y / Q8_ONE, x1 = max_x / Q8_ONE, y1 = max_y / Q8_ONE;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= target.width) x1 = (int64_t)target.width - 1;
        if (y1 >= target.height) y1 = (int64_t)target.height - 1;
        if (x0 > x1 || y0 > y1) return HYR_RENDER_OK;
        for (int64_t y = y0; y <= y1; ++y) for (int64_t x = x0; x <= x1; ++x) {
            int64_t px = x * Q8_ONE + 128, py = y * Q8_ONE + 128;
            int64_t e0 = edge_3d(a, b, px, py), e1 = edge_3d(b, c, px, py), e2 = edge_3d(c, a, px, py);
            if ((e0 > 0 || (e0 == 0 && top_left_3d(a, b))) && (e1 > 0 || (e1 == 0 && top_left_3d(b, c))) && (e2 > 0 || (e2 == 0 && top_left_3d(c, a)))) {
                double wa = (double)e1 / (double)area, wb = (double)e2 / (double)area, wc = (double)e0 / (double)area;
                double depth = wa * a.depth24 + wb * b.depth24 + wc * c.depth24;
                uint32_t d = (uint32_t)(depth < 0.0 ? 0.0 : (depth > 16777215.0 ? 16777215.0 : floor(depth + 0.5)));
                size_t at = (size_t)y * target.pitch_pixels + (size_t)x;
                if (d > target.depth24[at]) {
                    target.depth24[at] = d;
                    target.color_argb[at] = perspective_color(a, b, c, wa, wb, wc);
                }
            }
        }
    }
    return HYR_RENDER_OK;
}

static Hyr3DVec3 vec3_add(Hyr3DVec3 a, Hyr3DVec3 b) { return (Hyr3DVec3){a.x+b.x,a.y+b.y,a.z+b.z}; }
static Hyr3DVec3 vec3_sub(Hyr3DVec3 a, Hyr3DVec3 b) { return (Hyr3DVec3){a.x-b.x,a.y-b.y,a.z-b.z}; }
static Hyr3DVec3 vec3_scale(Hyr3DVec3 a, float s) { return (Hyr3DVec3){a.x*s,a.y*s,a.z*s}; }
static float vec3_dot(Hyr3DVec3 a, Hyr3DVec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static Hyr3DVec3 vec3_cross(Hyr3DVec3 a, Hyr3DVec3 b) { return (Hyr3DVec3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
static int vec3_normalize(Hyr3DVec3 a, Hyr3DVec3 *out) {
    float len2 = vec3_dot(a,a);
    if (!finite_float(len2) || len2 < 1.0e-20f) return 0;
    *out = vec3_scale(a, 1.0f / sqrtf(len2));
    return vec3_finite(*out);
}

HyrRenderStatus hyr3d_tangent_basis(Hyr3DVec3 normal, Hyr3DVec3 tangent, float handedness, Hyr3DVec3 *out_normal, Hyr3DVec3 *out_tangent, Hyr3DVec3 *out_bitangent) {
    Hyr3DVec3 n, t, b;
    if (out_normal == NULL || out_tangent == NULL || out_bitangent == NULL || !vec3_finite(normal) || !vec3_finite(tangent) || !finite_float(handedness) || fabsf(handedness) < 0.5f) return HYR_RENDER_INVALID;
    if (!vec3_normalize(normal, &n)) return HYR_RENDER_INVALID;
    t = vec3_sub(tangent, vec3_scale(n, vec3_dot(n, tangent)));
    if (!vec3_normalize(t, &t)) return HYR_RENDER_INVALID;
    b = vec3_scale(vec3_cross(n, t), handedness < 0.0f ? -1.0f : 1.0f);
    if (!vec3_normalize(b, &b)) return HYR_RENDER_INVALID;
    *out_normal = n; *out_tangent = t; *out_bitangent = b;
    return HYR_RENDER_OK;
}

static float clamp01f(float value) { return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value); }
static Hyr3DVec3 fresnel_schlick(float cos_theta, Hyr3DVec3 f0) {
    float f = powf(1.0f - clamp01f(cos_theta), 5.0f);
    return (Hyr3DVec3){f0.x + (1.0f-f0.x)*f, f0.y + (1.0f-f0.y)*f, f0.z + (1.0f-f0.z)*f};
}

HyrRenderStatus hyr3d_ggx_lighting(Hyr3DVec3 normal, Hyr3DVec3 view, Hyr3DVec3 light, Hyr3DVec3 albedo, float roughness, float metallic, Hyr3DVec3 *out) {
    Hyr3DVec3 n, v, l, h, f0, f, diffuse, specular;
    float n_dot_v, n_dot_l, n_dot_h, v_dot_h, alpha, alpha2, denom, distribution, k, gv, gl, geometry;
    if (out == NULL || !vec3_finite(normal) || !vec3_finite(view) || !vec3_finite(light) || !vec3_finite(albedo) ||
        !finite_float(roughness) || !finite_float(metallic) || roughness < 0.045f || roughness > 1.0f || metallic < 0.0f || metallic > 1.0f ||
        albedo.x < 0.0f || albedo.y < 0.0f || albedo.z < 0.0f) return HYR_RENDER_INVALID;
    if (!vec3_normalize(normal,&n) || !vec3_normalize(view,&v) || !vec3_normalize(light,&l) || !vec3_normalize(vec3_add(v,l),&h)) return HYR_RENDER_INVALID;
    n_dot_v = fmaxf(vec3_dot(n,v),0.0f); n_dot_l = fmaxf(vec3_dot(n,l),0.0f);
    n_dot_h = fmaxf(vec3_dot(n,h),0.0f); v_dot_h = fmaxf(vec3_dot(v,h),0.0f);
    if (n_dot_v <= 0.0f || n_dot_l <= 0.0f) { *out = (Hyr3DVec3){0,0,0}; return HYR_RENDER_OK; }
    alpha = roughness * roughness; alpha2 = alpha * alpha;
    denom = n_dot_h * n_dot_h * (alpha2 - 1.0f) + 1.0f;
    distribution = alpha2 / fmaxf(PI_F * denom * denom, 1.0e-8f);
    k = (roughness + 1.0f) * (roughness + 1.0f) / 8.0f;
    gv = n_dot_v / (n_dot_v * (1.0f-k) + k); gl = n_dot_l / (n_dot_l * (1.0f-k) + k);
    geometry = gv * gl;
    f0 = (Hyr3DVec3){0.04f + (albedo.x-0.04f)*metallic, 0.04f + (albedo.y-0.04f)*metallic, 0.04f + (albedo.z-0.04f)*metallic};
    f = fresnel_schlick(v_dot_h, f0);
    specular = vec3_scale(f, distribution * geometry / fmaxf(4.0f*n_dot_v*n_dot_l, 1.0e-6f));
    diffuse = (Hyr3DVec3){(1.0f-f.x)*(1.0f-metallic)*albedo.x/PI_F, (1.0f-f.y)*(1.0f-metallic)*albedo.y/PI_F, (1.0f-f.z)*(1.0f-metallic)*albedo.z/PI_F};
    *out = vec3_scale(vec3_add(diffuse,specular),n_dot_l);
    if (!vec3_finite(*out)) return HYR_RENDER_OVERFLOW;
    return HYR_RENDER_OK;
}

static float linear_to_srgb(float value) {
    value = fmaxf(value, 0.0f);
    return value <= 0.0031308f ? 12.92f * value : 1.055f * powf(value, 1.0f/2.4f) - 0.055f;
}
static uint32_t to_byte(float value) {
    float scaled = clamp01f(value) * 255.0f;
    return (uint32_t)floorf(scaled + 0.5f);
}

HyrRenderStatus hyr3d_tonemap_aces(Hyr3DVec3 hdr, float exposure, uint32_t *out_argb) {
    float values[3]; uint32_t r,g,b;
    if (out_argb == NULL || !vec3_finite(hdr) || !finite_float(exposure) || exposure <= 0.0f || hdr.x < 0.0f || hdr.y < 0.0f || hdr.z < 0.0f) return HYR_RENDER_INVALID;
    values[0] = hdr.x * exposure; values[1] = hdr.y * exposure; values[2] = hdr.z * exposure;
    for (unsigned i = 0u; i < 3u; ++i) {
        float x = values[i];
        float mapped = (x * (2.51f*x + 0.03f)) / (x * (2.43f*x + 0.59f) + 0.14f);
        if (!finite_float(mapped)) return HYR_RENDER_OVERFLOW;
        values[i] = linear_to_srgb(clamp01f(mapped));
    }
    r = to_byte(values[0]); g = to_byte(values[1]); b = to_byte(values[2]);
    *out_argb = UINT32_C(0xff000000) | (r << 16) | (g << 8) | b;
    return HYR_RENDER_OK;
}

HyrRenderStatus hyr3d_bin_light_rect(Hyr3DTileBins bins, uint32_t viewport_width, uint32_t viewport_height, uint32_t tile_size, Hyr2DRect rect, uint16_t light_index) {
    uint32_t expected_x, expected_y;
    int64_t left, top, right, bottom;
    uint32_t x0, y0, x1, y1;
    size_t tile_count;
    if (bins.counts == NULL || bins.light_indices == NULL || viewport_width == 0u || viewport_height == 0u ||
        viewport_width > HYR_RENDER_MAX_DIMENSION || viewport_height > HYR_RENDER_MAX_DIMENSION || tile_size == 0u || tile_size > 1024u || !rect_valid(rect) ||
        bins.max_per_tile == 0u || bins.max_per_tile > HYR3D_MAX_LIGHTS_PER_TILE) return HYR_RENDER_INVALID;
    expected_x = (viewport_width + tile_size - 1u) / tile_size; expected_y = (viewport_height + tile_size - 1u) / tile_size;
    if (bins.tiles_x != expected_x || bins.tiles_y != expected_y || (size_t)expected_x > SIZE_MAX / expected_y) return HYR_RENDER_INVALID;
    tile_count = (size_t)expected_x * expected_y;
    if (tile_count > bins.counts_bytes / sizeof(uint16_t) || tile_count > SIZE_MAX / bins.max_per_tile || tile_count * bins.max_per_tile > bins.indices_bytes / sizeof(uint16_t)) return HYR_RENDER_INVALID;
    left = rect.x; top = rect.y; right = left + rect.width; bottom = top + rect.height;
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right > viewport_width) right = viewport_width;
    if (bottom > viewport_height) bottom = viewport_height;
    if (left >= right || top >= bottom) return HYR_RENDER_OK;
    x0 = (uint32_t)left / tile_size; y0 = (uint32_t)top / tile_size;
    x1 = ((uint32_t)right - 1u) / tile_size; y1 = ((uint32_t)bottom - 1u) / tile_size;
    /* Capacity preflight makes a multi-tile append transactional. */
    for (uint32_t y = y0; y <= y1; ++y) for (uint32_t x = x0; x <= x1; ++x) {
        size_t tile = (size_t)y * bins.tiles_x + x;
        if (bins.counts[tile] >= bins.max_per_tile) return HYR_RENDER_BUFFER_SMALL;
    }
    for (uint32_t y = y0; y <= y1; ++y) for (uint32_t x = x0; x <= x1; ++x) {
        size_t tile = (size_t)y * bins.tiles_x + x;
        bins.light_indices[tile * bins.max_per_tile + bins.counts[tile]] = light_index;
        ++bins.counts[tile];
    }
    return HYR_RENDER_OK;
}
