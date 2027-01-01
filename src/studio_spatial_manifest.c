#include "reaper/studio_spatial_renderer.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define MANIFEST_MAX_LINE_BYTES 512u
#define MANIFEST_FIELD_COUNT 26u
#define MANIFEST_ALL_FIELDS ((1u << MANIFEST_FIELD_COUNT) - 1u)

typedef enum {
    FIELD_SCHEMA_VERSION = 0,
    FIELD_CAMERA_SKEW,
    FIELD_CAMERA_LIFT,
    FIELD_PARALLAX_PIXELS,
    FIELD_PULSE_RATE,
    FIELD_BLOOM_STRENGTH,
    FIELD_HOVER_LIFT,
    FIELD_HOVER_EMISSION,
    FIELD_HOVER_SPRING_MASS,
    FIELD_HOVER_SPRING_STIFFNESS,
    FIELD_HOVER_SPRING_DAMPING,
    FIELD_HOVER_SHADOW,
    FIELD_IDLE_SHADOW,
    FIELD_KEY_DIRECTION,
    FIELD_KEY_COLOR,
    FIELD_KEY_INTENSITY,
    FIELD_FILL_DIRECTION,
    FIELD_FILL_COLOR,
    FIELD_FILL_INTENSITY,
    FIELD_RIM_COLOR,
    FIELD_RIM_INTENSITY,
    FIELD_MATERIAL_OBSIDIAN,
    FIELD_MATERIAL_GRAPHITE,
    FIELD_MATERIAL_GLASS,
    FIELD_MATERIAL_GOLD,
    FIELD_MATERIAL_IVORY
} ManifestField;

typedef struct {
    const char *name;
    ManifestField field;
    size_t value_count;
} ManifestFieldDescriptor;

static const ManifestFieldDescriptor fields[MANIFEST_FIELD_COUNT] = {
    {"SCHEMA_VERSION", FIELD_SCHEMA_VERSION, 1u},
    {"CAMERA_SKEW", FIELD_CAMERA_SKEW, 1u},
    {"CAMERA_LIFT", FIELD_CAMERA_LIFT, 1u},
    {"PARALLAX_PIXELS", FIELD_PARALLAX_PIXELS, 1u},
    {"PULSE_RATE", FIELD_PULSE_RATE, 1u},
    {"BLOOM_STRENGTH", FIELD_BLOOM_STRENGTH, 1u},
    {"HOVER_LIFT", FIELD_HOVER_LIFT, 1u},
    {"HOVER_EMISSION", FIELD_HOVER_EMISSION, 1u},
    {"HOVER_SPRING_MASS", FIELD_HOVER_SPRING_MASS, 1u},
    {"HOVER_SPRING_STIFFNESS", FIELD_HOVER_SPRING_STIFFNESS, 1u},
    {"HOVER_SPRING_DAMPING", FIELD_HOVER_SPRING_DAMPING, 1u},
    {"HOVER_SHADOW", FIELD_HOVER_SHADOW, 1u},
    {"IDLE_SHADOW", FIELD_IDLE_SHADOW, 1u},
    {"KEY_DIRECTION", FIELD_KEY_DIRECTION, 3u},
    {"KEY_COLOR", FIELD_KEY_COLOR, 3u},
    {"KEY_INTENSITY", FIELD_KEY_INTENSITY, 1u},
    {"FILL_DIRECTION", FIELD_FILL_DIRECTION, 3u},
    {"FILL_COLOR", FIELD_FILL_COLOR, 3u},
    {"FILL_INTENSITY", FIELD_FILL_INTENSITY, 1u},
    {"RIM_COLOR", FIELD_RIM_COLOR, 3u},
    {"RIM_INTENSITY", FIELD_RIM_INTENSITY, 1u},
    {"MATERIAL_OBSIDIAN", FIELD_MATERIAL_OBSIDIAN, 9u},
    {"MATERIAL_GRAPHITE", FIELD_MATERIAL_GRAPHITE, 9u},
    {"MATERIAL_GLASS", FIELD_MATERIAL_GLASS, 9u},
    {"MATERIAL_GOLD", FIELD_MATERIAL_GOLD, 9u},
    {"MATERIAL_IVORY", FIELD_MATERIAL_IVORY, 9u}
};

static int in_range(float value, float minimum, float maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int parse_values(char *text, float values[9], size_t expected_count) {
    char *cursor = text;
    char *end_pointer;
    size_t count = 0u;
    int is_list = 0;
    while (isspace((unsigned char)*cursor)) ++cursor;
    if (*cursor == '[') {
        is_list = 1;
        ++cursor;
    }
    for (;;) {
        double parsed;
        while (isspace((unsigned char)*cursor)) ++cursor;
        if (count >= expected_count || count >= 9u) return 0;
        errno = 0;
        parsed = strtod(cursor, &end_pointer);
        if (end_pointer == cursor || errno == ERANGE || !isfinite(parsed) ||
            parsed < -1000000.0 || parsed > 1000000.0) return 0;
        values[count++] = (float)parsed;
        cursor = end_pointer;
        while (isspace((unsigned char)*cursor)) ++cursor;
        if (is_list) {
            if (*cursor == ',') {
                ++cursor;
                continue;
            }
            if (*cursor != ']') return 0;
            ++cursor;
            break;
        }
        break;
    }
    while (isspace((unsigned char)*cursor)) ++cursor;
    return count == expected_count && *cursor == '\0';
}

static void assign_material(ReaperUiSpatialMaterial *material, const float values[9]) {
    material->albedo[0] = values[0];
    material->albedo[1] = values[1];
    material->albedo[2] = values[2];
    material->metallic = values[3];
    material->roughness = values[4];
    material->ambient_occlusion = values[5];
    material->emissive[0] = values[6];
    material->emissive[1] = values[7];
    material->emissive[2] = values[8];
    material->normal_texture_id = 0u;
    material->ao_texture_id = 0u;
}

static void assign_field(ReaperStudioSpatialManifest *manifest,
                         ManifestField field, const float values[9]) {
    switch (field) {
        case FIELD_SCHEMA_VERSION:
            manifest->schema_version = (uint32_t)values[0];
            break;
        case FIELD_CAMERA_SKEW: manifest->camera_skew = values[0]; break;
        case FIELD_CAMERA_LIFT: manifest->camera_lift = values[0]; break;
        case FIELD_PARALLAX_PIXELS: manifest->parallax_pixels = values[0]; break;
        case FIELD_PULSE_RATE: manifest->pulse_rate = values[0]; break;
        case FIELD_BLOOM_STRENGTH: manifest->bloom_strength = values[0]; break;
        case FIELD_HOVER_LIFT: manifest->hover_lift = values[0]; break;
        case FIELD_HOVER_EMISSION: manifest->hover_emission = values[0]; break;
        case FIELD_HOVER_SPRING_MASS: manifest->hover_spring_mass = values[0]; break;
        case FIELD_HOVER_SPRING_STIFFNESS: manifest->hover_spring_stiffness = values[0]; break;
        case FIELD_HOVER_SPRING_DAMPING: manifest->hover_spring_damping = values[0]; break;
        case FIELD_HOVER_SHADOW: manifest->hover_shadow = values[0]; break;
        case FIELD_IDLE_SHADOW: manifest->idle_shadow = values[0]; break;
        case FIELD_KEY_DIRECTION:
            memcpy(manifest->key_direction, values, 3u * sizeof(float));
            break;
        case FIELD_KEY_COLOR:
            memcpy(manifest->key_color, values, 3u * sizeof(float));
            break;
        case FIELD_KEY_INTENSITY: manifest->key_intensity = values[0]; break;
        case FIELD_FILL_DIRECTION:
            memcpy(manifest->fill_direction, values, 3u * sizeof(float));
            break;
        case FIELD_FILL_COLOR:
            memcpy(manifest->fill_color, values, 3u * sizeof(float));
            break;
        case FIELD_FILL_INTENSITY: manifest->fill_intensity = values[0]; break;
        case FIELD_RIM_COLOR:
            memcpy(manifest->rim_color, values, 3u * sizeof(float));
            break;
        case FIELD_RIM_INTENSITY: manifest->rim_intensity = values[0]; break;
        case FIELD_MATERIAL_OBSIDIAN:
            assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_OBSIDIAN], values);
            break;
        case FIELD_MATERIAL_GRAPHITE:
            assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GRAPHITE], values);
            break;
        case FIELD_MATERIAL_GLASS:
            assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GLASS], values);
            break;
        case FIELD_MATERIAL_GOLD:
            assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GOLD], values);
            break;
        case FIELD_MATERIAL_IVORY:
            assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_IVORY], values);
            break;
        default:
            break;
    }
}

static const ManifestFieldDescriptor *find_field(const char *name, size_t length) {
    size_t index;
    for (index = 0u; index < MANIFEST_FIELD_COUNT; ++index) {
        if (strlen(fields[index].name) == length &&
            memcmp(fields[index].name, name, length) == 0) return &fields[index];
    }
    return NULL;
}

void reaper_studio_spatial_manifest_default(ReaperStudioSpatialManifest *manifest) {
    static const float obsidian[9] = {
        0.010f, 0.013f, 0.016f, 0.42f, 0.31f, 0.98f, 0.004f, 0.0025f, 0.0002f
    };
    static const float graphite[9] = {
        0.024f, 0.029f, 0.034f, 0.34f, 0.28f, 0.94f, 0.009f, 0.006f, 0.0005f
    };
    static const float glass[9] = {
        0.040f, 0.046f, 0.050f, 0.22f, 0.19f, 0.90f, 0.012f, 0.009f, 0.001f
    };
    static const float gold[9] = {
        0.68f, 0.48f, 0.075f, 0.88f, 0.20f, 0.96f, 0.11f, 0.054f, 0.002f
    };
    static const float ivory[9] = {
        0.58f, 0.59f, 0.57f, 0.30f, 0.27f, 0.93f, 0.014f, 0.012f, 0.008f
    };
    if (manifest == NULL) return;
    memset(manifest, 0, sizeof *manifest);
    manifest->schema_version = 1u;
    manifest->camera_skew = 0.22f;
    manifest->camera_lift = 0.34f;
    manifest->parallax_pixels = 2.7f;
    manifest->pulse_rate = 0.65f;
    manifest->bloom_strength = 0.42f;
    manifest->hover_lift = 1.8f;
    manifest->hover_emission = 0.12f;
    manifest->hover_spring_mass = 1.0f;
    manifest->hover_spring_stiffness = 260.0f;
    manifest->hover_spring_damping = 28.0f;
    manifest->hover_shadow = 1.0f;
    manifest->idle_shadow = 0.48f;
    manifest->key_direction[0] = -0.31f;
    manifest->key_direction[1] = -0.43f;
    manifest->key_direction[2] = 0.85f;
    manifest->key_color[0] = 1.0f;
    manifest->key_color[1] = 0.83f;
    manifest->key_color[2] = 0.48f;
    manifest->key_intensity = 1.65f;
    manifest->fill_direction[0] = 0.51f;
    manifest->fill_direction[1] = 0.24f;
    manifest->fill_direction[2] = 0.82f;
    manifest->fill_color[0] = 0.72f;
    manifest->fill_color[1] = 0.78f;
    manifest->fill_color[2] = 0.84f;
    manifest->fill_intensity = 0.42f;
    manifest->rim_color[0] = 1.0f;
    manifest->rim_color[1] = 0.72f;
    manifest->rim_color[2] = 0.20f;
    manifest->rim_intensity = 0.26f;
    assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_OBSIDIAN], obsidian);
    assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GRAPHITE], graphite);
    assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GLASS], glass);
    assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GOLD], gold);
    assign_material(&manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_IVORY], ivory);
}

int reaper_studio_spatial_manifest_validate(const ReaperStudioSpatialManifest *manifest) {
    float key_length, fill_length;
    size_t index;
    if (manifest == NULL || manifest->schema_version != 1u ||
        !in_range(manifest->camera_skew, 0.0f, 0.5f) ||
        !in_range(manifest->camera_lift, 0.0f, 0.6f) ||
        !in_range(manifest->parallax_pixels, 0.0f, 8.0f) ||
        !in_range(manifest->pulse_rate, 0.0f, 2.0f) ||
        !in_range(manifest->bloom_strength, 0.0f, 2.0f) ||
        !in_range(manifest->hover_lift, 0.0f, 5.0f) ||
        !in_range(manifest->hover_emission, 0.0f, 2.0f) ||
        !in_range(manifest->hover_spring_mass, 0.05f, 100.0f) ||
        !in_range(manifest->hover_spring_stiffness, 0.0f, 10000.0f) ||
        !in_range(manifest->hover_spring_damping, 0.0f, 1000.0f) ||
        !in_range(manifest->hover_shadow, 0.0f, 2.0f) ||
        !in_range(manifest->idle_shadow, 0.0f, 2.0f) ||
        !in_range(manifest->key_intensity, 0.0f, 8.0f) ||
        !in_range(manifest->fill_intensity, 0.0f, 4.0f) ||
        !in_range(manifest->rim_intensity, 0.0f, 4.0f)) return 0;

    key_length = 0.0f;
    fill_length = 0.0f;
    for (index = 0u; index < 3u; ++index) {
        if (!in_range(manifest->key_direction[index], -1.0f, 1.0f) ||
            !in_range(manifest->fill_direction[index], -1.0f, 1.0f) ||
            !in_range(manifest->key_color[index], 0.0f, 4.0f) ||
            !in_range(manifest->fill_color[index], 0.0f, 4.0f) ||
            !in_range(manifest->rim_color[index], 0.0f, 4.0f)) return 0;
        key_length += manifest->key_direction[index] * manifest->key_direction[index];
        fill_length += manifest->fill_direction[index] * manifest->fill_direction[index];
    }
    if (key_length < 0.0001f || fill_length < 0.0001f) return 0;
    for (index = 0u; index < REAPER_STUDIO_SPATIAL_MATERIAL_COUNT; ++index) {
        if (reaper_ui_spatial_material_validate(&manifest->materials[index]) !=
            REAPER_UI_SPATIAL_OK) return 0;
    }
    return 1;
}

int reaper_studio_spatial_manifest_parse(const char *source, size_t source_length,
                                          ReaperStudioSpatialManifest *out_manifest) {
    ReaperStudioSpatialManifest candidate;
    uint32_t seen = 0u;
    size_t offset = 0u;
    if (source == NULL || out_manifest == NULL || source_length == 0u ||
        source_length > 65536u) return 0;
    reaper_studio_spatial_manifest_default(&candidate);

    while (offset < source_length) {
        char line[MANIFEST_MAX_LINE_BYTES];
        size_t line_length = 0u;
        char *cursor;
        char *name;
        char *name_end;
        char *assign;
        const ManifestFieldDescriptor *descriptor;
        float values[9] = {0};

        while (offset < source_length && source[offset] != '\n') {
            if (line_length + 1u >= sizeof line) return 0;
            line[line_length++] = source[offset++];
        }
        if (offset < source_length && source[offset] == '\n') ++offset;
        line[line_length] = '\0';
        cursor = line;
        while (isspace((unsigned char)*cursor)) ++cursor;
        if (*cursor == '\0' || *cursor == '#') continue;
        if (strncmp(cursor, "export make ", 12u) != 0) return 0;
        name = cursor + 12u;
        name_end = name;
        while ((*name_end >= 'A' && *name_end <= 'Z') ||
               (*name_end >= '0' && *name_end <= '9') || *name_end == '_') ++name_end;
        if (name_end == name) return 0;
        cursor = name_end;
        while (isspace((unsigned char)*cursor)) ++cursor;
        if (cursor[0] != ':' || cursor[1] != '=') return 0;
        assign = cursor + 2u;
        descriptor = find_field(name, (size_t)(name_end - name));
        if (descriptor == NULL) return 0;
        if (parse_values(assign, values, descriptor->value_count) == 0) return 0;
        if ((seen & (1u << descriptor->field)) != 0u) return 0;
        if (descriptor->field == FIELD_SCHEMA_VERSION) {
            if (values[0] < 1.0f || values[0] > 1.0f) return 0;
        }
        assign_field(&candidate, descriptor->field, values);
        seen |= 1u << descriptor->field;
    }

    if (seen != MANIFEST_ALL_FIELDS ||
        !reaper_studio_spatial_manifest_validate(&candidate)) return 0;
    *out_manifest = candidate;
    return 1;
}
