#include "reaper/studio_spatial_renderer.h"
#include "reaper/ui_spatial.h"

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define SPATIAL_PI 3.14159265358979323846f
#define SPATIAL_MAX_SURFACES 16u
#define SPATIAL_BUTTON_COUNT 7u
#define SPATIAL_GLOW_RADIUS 1

typedef struct {
    float x, y, z;
    float nx, ny, nz;
} ProjectedVertex;

typedef struct {
    float x, y, width, height;
    float depth, z_order, radius, bevel;
    float shadow, opacity;
    ReaperUiSpatialMaterial material;
    uint32_t segments;
} SpatialSurface;

struct ReaperStudioSpatialRenderer {
    uint32_t width;
    uint32_t height;
    size_t pixel_count;
    uint32_t *pixels;
    float *color;
    float *depth;
    float *glow;
    float *glow_temp;
    ReaperStudioSpatialManifest manifest;
    float hover_amount[SPATIAL_BUTTON_COUNT];
    float hover_velocity[SPATIAL_BUTTON_COUNT];
    double last_frame_time_seconds;
    int has_frame_time;
};

static int finite_range(double value, double low, double high) {
    return isfinite(value) && value >= low && value <= high;
}

static float clamp_float(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float dot3(float ax, float ay, float az, float bx, float by, float bz) {
    return ax * bx + ay * by + az * bz;
}

static void normalize3(float *x, float *y, float *z) {
    const float length = sqrtf((*x) * (*x) + (*y) * (*y) + (*z) * (*z));
    if (length > 0.00001f) {
        *x /= length;
        *y /= length;
        *z /= length;
    }
}

static float linear_to_srgb(float value) {
    value = clamp_float(value, 0.0f, 1.0f);
    if (value <= 0.0031308f) return value * 12.92f;
    return 1.055f * powf(value, 1.0f / 2.4f) - 0.055f;
}

static void free_surfaces(ReaperStudioSpatialRenderer *renderer) {
    if (renderer == NULL) return;
    free(renderer->pixels);
    free(renderer->color);
    free(renderer->depth);
    free(renderer->glow);
    free(renderer->glow_temp);
    renderer->pixels = NULL;
    renderer->color = NULL;
    renderer->depth = NULL;
    renderer->glow = NULL;
    renderer->glow_temp = NULL;
    renderer->pixel_count = 0u;
}

ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_resize(
    ReaperStudioSpatialRenderer *renderer, uint32_t width, uint32_t height) {
    size_t count;
    if (renderer == NULL || width == 0u || height == 0u ||
        width > REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE ||
        height > REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE ||
        (size_t)width > SIZE_MAX / (size_t)height) {
        return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    }
    count = (size_t)width * (size_t)height;
    if (count > SIZE_MAX / (3u * sizeof(float)) ||
        count > SIZE_MAX / sizeof(uint32_t)) {
        return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    }
    if (renderer->width == width && renderer->height == height &&
        renderer->pixels != NULL) return REAPER_STUDIO_SPATIAL_RENDER_OK;

    free_surfaces(renderer);
    renderer->pixels = (uint32_t *)calloc(count, sizeof *renderer->pixels);
    renderer->color = (float *)calloc(count * 3u, sizeof *renderer->color);
    renderer->depth = (float *)malloc(count * sizeof *renderer->depth);
    renderer->glow = (float *)calloc(count * 3u, sizeof *renderer->glow);
    renderer->glow_temp = (float *)calloc(count * 3u, sizeof *renderer->glow_temp);
    if (renderer->pixels == NULL || renderer->color == NULL ||
        renderer->depth == NULL || renderer->glow == NULL ||
        renderer->glow_temp == NULL) {
        free_surfaces(renderer);
        renderer->width = 0u;
        renderer->height = 0u;
        return REAPER_STUDIO_SPATIAL_RENDER_OUT_OF_MEMORY;
    }
    renderer->width = width;
    renderer->height = height;
    renderer->pixel_count = count;
    return REAPER_STUDIO_SPATIAL_RENDER_OK;
}

ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_create(
    uint32_t width, uint32_t height, ReaperStudioSpatialRenderer **out_renderer) {
    ReaperStudioSpatialRenderer *renderer;
    ReaperStudioSpatialRenderResult result;
    if (out_renderer == NULL) return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    *out_renderer = NULL;
    renderer = (ReaperStudioSpatialRenderer *)calloc(1u, sizeof *renderer);
    if (renderer == NULL) return REAPER_STUDIO_SPATIAL_RENDER_OUT_OF_MEMORY;
    reaper_studio_spatial_manifest_default(&renderer->manifest);
    result = reaper_studio_spatial_renderer_resize(renderer, width, height);
    if (result != REAPER_STUDIO_SPATIAL_RENDER_OK) {
        free(renderer);
        return result;
    }
    *out_renderer = renderer;
    return REAPER_STUDIO_SPATIAL_RENDER_OK;
}

void reaper_studio_spatial_renderer_destroy(ReaperStudioSpatialRenderer *renderer) {
    if (renderer == NULL) return;
    free_surfaces(renderer);
    free(renderer);
}

ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_set_manifest(
    ReaperStudioSpatialRenderer *renderer, const ReaperStudioSpatialManifest *manifest) {
    if (renderer == NULL || !reaper_studio_spatial_manifest_validate(manifest))
        return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    renderer->manifest = *manifest;
    return REAPER_STUDIO_SPATIAL_RENDER_OK;
}

static void surface_set(SpatialSurface *surface, float x, float y,
                        float width, float height, float depth, float z_order,
                        float radius, float bevel, float shadow, float opacity,
                        const ReaperUiSpatialMaterial *material) {
    memset(surface, 0, sizeof *surface);
    surface->x = x;
    surface->y = y;
    surface->width = width;
    surface->height = height;
    surface->depth = depth;
    surface->z_order = z_order;
    surface->radius = fminf(radius, fminf(width, height) * 0.44f);
    surface->bevel = fminf(bevel, fminf(depth * 0.44f, surface->radius * 0.44f));
    surface->shadow = shadow;
    surface->opacity = opacity;
    surface->segments = 6u;
    surface->material = *material;
}

static void update_hover_dynamics(ReaperStudioSpatialRenderer *renderer,
                                  const ReaperStudioSpatialFrame *frame) {
    const ReaperStudioSpatialManifest *manifest = &renderer->manifest;
    const float width = (float)renderer->width;
    const float height = (float)renderer->height;
    const float margin = fmaxf(5.0f, width * 0.008f);
    const float top = fmaxf(18.0f, height * 0.064f);
    const float parallax = frame->reduced_motion ? 0.0f : manifest->parallax_pixels;
    const float px = ((float)frame->pointer_x - 0.5f) * parallax;
    const float py = ((float)frame->pointer_y - 0.5f) * parallax;
    const float pointer_x = (float)frame->pointer_x * width;
    const float pointer_y = (float)frame->pointer_y * height;
    const float button_width = 40.0f;
    const float button_height = fmaxf(8.0f, top - 6.0f);
    double elapsed = renderer->has_frame_time
        ? frame->time_seconds - renderer->last_frame_time_seconds : 0.05;
    unsigned int steps, step;
    float delta;
    size_t index;

    if (frame->reduced_motion) {
        memset(renderer->hover_amount, 0, sizeof renderer->hover_amount);
        memset(renderer->hover_velocity, 0, sizeof renderer->hover_velocity);
        renderer->last_frame_time_seconds = frame->time_seconds;
        renderer->has_frame_time = 1;
        return;
    }

    if (!isfinite(elapsed) || elapsed < 0.0) elapsed = 0.0;
    if (elapsed > 0.10) elapsed = 0.10;
    steps = (unsigned int)(elapsed * 120.0 + 0.5);
    if (steps < 1u) steps = 1u;
    if (steps > 12u) steps = 12u;
    delta = (float)elapsed / (float)steps;

    for (index = 0u; index < SPATIAL_BUTTON_COUNT; ++index) {
        const float bx = margin + 3.0f + (float)index * 47.0f + px * 1.1f;
        const float by = 4.5f + py * 1.1f;
        const int hovered = pointer_x >= bx && pointer_x <= bx + button_width &&
                            pointer_y >= by && pointer_y <= by + button_height;
        const float target = hovered ? 1.0f : 0.0f;
        float amount = renderer->hover_amount[index];
        float velocity = renderer->hover_velocity[index];

        for (step = 0u; step < steps; ++step) {
            const float spring_force =
                manifest->hover_spring_stiffness * (target - amount);
            const float damping_force = manifest->hover_spring_damping * velocity;
            const float acceleration =
                (spring_force - damping_force) / manifest->hover_spring_mass;
            velocity += acceleration * delta;
            amount += velocity * delta;
            if (amount < 0.0f) {
                amount = 0.0f;
                if (velocity < 0.0f) velocity = 0.0f;
            } else if (amount > 1.0f) {
                amount = 1.0f;
                if (velocity > 0.0f) velocity = 0.0f;
            }
        }
        if (fabsf(target - amount) < 0.0005f && fabsf(velocity) < 0.001f) {
            amount = target;
            velocity = 0.0f;
        }
        renderer->hover_amount[index] = amount;
        renderer->hover_velocity[index] = velocity;
    }

    renderer->last_frame_time_seconds = frame->time_seconds;
    renderer->has_frame_time = 1;
}

static size_t build_scene(const ReaperStudioSpatialRenderer *renderer,
                          const ReaperStudioSpatialFrame *frame,
                          SpatialSurface surfaces[SPATIAL_MAX_SURFACES]) {
    const float width = (float)renderer->width;
    const float height = (float)renderer->height;
    const float margin = fmaxf(5.0f, width * 0.008f);
    const float top = fmaxf(18.0f, height * 0.064f);
    const float bottom = height - fmaxf(12.0f, height * 0.035f);
    const float tree_width = frame->show_project_tree ? fminf(width * 0.145f, 116.0f) : 0.0f;
    const float inspector_width = frame->show_inspector ? fminf(width * 0.14f, 112.0f) : 0.0f;
    const float center_left = tree_width + margin + 2.0f;
    const float center_right = width - inspector_width - margin - 2.0f;
    const float center_width = fmaxf(64.0f, center_right - center_left);
    const float output_height = fminf(height * 0.25f, 240.0f);
    const float editor_height = fmaxf(55.0f, bottom - top - output_height - 6.0f);
    const ReaperStudioSpatialManifest *manifest = &renderer->manifest;
    const float parallax = frame->reduced_motion ? 0.0f : manifest->parallax_pixels;
    const float px = ((float)clamp_float((float)frame->pointer_x, 0.0f, 1.0f) - 0.5f) * parallax;
    const float py = ((float)clamp_float((float)frame->pointer_y, 0.0f, 1.0f) - 0.5f) * parallax;
    const float pulse = frame->reduced_motion ? 0.0f :
        0.5f + 0.5f * sinf((float)frame->time_seconds * manifest->pulse_rate);
    ReaperUiSpatialMaterial shell = manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_OBSIDIAN];
    ReaperUiSpatialMaterial graphite = manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GRAPHITE];
    ReaperUiSpatialMaterial glass = manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GLASS];
    ReaperUiSpatialMaterial gold = manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GOLD];
    ReaperUiSpatialMaterial white = manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_IVORY];
    size_t count = 0u;
    size_t i;
    gold.emissive[0] *= 0.82f + pulse * 0.36f;
    gold.emissive[1] *= 0.82f + pulse * 0.36f;

    surface_set(&surfaces[count++], margin, top - 2.0f, width - 2.0f * margin,
                bottom - top + 4.0f, 13.0f, 1.0f, 11.0f, 3.0f, 0.72f, 0.98f, &shell);
    surface_set(&surfaces[count++], margin, 3.0f, width - 2.0f * margin,
                fmaxf(13.0f, top - 7.0f), 9.0f, 8.0f, 9.0f, 2.2f,
                0.82f, 0.98f, &graphite);
    if (frame->show_project_tree) {
        surface_set(&surfaces[count++], margin + px * 0.45f, top + py * 0.35f,
                    tree_width, bottom - top, 10.0f, 5.0f, 10.0f, 2.2f,
                    0.74f, 0.94f, &glass);
    }
    surface_set(&surfaces[count++], center_left + px * 0.70f, top + py * 0.55f,
                center_width, editor_height, 12.0f, 6.0f, 10.0f, 2.5f,
                0.84f, 0.96f, &graphite);
    surface_set(&surfaces[count++], center_left + px * 0.85f,
                top + editor_height + 5.0f + py * 0.65f,
                center_width, output_height, 11.0f, 7.0f, 9.0f, 2.0f,
                0.95f, 0.96f, &glass);
    if (frame->show_inspector) {
        surface_set(&surfaces[count++], width - inspector_width - margin + px,
                    top + py * 0.4f, inspector_width, bottom - top,
                    10.0f, 4.0f, 10.0f, 2.0f, 0.70f, 0.94f, &graphite);
    }
    surface_set(&surfaces[count++], margin, height - fmaxf(12.0f, height * 0.035f),
                width - 2.0f * margin, fmaxf(8.0f, height * 0.03f),
                7.0f, 9.0f, 6.0f, 1.4f, 0.42f, 0.94f, &shell);

    /* Reaper signal-yellow action islands. Hover changes the real mesh depth,
       emissive channel and soft-shadow envelope, not just a flat tint. */
    for (i = 0u; i < SPATIAL_BUTTON_COUNT; ++i) {
        const float bx = margin + 3.0f + (float)i * 47.0f;
        const float by = 4.5f;
        const float bw = 40.0f;
        const float bh = fmaxf(8.0f, top - 6.0f);
        const float hover = renderer->hover_amount[i];
        const float lift = manifest->hover_lift * hover;
        const float shadow = manifest->idle_shadow +
            (manifest->hover_shadow - manifest->idle_shadow) * hover;
        const ReaperUiSpatialMaterial *button_material =
            (i == 3u) ? &gold : (i == 2u || i == 4u) ? &white : &glass;
        ReaperUiSpatialMaterial material = *button_material;
        material.emissive[0] += manifest->hover_emission * hover;
        material.emissive[1] += manifest->hover_emission * hover * 0.72f;
        material.emissive[2] += manifest->hover_emission * hover * 0.18f;
        surface_set(&surfaces[count++], bx + px * 1.1f, by + py * 1.1f,
                    bw, bh, 5.0f + lift, 13.0f + lift, 4.0f, 1.2f,
                    shadow, 0.98f, &material);
    }
    return count;
}

static void fill_background(ReaperStudioSpatialRenderer *renderer,
                            const ReaperStudioSpatialFrame *frame) {
    uint32_t x, y;
    const float time = frame->reduced_motion ? 0.0f : (float)frame->time_seconds;
    const float pulse_rate = renderer->manifest.pulse_rate;
    for (y = 0u; y < renderer->height; ++y) {
        for (x = 0u; x < renderer->width; ++x) {
            const float u = (float)x / (float)renderer->width;
            const float v = (float)y / (float)renderer->height;
            const float dx = u - (0.78f + 0.018f * sinf(time * pulse_rate * 0.34f));
            const float dy = v - 0.16f;
            const float gx = u - 0.08f;
            const float gy = v - 0.82f;
            const float gold_glow = expf(-(dx * dx * 9.0f + dy * dy * 18.0f));
            const float white_glow = expf(-(gx * gx * 20.0f + gy * gy * 28.0f));
            const float vignette = 0.82f + 0.18f * (1.0f - fabsf(v - 0.5f) * 1.3f);
            const size_t index = ((size_t)y * renderer->width + x) * 3u;
            renderer->color[index] = (0.006f + 0.030f * gold_glow + 0.010f * white_glow) * vignette;
            renderer->color[index + 1u] = (0.008f + 0.017f * gold_glow + 0.011f * white_glow) * vignette;
            renderer->color[index + 2u] = (0.010f + 0.003f * gold_glow + 0.012f * white_glow) * vignette;
        }
    }
}

static void draw_shadow(ReaperStudioSpatialRenderer *renderer,
                        const SpatialSurface *surface) {
    const float sigma = fmaxf(2.0f, surface->depth * 0.82f + 2.0f);
    const float radius = surface->radius;
    const float cx = surface->x + surface->width * 0.5f + surface->depth * 0.16f;
    const float cy = surface->y + surface->height * 0.5f - surface->depth * 0.22f + 1.8f;
    const float half_w = surface->width * 0.5f;
    const float half_h = surface->height * 0.5f;
    const int left = (int)fmaxf(0.0f, floorf(cx - half_w - sigma * 3.0f));
    const int top = (int)fmaxf(0.0f, floorf(cy - half_h - sigma * 3.0f));
    const int right = (int)fminf((float)renderer->width, ceilf(cx + half_w + sigma * 3.0f));
    const int bottom = (int)fminf((float)renderer->height, ceilf(cy + half_h + sigma * 3.0f));
    const float inverse_sigma = 1.0f / (2.0f * sigma * sigma);
    int x, y;
    for (y = top; y < bottom; ++y) {
        for (x = left; x < right; ++x) {
            const float qx = fabsf((float)x + 0.5f - cx) - (half_w - radius);
            const float qy = fabsf((float)y + 0.5f - cy) - (half_h - radius);
            const float ox = fmaxf(qx, 0.0f);
            const float oy = fmaxf(qy, 0.0f);
            const float outside = sqrtf(ox * ox + oy * oy) +
                fminf(fmaxf(qx, qy), 0.0f) - radius;
            const float distance = fmaxf(outside, 0.0f);
            const float alpha = outside < 0.0f ? 0.0f :
                expf(-(distance * distance) * inverse_sigma) * surface->shadow * 0.38f;
            const size_t pixel = (size_t)y * renderer->width + (size_t)x;
            const size_t color_index = pixel * 3u;
            renderer->color[color_index] *= 1.0f - alpha * 0.72f;
            renderer->color[color_index + 1u] *= 1.0f - alpha * 0.72f;
            renderer->color[color_index + 2u] *= 1.0f - alpha * 0.72f;
        }
    }
}

static void add_glow(ReaperStudioSpatialRenderer *renderer, size_t pixel,
                     float red, float green, float blue, float strength) {
    const size_t index = pixel * 3u;
    renderer->glow[index] += red * strength;
    renderer->glow[index + 1u] += green * strength;
    renderer->glow[index + 2u] += blue * strength;
}

static void shade_pixel(ReaperStudioSpatialRenderer *renderer, size_t pixel,
                        const float normal_x, const float normal_y, const float normal_z,
                        const ReaperUiSpatialMaterial *material, float opacity,
                        int focused) {
    const ReaperStudioSpatialManifest *manifest = &renderer->manifest;
    const float key_x = manifest->key_direction[0];
    const float key_y = manifest->key_direction[1];
    const float key_z = manifest->key_direction[2];
    const float fill_x = manifest->fill_direction[0];
    const float fill_y = manifest->fill_direction[1];
    const float fill_z = manifest->fill_direction[2];
    const float view_x = 0.02f, view_y = -0.10f, view_z = 0.99f;
    float half_x = key_x + view_x;
    float half_y = key_y + view_y;
    float half_z = key_z + view_z;
    float diffuse, fill, specular, edge, ndotv;
    float normal[3] = {normal_x, normal_y, normal_z};
    float result[3];
    float *destination = renderer->color + pixel * 3u;
    unsigned channel;
    normalize3(&half_x, &half_y, &half_z);
    diffuse = fmaxf(0.0f, dot3(normal_x, normal_y, normal_z, key_x, key_y, key_z));
    fill = fmaxf(0.0f, dot3(normal_x, normal_y, normal_z, fill_x, fill_y, fill_z));
    ndotv = fmaxf(0.0f, dot3(normal_x, normal_y, normal_z, view_x, view_y, view_z));
    specular = powf(fmaxf(0.0f, dot3(normal_x, normal_y, normal_z,
                                     half_x, half_y, half_z)),
                    7.0f + (1.0f - material->roughness) * 70.0f);
    edge = powf(1.0f - ndotv, 3.0f) * (focused ? 0.26f : 0.13f);
    (void)normal;
    for (channel = 0u; channel < 3u; ++channel) {
        const float albedo = material->albedo[channel];
        const float f0 = 0.04f * (1.0f - material->metallic) +
                         albedo * material->metallic;
        const float ambient = 0.14f + material->ambient_occlusion * 0.13f;
        const float direct = diffuse * manifest->key_intensity *
                             manifest->key_color[channel] * (1.0f - material->metallic);
        const float fill_light = fill * manifest->fill_intensity *
                                 manifest->fill_color[channel] * (1.0f - material->metallic);
        const float reflection = specular * f0 * manifest->key_intensity *
                                 manifest->key_color[channel] * 0.35f;
        const float rim_color = manifest->rim_color[channel] * manifest->rim_intensity;
        const float emissive = material->emissive[channel] + edge * rim_color;
        result[channel] = albedo * (ambient + direct + fill_light) +
                          reflection + emissive;
        result[channel] = clamp_float(result[channel], 0.0f, 4.0f);
        destination[channel] = destination[channel] * (1.0f - opacity) +
                               result[channel] * opacity;
    }
    {
        const float glow_strength = (material->emissive[0] + material->emissive[1] +
                                     material->emissive[2] + edge * 0.30f) * 0.42f;
        if (glow_strength > 0.002f) {
            add_glow(renderer, pixel,
                     material->emissive[0] + edge * 0.72f,
                     material->emissive[1] + edge * 0.52f,
                     material->emissive[2] + edge * 0.12f,
                     glow_strength);
        }
    }
}

static float edge_function(const ProjectedVertex *a, const ProjectedVertex *b,
                           float x, float y) {
    return (x - a->x) * (b->y - a->y) -
           (y - a->y) * (b->x - a->x);
}

static void raster_triangle(ReaperStudioSpatialRenderer *renderer,
                            const ProjectedVertex *a, const ProjectedVertex *b,
                            const ProjectedVertex *c,
                            const ReaperUiSpatialMaterial *material,
                            float opacity, int focused) {
    const float area = edge_function(a, b, c->x, c->y);
    int min_x, min_y, max_x, max_y, x, y;
    if (fabsf(area) < 0.0001f) return;
    min_x = (int)fmaxf(0.0f, floorf(fminf(a->x, fminf(b->x, c->x))));
    min_y = (int)fmaxf(0.0f, floorf(fminf(a->y, fminf(b->y, c->y))));
    max_x = (int)fminf((float)renderer->width - 1.0f, ceilf(fmaxf(a->x, fmaxf(b->x, c->x))));
    max_y = (int)fminf((float)renderer->height - 1.0f, ceilf(fmaxf(a->y, fmaxf(b->y, c->y))));
    for (y = min_y; y <= max_y; ++y) {
        for (x = min_x; x <= max_x; ++x) {
            const float px = (float)x + 0.5f;
            const float py = (float)y + 0.5f;
            const float wa = edge_function(b, c, px, py) / area;
            const float wb = edge_function(c, a, px, py) / area;
            const float wc = edge_function(a, b, px, py) / area;
            const float depth = a->z * wa + b->z * wb + c->z * wc;
            const size_t pixel = (size_t)y * renderer->width + (size_t)x;
            if (wa < -0.0001f || wb < -0.0001f || wc < -0.0001f ||
                depth <= renderer->depth[pixel]) continue;
            {
                float nx = a->nx * wa + b->nx * wb + c->nx * wc;
                float ny = a->ny * wa + b->ny * wb + c->ny * wc;
                float nz = a->nz * wa + b->nz * wb + c->nz * wc;
                normalize3(&nx, &ny, &nz);
                renderer->depth[pixel] = depth;
                shade_pixel(renderer, pixel, nx, ny, nz, material, opacity, focused);
            }
        }
    }
}

static ReaperStudioSpatialRenderResult draw_surface(
    ReaperStudioSpatialRenderer *renderer, const SpatialSurface *surface,
    const ReaperStudioSpatialFrame *frame) {
    ReaperUiSpatialRoundedRectDesc description;
    ReaperUiSpatialVertex vertices[REAPER_UI_SPATIAL_MAX_VERTICES];
    ProjectedVertex projected[REAPER_UI_SPATIAL_MAX_VERTICES];
    uint32_t indices[REAPER_UI_SPATIAL_MAX_INDICES];
    ReaperUiSpatialMesh mesh;
    size_t index;
    description.width = surface->width;
    description.height = surface->height;
    description.depth = surface->depth;
    description.corner_radius = surface->radius;
    description.bevel = surface->bevel;
    description.corner_segments = surface->segments;
    mesh.vertices = vertices;
    mesh.vertex_capacity = REAPER_UI_SPATIAL_MAX_VERTICES;
    mesh.vertex_count = 0u;
    mesh.indices = indices;
    mesh.index_capacity = REAPER_UI_SPATIAL_MAX_INDICES;
    mesh.index_count = 0u;
    if (reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) != REAPER_UI_SPATIAL_OK)
        return REAPER_STUDIO_SPATIAL_RENDER_MESH_FAILED;

    for (index = 0u; index < mesh.vertex_count; ++index) {
        const ReaperUiSpatialVertex *vertex = &mesh.vertices[index];
        ProjectedVertex *out = &projected[index];
        const float camera_skew = renderer->manifest.camera_skew;
        const float camera_lift = renderer->manifest.camera_lift;
        out->x = surface->x + surface->width * 0.5f + vertex->position.x +
                 vertex->position.z * camera_skew;
        out->y = surface->y + surface->height * 0.5f + vertex->position.y -
                 vertex->position.z * camera_lift;
        out->z = surface->z_order + vertex->position.z * 0.5f -
                 vertex->position.y * 0.00008f;
        out->nx = vertex->normal.x;
        out->ny = vertex->normal.y * 0.92f + vertex->normal.z * 0.24f;
        out->nz = vertex->normal.z * 0.92f - vertex->normal.y * 0.24f;
        normalize3(&out->nx, &out->ny, &out->nz);
    }
    for (index = 0u; index + 2u < mesh.index_count; index += 3u) {
        const uint32_t ia = mesh.indices[index];
        const uint32_t ib = mesh.indices[index + 1u];
        const uint32_t ic = mesh.indices[index + 2u];
        raster_triangle(renderer, &projected[ia], &projected[ib], &projected[ic],
                        &surface->material, surface->opacity, frame->window_focused);
    }
    return REAPER_STUDIO_SPATIAL_RENDER_OK;
}

static void blur_glow(ReaperStudioSpatialRenderer *renderer) {
    uint32_t x, y;
    unsigned channel;
    const size_t row = (size_t)renderer->width * 3u;
    for (y = 0u; y < renderer->height; ++y) {
        for (x = 0u; x < renderer->width; ++x) {
            const uint32_t left = x > 0u ? x - 1u : x;
            const uint32_t right = x + 1u < renderer->width ? x + 1u : x;
            for (channel = 0u; channel < 3u; ++channel) {
                const size_t index = (size_t)y * row + (size_t)x * 3u + channel;
                renderer->glow_temp[index] =
                    renderer->glow[(size_t)y * row + (size_t)left * 3u + channel] * 0.25f +
                    renderer->glow[index] * 0.50f +
                    renderer->glow[(size_t)y * row + (size_t)right * 3u + channel] * 0.25f;
            }
        }
    }
    for (y = 0u; y < renderer->height; ++y) {
        const uint32_t up = y > 0u ? y - 1u : y;
        const uint32_t down = y + 1u < renderer->height ? y + 1u : y;
        for (x = 0u; x < renderer->width; ++x) {
            for (channel = 0u; channel < 3u; ++channel) {
                const size_t index = (size_t)y * row + (size_t)x * 3u + channel;
                renderer->glow[index] =
                    renderer->glow_temp[(size_t)up * row + (size_t)x * 3u + channel] * 0.25f +
                    renderer->glow_temp[index] * 0.50f +
                    renderer->glow_temp[(size_t)down * row + (size_t)x * 3u + channel] * 0.25f;
            }
        }
    }
}

static uint32_t pack_pixel(float red, float green, float blue) {
    const uint32_t r = (uint32_t)(clamp_float(linear_to_srgb(red), 0.0f, 1.0f) * 255.0f + 0.5f);
    const uint32_t g = (uint32_t)(clamp_float(linear_to_srgb(green), 0.0f, 1.0f) * 255.0f + 0.5f);
    const uint32_t b = (uint32_t)(clamp_float(linear_to_srgb(blue), 0.0f, 1.0f) * 255.0f + 0.5f);
    return 0xff000000u | (r << 16u) | (g << 8u) | b;
}

ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_render(
    ReaperStudioSpatialRenderer *renderer, const ReaperStudioSpatialFrame *frame) {
    SpatialSurface surfaces[SPATIAL_MAX_SURFACES];
    size_t surface_count, surface_index, pixel;
    if (renderer == NULL || frame == NULL || renderer->pixels == NULL ||
        !finite_range(frame->time_seconds, 0.0, 10000000.0) ||
        !finite_range(frame->pointer_x, 0.0, 1.0) ||
        !finite_range(frame->pointer_y, 0.0, 1.0) ||
        (frame->window_focused != 0 && frame->window_focused != 1) ||
        (frame->reduced_motion != 0 && frame->reduced_motion != 1) ||
        (frame->show_project_tree != 0 && frame->show_project_tree != 1) ||
        (frame->show_inspector != 0 && frame->show_inspector != 1)) {
        return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    }
    update_hover_dynamics(renderer, frame);
    surface_count = build_scene(renderer, frame, surfaces);
    if (surface_count > SPATIAL_MAX_SURFACES) return REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT;
    fill_background(renderer, frame);
    memset(renderer->glow, 0, renderer->pixel_count * 3u * sizeof *renderer->glow);
    for (pixel = 0u; pixel < renderer->pixel_count; ++pixel)
        renderer->depth[pixel] = -FLT_MAX;
    for (surface_index = 0u; surface_index < surface_count; ++surface_index)
        draw_shadow(renderer, &surfaces[surface_index]);
    for (surface_index = 0u; surface_index < surface_count; ++surface_index) {
        ReaperStudioSpatialRenderResult result =
            draw_surface(renderer, &surfaces[surface_index], frame);
        if (result != REAPER_STUDIO_SPATIAL_RENDER_OK) return result;
    }
    blur_glow(renderer);
    for (pixel = 0u; pixel < renderer->pixel_count; ++pixel) {
        const size_t color_index = pixel * 3u;
        renderer->pixels[pixel] = pack_pixel(
            renderer->color[color_index] + renderer->glow[color_index] * renderer->manifest.bloom_strength,
            renderer->color[color_index + 1u] + renderer->glow[color_index + 1u] * renderer->manifest.bloom_strength,
            renderer->color[color_index + 2u] + renderer->glow[color_index + 2u] * renderer->manifest.bloom_strength);
    }
    return REAPER_STUDIO_SPATIAL_RENDER_OK;
}

const uint32_t *reaper_studio_spatial_renderer_pixels(
    const ReaperStudioSpatialRenderer *renderer) {
    return renderer != NULL ? renderer->pixels : NULL;
}

uint32_t reaper_studio_spatial_renderer_width(const ReaperStudioSpatialRenderer *renderer) {
    return renderer != NULL ? renderer->width : 0u;
}

uint32_t reaper_studio_spatial_renderer_height(const ReaperStudioSpatialRenderer *renderer) {
    return renderer != NULL ? renderer->height : 0u;
}

const char *reaper_studio_spatial_renderer_result_name(ReaperStudioSpatialRenderResult result) {
    switch (result) {
        case REAPER_STUDIO_SPATIAL_RENDER_OK: return "ok";
        case REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_STUDIO_SPATIAL_RENDER_OUT_OF_MEMORY: return "out-of-memory";
        case REAPER_STUDIO_SPATIAL_RENDER_MESH_FAILED: return "mesh-generation-failed";
        default: return "unknown";
    }
}
