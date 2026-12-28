#include "reaper/ui_spatial.h"

#include <math.h>
#include <string.h>

#define REAPER_UI_SPATIAL_PI 3.14159265358979323846f
#define REAPER_UI_SPATIAL_EPSILON 0.00001f

typedef struct {
    float x;
    float y;
} ReaperUiSpatialPoint;

typedef struct {
    float inset;
    float z;
    float normal_radial_scale;
    float normal_z;
} ReaperUiSpatialRing;

static int finite_between(float value, float minimum, float maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static void contour_point(const ReaperUiSpatialRoundedRectDesc *description,
                          float inset, size_t point_index, size_t points_per_corner,
                          ReaperUiSpatialPoint *point, float *normal_x, float *normal_y,
                          float *tangent_x, float *tangent_y) {
    const float half_width = description->width * 0.5f - inset;
    const float half_height = description->height * 0.5f - inset;
    float radius = description->corner_radius - inset;
    const size_t corner = point_index / points_per_corner;
    const size_t step = point_index % points_per_corner;
    const float fraction = (float)step / (float)(points_per_corner - 1u);
    const float angle = ((float)corner * 90.0f + fraction * 90.0f) *
                        (REAPER_UI_SPATIAL_PI / 180.0f);
    float center_x;
    float center_y;
    float cosine;
    float sine;

    if (radius < 0.0f) radius = 0.0f;
    cosine = cosf(angle);
    sine = sinf(angle);

    switch (corner) {
        case 0u:
            center_x = half_width - radius;
            center_y = half_height - radius;
            break;
        case 1u:
            center_x = -half_width + radius;
            center_y = half_height - radius;
            break;
        case 2u:
            center_x = -half_width + radius;
            center_y = -half_height + radius;
            break;
        default:
            center_x = half_width - radius;
            center_y = -half_height + radius;
            break;
    }

    point->x = center_x + cosine * radius;
    point->y = center_y + sine * radius;
    *normal_x = cosine;
    *normal_y = sine;
    *tangent_x = -sine;
    *tangent_y = cosine;
}

static ReaperUiSpatialRing ring_at(
    const ReaperUiSpatialRoundedRectDesc *description,
    size_t segment_index, size_t segment_count, size_t local_ring) {
    const float bevel = description->bevel;
    const float half_normal = 0.70710678118f;
    ReaperUiSpatialRing ring;

    if (bevel <= 0.0f) {
        ring.inset = 0.0f;
        ring.z = local_ring == 0u ? 0.0f : description->depth;
        ring.normal_radial_scale = 1.0f;
        ring.normal_z = 0.0f;
        return ring;
    }

    if (segment_count == 2u) {
        if (segment_index == 0u) {
            ring.inset = local_ring == 0u ? bevel : 0.0f;
            ring.z = local_ring == 0u ? 0.0f : bevel;
            ring.normal_radial_scale = half_normal;
            ring.normal_z = -half_normal;
        } else {
            ring.inset = local_ring == 0u ? 0.0f : bevel;
            ring.z = local_ring == 0u ? description->depth - bevel : description->depth;
            ring.normal_radial_scale = half_normal;
            ring.normal_z = half_normal;
        }
        return ring;
    }

    if (segment_index == 0u) {
        ring.inset = local_ring == 0u ? bevel : 0.0f;
        ring.z = local_ring == 0u ? 0.0f : bevel;
        ring.normal_radial_scale = half_normal;
        ring.normal_z = -half_normal;
    } else if (segment_index == 1u) {
        ring.inset = 0.0f;
        ring.z = local_ring == 0u ? bevel : description->depth - bevel;
        ring.normal_radial_scale = 1.0f;
        ring.normal_z = 0.0f;
    } else {
        ring.inset = local_ring == 0u ? 0.0f : bevel;
        ring.z = local_ring == 0u ? description->depth - bevel : description->depth;
        ring.normal_radial_scale = half_normal;
        ring.normal_z = half_normal;
    }
    return ring;
}

static ReaperUiSpatialVertex make_side_vertex(
    const ReaperUiSpatialRoundedRectDesc *description,
    const ReaperUiSpatialRing *ring, size_t point_index,
    size_t points_per_corner, size_t point_count) {
    ReaperUiSpatialVertex vertex;
    ReaperUiSpatialPoint point;
    float normal_x;
    float normal_y;
    float tangent_x;
    float tangent_y;
    float normal_length;

    memset(&vertex, 0, sizeof vertex);
    contour_point(description, ring->inset, point_index, points_per_corner,
                  &point, &normal_x, &normal_y, &tangent_x, &tangent_y);
    vertex.position.x = point.x;
    vertex.position.y = point.y;
    vertex.position.z = ring->z;

    normal_x *= ring->normal_radial_scale;
    normal_y *= ring->normal_radial_scale;
    normal_length = sqrtf(normal_x * normal_x + normal_y * normal_y +
                          ring->normal_z * ring->normal_z);
    if (normal_length > REAPER_UI_SPATIAL_EPSILON) {
        vertex.normal.x = normal_x / normal_length;
        vertex.normal.y = normal_y / normal_length;
        vertex.normal.z = ring->normal_z / normal_length;
    }

    vertex.tangent[0] = tangent_x;
    vertex.tangent[1] = tangent_y;
    vertex.tangent[2] = 0.0f;
    vertex.tangent[3] = 1.0f;
    vertex.uv[0] = (float)point_index / (float)point_count;
    vertex.uv[1] = ring->z / description->depth;
    return vertex;
}

static ReaperUiSpatialVertex make_cap_vertex(
    const ReaperUiSpatialRoundedRectDesc *description,
    const ReaperUiSpatialRing *ring, size_t point_index,
    size_t points_per_corner, int top) {
    ReaperUiSpatialVertex vertex;
    ReaperUiSpatialPoint point;
    float normal_x;
    float normal_y;
    float tangent_x;
    float tangent_y;

    memset(&vertex, 0, sizeof vertex);
    contour_point(description, ring->inset, point_index, points_per_corner,
                  &point, &normal_x, &normal_y, &tangent_x, &tangent_y);
    (void)normal_x;
    (void)normal_y;
    (void)tangent_x;
    (void)tangent_y;
    vertex.position.x = point.x;
    vertex.position.y = point.y;
    vertex.position.z = ring->z;
    vertex.normal.z = top ? 1.0f : -1.0f;
    vertex.tangent[0] = 1.0f;
    vertex.tangent[3] = 1.0f;
    vertex.uv[0] = point.x / description->width + 0.5f;
    vertex.uv[1] = point.y / description->height + 0.5f;
    return vertex;
}

static int valid_mesh_description(const ReaperUiSpatialRoundedRectDesc *description) {
    float short_edge;
    if (description == NULL) return 0;
    if (!finite_between(description->width, 0.01f, REAPER_UI_SPATIAL_FLOAT_MAX) ||
        !finite_between(description->height, 0.01f, REAPER_UI_SPATIAL_FLOAT_MAX) ||
        !finite_between(description->depth, 0.01f, REAPER_UI_SPATIAL_FLOAT_MAX) ||
        !finite_between(description->corner_radius, 0.01f, REAPER_UI_SPATIAL_FLOAT_MAX) ||
        !finite_between(description->bevel, 0.0f, REAPER_UI_SPATIAL_FLOAT_MAX) ||
        description->corner_segments == 0u ||
        description->corner_segments > REAPER_UI_SPATIAL_MAX_CORNER_SEGMENTS) return 0;
    short_edge = fminf(description->width, description->height);
    if (description->corner_radius > short_edge * 0.5f) return 0;
    if ((description->bevel > 0.0f && description->bevel >= description->corner_radius) ||
        description->bevel > description->depth * 0.5f ||
        description->bevel >= description->width * 0.5f ||
        description->bevel >= description->height * 0.5f) return 0;
    return 1;
}

ReaperUiSpatialResult reaper_ui_spatial_rounded_rect_mesh(
    const ReaperUiSpatialRoundedRectDesc *description,
    ReaperUiSpatialMesh *mesh) {
    size_t points_per_corner;
    size_t point_count;
    size_t segment_count;
    size_t side_ring_count;
    size_t side_vertex_count;
    size_t required_vertices;
    size_t required_indices;
    size_t cursor;
    size_t segment_index;
    size_t local_ring;
    size_t point_index;
    size_t cap_start;
    ReaperUiSpatialRing first_ring;
    ReaperUiSpatialRing last_ring;

    if (!valid_mesh_description(description) || mesh == NULL ||
        mesh->vertices == NULL || mesh->indices == NULL) {
        return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    }

    points_per_corner = (size_t)description->corner_segments + 1u;
    point_count = points_per_corner * 4u;
    if (description->bevel <= 0.0f) segment_count = 1u;
    else if (description->bevel * 2.0f >= description->depth) segment_count = 2u;
    else segment_count = 3u;

    side_ring_count = segment_count * 2u;
    side_vertex_count = side_ring_count * point_count;
    required_vertices = side_vertex_count + 2u * (point_count + 1u);
    required_indices = segment_count * point_count * 6u + point_count * 6u;
    if (required_vertices > REAPER_UI_SPATIAL_MAX_VERTICES ||
        required_indices > REAPER_UI_SPATIAL_MAX_INDICES) {
        return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    }
    if (mesh->vertex_capacity < required_vertices || mesh->index_capacity < required_indices) {
        return REAPER_UI_SPATIAL_BUFFER_TOO_SMALL;
    }

    for (segment_index = 0u; segment_index < segment_count; ++segment_index) {
        for (local_ring = 0u; local_ring < 2u; ++local_ring) {
            const ReaperUiSpatialRing ring = ring_at(
                description, segment_index, segment_count, local_ring);
            const size_t ring_offset = (segment_index * 2u + local_ring) * point_count;
            for (point_index = 0u; point_index < point_count; ++point_index) {
                mesh->vertices[ring_offset + point_index] = make_side_vertex(
                    description, &ring, point_index, points_per_corner, point_count);
            }
        }
    }

    first_ring = ring_at(description, 0u, segment_count, 0u);
    last_ring = ring_at(description, segment_count - 1u, segment_count, 1u);
    cap_start = side_vertex_count;
    for (point_index = 0u; point_index < point_count; ++point_index) {
        mesh->vertices[cap_start + point_index] = make_cap_vertex(
            description, &first_ring, point_index, points_per_corner, 0);
        mesh->vertices[cap_start + point_count + 1u + point_index] = make_cap_vertex(
            description, &last_ring, point_index, points_per_corner, 1);
    }
    memset(&mesh->vertices[cap_start + point_count], 0,
           sizeof mesh->vertices[cap_start + point_count]);
    mesh->vertices[cap_start + point_count].position.z = 0.0f;
    mesh->vertices[cap_start + point_count].normal.z = -1.0f;
    mesh->vertices[cap_start + point_count].tangent[0] = 1.0f;
    mesh->vertices[cap_start + point_count].tangent[3] = 1.0f;
    memset(&mesh->vertices[cap_start + 2u * point_count + 1u], 0,
           sizeof mesh->vertices[cap_start + 2u * point_count + 1u]);
    mesh->vertices[cap_start + 2u * point_count + 1u].position.z = description->depth;
    mesh->vertices[cap_start + 2u * point_count + 1u].normal.z = 1.0f;
    mesh->vertices[cap_start + 2u * point_count + 1u].tangent[0] = 1.0f;
    mesh->vertices[cap_start + 2u * point_count + 1u].tangent[3] = 1.0f;

    cursor = 0u;
    for (segment_index = 0u; segment_index < segment_count; ++segment_index) {
        const size_t lower_offset = segment_index * 2u * point_count;
        const size_t upper_offset = lower_offset + point_count;
        for (point_index = 0u; point_index < point_count; ++point_index) {
            const size_t next = (point_index + 1u) % point_count;
            const uint32_t lower_a = (uint32_t)(lower_offset + point_index);
            const uint32_t lower_b = (uint32_t)(lower_offset + next);
            const uint32_t upper_a = (uint32_t)(upper_offset + point_index);
            const uint32_t upper_b = (uint32_t)(upper_offset + next);
            mesh->indices[cursor++] = lower_a;
            mesh->indices[cursor++] = lower_b;
            mesh->indices[cursor++] = upper_b;
            mesh->indices[cursor++] = lower_a;
            mesh->indices[cursor++] = upper_b;
            mesh->indices[cursor++] = upper_a;
        }
    }

    {
        const uint32_t bottom_center = (uint32_t)(cap_start + point_count);
        const uint32_t top_start = (uint32_t)(cap_start + point_count + 1u);
        const uint32_t top_center = (uint32_t)(cap_start + 2u * point_count + 1u);
        for (point_index = 0u; point_index < point_count; ++point_index) {
            const uint32_t current = (uint32_t)(cap_start + point_index);
            const uint32_t next = (uint32_t)(cap_start + ((point_index + 1u) % point_count));
            const uint32_t top_current = top_start + (uint32_t)point_index;
            const uint32_t top_next = top_start + (uint32_t)((point_index + 1u) % point_count);
            mesh->indices[cursor++] = bottom_center;
            mesh->indices[cursor++] = next;
            mesh->indices[cursor++] = current;
            mesh->indices[cursor++] = top_center;
            mesh->indices[cursor++] = top_current;
            mesh->indices[cursor++] = top_next;
        }
    }

    mesh->vertex_count = required_vertices;
    mesh->index_count = required_indices;
    return REAPER_UI_SPATIAL_OK;
}

ReaperUiSpatialResult reaper_ui_spatial_material_validate(
    const ReaperUiSpatialMaterial *material) {
    size_t channel;
    if (material == NULL) return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    for (channel = 0u; channel < 3u; ++channel) {
        if (!finite_between(material->albedo[channel], 0.0f, 1.0f) ||
            !finite_between(material->emissive[channel], 0.0f, 16.0f)) {
            return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
        }
    }
    if (!finite_between(material->metallic, 0.0f, 1.0f) ||
        !finite_between(material->roughness, 0.04f, 1.0f) ||
        !finite_between(material->ambient_occlusion, 0.0f, 1.0f)) {
        return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    }
    return REAPER_UI_SPATIAL_OK;
}

ReaperUiSpatialResult reaper_ui_spatial_light_validate(
    const ReaperUiSpatialDirectionalLight *light) {
    size_t channel;
    float direction_length_squared = 0.0f;
    if (light == NULL || !finite_between(light->intensity, 0.0f, 32.0f) ||
        light->shadow_mode < REAPER_UI_SPATIAL_SHADOW_NONE ||
        light->shadow_mode > REAPER_UI_SPATIAL_SHADOW_RAY_TRACED) {
        return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    }
    for (channel = 0u; channel < 3u; ++channel) {
        if (!finite_between(light->direction[channel], -1.0f, 1.0f) ||
            !finite_between(light->color[channel], 0.0f, 16.0f)) {
            return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
        }
        direction_length_squared += light->direction[channel] * light->direction[channel];
    }
    if (direction_length_squared < 0.0001f) return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    return REAPER_UI_SPATIAL_OK;
}

ReaperUiSpatialResult reaper_ui_spatial_environment_validate(
    const ReaperUiSpatialEnvironment *environment) {
    if (environment == NULL ||
        !finite_between(environment->ambient_intensity, 0.0f, 4.0f) ||
        !finite_between(environment->exposure, 0.0f, 8.0f)) {
        return REAPER_UI_SPATIAL_INVALID_ARGUMENT;
    }
    return REAPER_UI_SPATIAL_OK;
}

static int valid_flag(int value) {
    return value == 0 || value == 1;
}

ReaperUiSpatialResult reaper_ui_spatial_plan(
    const ReaperUiSpatialCapabilities *capabilities,
    ReaperUiSpatialPlan *plan) {
    ReaperUiSpatialPlan resolved;
    if (capabilities == NULL || plan == NULL ||
        !valid_flag(capabilities->vulkan_13) ||
        !valid_flag(capabilities->descriptor_indexing) ||
        !valid_flag(capabilities->image_based_lighting) ||
        !valid_flag(capabilities->ray_tracing_pipeline) ||
        !valid_flag(capabilities->variance_shadow_maps) ||
        !valid_flag(capabilities->percentage_closer_filtering) ||
        !valid_flag(capabilities->sdf_text) ||
        !valid_flag(capabilities->msdf_text) ||
        !valid_flag(capabilities->compute_animation) ||
        !valid_flag(capabilities->hdr_composite)) {
        return REAPER_UI_SPATIAL_CAPABILITY_INVALID;
    }

    memset(&resolved, 0, sizeof resolved);
    if (capabilities->vulkan_13 && capabilities->descriptor_indexing &&
        capabilities->image_based_lighting) {
        resolved.render_mode = REAPER_UI_SPATIAL_RENDER_VULKAN_PBR;
    } else {
        resolved.render_mode = REAPER_UI_SPATIAL_RENDER_NATIVE_FALLBACK;
        if (!capabilities->vulkan_13) resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_VULKAN;
        if (!capabilities->descriptor_indexing) resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_BINDLESS;
        if (!capabilities->image_based_lighting) resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_IBL;
    }

    if (capabilities->vulkan_13 && capabilities->ray_tracing_pipeline) {
        resolved.shadow_mode = REAPER_UI_SPATIAL_SHADOW_RAY_TRACED;
    } else if (capabilities->vulkan_13 && capabilities->variance_shadow_maps) {
        resolved.shadow_mode = REAPER_UI_SPATIAL_SHADOW_VSM;
    } else if (capabilities->vulkan_13 && capabilities->percentage_closer_filtering) {
        resolved.shadow_mode = REAPER_UI_SPATIAL_SHADOW_PCF;
    } else {
        resolved.shadow_mode = REAPER_UI_SPATIAL_SHADOW_NONE;
        resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_SHADOWS;
    }

    if (capabilities->msdf_text) resolved.text_mode = REAPER_UI_SPATIAL_TEXT_MSDF;
    else if (capabilities->sdf_text) resolved.text_mode = REAPER_UI_SPATIAL_TEXT_SDF;
    else {
        resolved.text_mode = REAPER_UI_SPATIAL_TEXT_NATIVE;
        resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_SDF;
    }

    resolved.compute_animation = capabilities->vulkan_13 && capabilities->compute_animation;
    if (!resolved.compute_animation) resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_CPU_ANIMATION;
    resolved.hdr_composite = capabilities->vulkan_13 && capabilities->hdr_composite;
    if (!resolved.hdr_composite) resolved.degraded_features |= REAPER_UI_SPATIAL_DEGRADED_NO_HDR;
    *plan = resolved;
    return REAPER_UI_SPATIAL_OK;
}

const char *reaper_ui_spatial_result_name(ReaperUiSpatialResult result) {
    switch (result) {
        case REAPER_UI_SPATIAL_OK: return "ok";
        case REAPER_UI_SPATIAL_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_SPATIAL_BUFFER_TOO_SMALL: return "buffer-too-small";
        case REAPER_UI_SPATIAL_CAPABILITY_INVALID: return "capability-invalid";
        default: return "unknown";
    }
}
