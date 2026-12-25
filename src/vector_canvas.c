#include "reaper/vector_canvas.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char id[REAPER_VECTOR_CANVAS_ID_BYTES];
    ReaperVectorGradientKind kind;
    double x1;
    double y1;
    double x2;
    double y2;
    size_t stop_count;
    ReaperVectorGradientStop stops[REAPER_VECTOR_CANVAS_MAX_STOPS];
} ReaperVectorGradient;

typedef struct {
    char id[REAPER_VECTOR_CANVAS_ID_BYTES];
    int32_t z_order;
    uint64_t insertion_order;
    size_t command_start;
    size_t command_count;
    double transform[6];
    int fill_enabled;
    ReaperVectorColor fill;
    char fill_gradient_id[REAPER_VECTOR_CANVAS_ID_BYTES];
    int stroke_enabled;
    ReaperVectorColor stroke;
    double stroke_width;
    double opacity;
} ReaperVectorPath;

struct ReaperVectorScene {
    double width;
    double height;
    size_t path_count;
    size_t path_capacity;
    size_t command_count;
    size_t command_capacity;
    size_t gradient_count;
    size_t gradient_capacity;
    uint64_t next_insertion_order;
    ReaperVectorPath *paths;
    ReaperVectorPathCommand *commands;
    ReaperVectorGradient *gradients;
};

typedef struct {
    char *buffer;
    size_t capacity;
    size_t length;
    int failed;
} SvgWriter;

static int finite_between(double value, double minimum, double maximum)
{
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int valid_boolean(int value)
{
    return value == 0 || value == 1;
}

static int copy_identifier(char *destination, const char *source)
{
    size_t length;
    size_t index;

    if (destination == NULL || source == NULL) return 0;
    length = strlen(source);
    if (length == 0U || length >= REAPER_VECTOR_CANVAS_ID_BYTES) return 0;
    if (!((source[0] >= 'A' && source[0] <= 'Z') ||
          (source[0] >= 'a' && source[0] <= 'z') || source[0] == '_')) {
        return 0;
    }

    for (index = 0U; index < length; ++index) {
        unsigned char value = (unsigned char)source[index];
        if (!((value >= 'A' && value <= 'Z') ||
              (value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') ||
              value == '_' || value == '-')) {
            return 0;
        }
    }

    memcpy(destination, source, length + 1U);
    return 1;
}

static size_t find_gradient(const ReaperVectorScene *scene, const char *id)
{
    size_t index;
    if (scene == NULL || id == NULL || id[0] == '\0') return SIZE_MAX;
    for (index = 0U; index < scene->gradient_count; ++index) {
        if (strcmp(scene->gradients[index].id, id) == 0) return index;
    }
    return SIZE_MAX;
}

static int path_id_exists(const ReaperVectorScene *scene, const char *id)
{
    size_t index;
    for (index = 0U; index < scene->path_count; ++index) {
        if (strcmp(scene->paths[index].id, id) == 0) return 1;
    }
    return 0;
}

static int valid_path_commands(
    const ReaperVectorPathCommand *commands,
    size_t command_count
)
{
    size_t index;
    size_t drawable_count = 0U;
    int has_current_point = 0;

    if (commands == NULL || command_count < 2U ||
        command_count > REAPER_VECTOR_CANVAS_MAX_COMMANDS) {
        return 0;
    }

    for (index = 0U; index < command_count; ++index) {
        const ReaperVectorPathCommand *command = &commands[index];
        switch (command->verb) {
        case REAPER_VECTOR_MOVE_TO:
            if (!finite_between(command->x, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
                return 0;
            }
            has_current_point = 1;
            break;
        case REAPER_VECTOR_LINE_TO:
            if (!has_current_point ||
                !finite_between(command->x, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
                return 0;
            }
            ++drawable_count;
            break;
        case REAPER_VECTOR_QUAD_TO:
            if (!has_current_point ||
                !finite_between(command->x1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->x, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
                return 0;
            }
            ++drawable_count;
            break;
        case REAPER_VECTOR_CUBIC_TO:
            if (!has_current_point ||
                !finite_between(command->x1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->x2, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y2, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->x, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
                !finite_between(command->y, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
                return 0;
            }
            ++drawable_count;
            break;
        case REAPER_VECTOR_CLOSE:
            if (!has_current_point) return 0;
            has_current_point = 0;
            break;
        default:
            return 0;
        }
    }
    return drawable_count > 0U;
}

static int writer_append(SvgWriter *writer, const char *value, size_t length)
{
    if (writer == NULL || value == NULL || writer->failed) return 0;
    if (length > SIZE_MAX - writer->length) {
        writer->failed = 1;
        return 0;
    }
    if (writer->buffer != NULL) {
        if (writer->length > writer->capacity ||
            length > writer->capacity - writer->length) {
            writer->failed = 1;
            return 0;
        }
        memcpy(writer->buffer + writer->length, value, length);
    }
    writer->length += length;
    return 1;
}

static int writer_text(SvgWriter *writer, const char *value)
{
    return writer_append(writer, value, strlen(value));
}

static int writer_format(SvgWriter *writer, const char *format, ...)
{
    char temporary[192];
    va_list arguments;
    int written;

    va_start(arguments, format);
    written = vsnprintf(temporary, sizeof temporary, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= sizeof temporary) {
        if (writer != NULL) writer->failed = 1;
        return 0;
    }
    return writer_append(writer, temporary, (size_t)written);
}

/* Fixed decimal formatting keeps SVG numeric output independent of process locale. */
static int writer_number(SvgWriter *writer, double value)
{
    int negative;
    int64_t scaled;
    unsigned long long whole;
    unsigned long long fraction;

    if (!finite_between(value, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                        REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
        if (writer != NULL) writer->failed = 1;
        return 0;
    }
    negative = value < 0.0;
    scaled = (int64_t)(fabs(value) * 1000.0 + 0.5);
    whole = (unsigned long long)(scaled / 1000);
    fraction = (unsigned long long)(scaled % 1000);
    if (negative && !writer_text(writer, "-")) return 0;
    return writer_format(writer, "%llu.%03llu", whole, fraction);
}

static int writer_color(SvgWriter *writer, ReaperVectorColor color)
{
    return writer_format(writer, "#%02X%02X%02X",
                         (unsigned int)color.red,
                         (unsigned int)color.green,
                         (unsigned int)color.blue);
}

static int render_gradient(SvgWriter *writer, const ReaperVectorGradient *gradient)
{
    size_t index;

    if (gradient->kind == REAPER_VECTOR_GRADIENT_LINEAR) {
        if (!writer_text(writer, "<linearGradient id=\"gradient-") ||
            !writer_text(writer, gradient->id) ||
            !writer_text(writer, "\" x1=\"") ||
            !writer_number(writer, gradient->x1) ||
            !writer_text(writer, "\" y1=\"") ||
            !writer_number(writer, gradient->y1) ||
            !writer_text(writer, "\" x2=\"") ||
            !writer_number(writer, gradient->x2) ||
            !writer_text(writer, "\" y2=\"") ||
            !writer_number(writer, gradient->y2) ||
            !writer_text(writer, "\">")) return 0;
    } else {
        if (!writer_text(writer, "<radialGradient id=\"gradient-") ||
            !writer_text(writer, gradient->id) ||
            !writer_text(writer, "\" cx=\"") ||
            !writer_number(writer, gradient->x1) ||
            !writer_text(writer, "\" cy=\"") ||
            !writer_number(writer, gradient->y1) ||
            !writer_text(writer, "\" r=\"") ||
            !writer_number(writer, gradient->x2) ||
            !writer_text(writer, "\">")) return 0;
    }

    for (index = 0U; index < gradient->stop_count; ++index) {
        const ReaperVectorGradientStop *stop = &gradient->stops[index];
        if (!writer_text(writer, "<stop offset=\"") ||
            !writer_number(writer, stop->offset) ||
            !writer_text(writer, "\" stop-color=\"") ||
            !writer_color(writer, stop->color) ||
            !writer_text(writer, "\" stop-opacity=\"") ||
            !writer_number(writer, (double)stop->color.alpha / 255.0) ||
            !writer_text(writer, "\"/>")) return 0;
    }
    return writer_text(writer,
        gradient->kind == REAPER_VECTOR_GRADIENT_LINEAR
            ? "</linearGradient>" : "</radialGradient>");
}

static int render_path(SvgWriter *writer, const ReaperVectorScene *scene,
                       const ReaperVectorPath *path)
{
    size_t index;

    if (!writer_text(writer, "<g id=\"group-") ||
        !writer_text(writer, path->id) ||
        !writer_text(writer, "\" transform=\"matrix(")) return 0;
    for (index = 0U; index < 6U; ++index) {
        if (index != 0U && !writer_text(writer, " ")) return 0;
        if (!writer_number(writer, path->transform[index])) return 0;
    }
    if (!writer_text(writer, ")\" opacity=\"") ||
        !writer_number(writer, path->opacity) ||
        !writer_text(writer, "\"><path id=\"") ||
        !writer_text(writer, path->id) ||
        !writer_text(writer, "\" d=\"")) return 0;

    for (index = 0U; index < path->command_count; ++index) {
        const ReaperVectorPathCommand *command =
            &scene->commands[path->command_start + index];
        if (index != 0U && !writer_text(writer, " ")) return 0;
        switch (command->verb) {
        case REAPER_VECTOR_MOVE_TO:
            if (!writer_text(writer, "M ") ||
                !writer_number(writer, command->x) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y)) return 0;
            break;
        case REAPER_VECTOR_LINE_TO:
            if (!writer_text(writer, "L ") ||
                !writer_number(writer, command->x) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y)) return 0;
            break;
        case REAPER_VECTOR_QUAD_TO:
            if (!writer_text(writer, "Q ") ||
                !writer_number(writer, command->x1) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y1) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->x) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y)) return 0;
            break;
        case REAPER_VECTOR_CUBIC_TO:
            if (!writer_text(writer, "C ") ||
                !writer_number(writer, command->x1) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y1) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->x2) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y2) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->x) ||
                !writer_text(writer, " ") ||
                !writer_number(writer, command->y)) return 0;
            break;
        case REAPER_VECTOR_CLOSE:
            if (!writer_text(writer, "Z")) return 0;
            break;
        default:
            return 0;
        }
    }

    if (!writer_text(writer, "\"")) return 0;
    if (path->fill_enabled) {
        if (!writer_text(writer, " fill=\"")) return 0;
        if (path->fill_gradient_id[0] != '\0') {
            if (!writer_text(writer, "url(#gradient-") ||
                !writer_text(writer, path->fill_gradient_id) ||
                !writer_text(writer, ")")) return 0;
        } else if (!writer_color(writer, path->fill)) {
            return 0;
        }
        if (!writer_text(writer, "\" fill-opacity=\"") ||
            !writer_number(writer, (double)path->fill.alpha / 255.0) ||
            !writer_text(writer, "\"")) return 0;
    } else if (!writer_text(writer, " fill=\"none\"")) {
        return 0;
    }
    if (path->stroke_enabled) {
        if (!writer_text(writer, " stroke=\"") ||
            !writer_color(writer, path->stroke) ||
            !writer_text(writer, "\" stroke-opacity=\"") ||
            !writer_number(writer, (double)path->stroke.alpha / 255.0) ||
            !writer_text(writer, "\" stroke-width=\"") ||
            !writer_number(writer, path->stroke_width) ||
            !writer_text(writer, "\" stroke-linecap=\"round\" stroke-linejoin=\"round\"")) {
            return 0;
        }
    }
    return writer_text(writer, "/></g>");
}

static int render_document(SvgWriter *writer, const ReaperVectorScene *scene)
{
    size_t index;

    if (!writer_text(writer, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"") ||
        !writer_number(writer, scene->width) ||
        !writer_text(writer, "\" height=\"") ||
        !writer_number(writer, scene->height) ||
        !writer_text(writer, "\" viewBox=\"0 0 ") ||
        !writer_number(writer, scene->width) ||
        !writer_text(writer, " ") ||
        !writer_number(writer, scene->height) ||
        !writer_text(writer, "\">")) return 0;

    if (scene->gradient_count > 0U) {
        if (!writer_text(writer, "<defs>")) return 0;
        for (index = 0U; index < scene->gradient_count; ++index) {
            if (!render_gradient(writer, &scene->gradients[index])) return 0;
        }
        if (!writer_text(writer, "</defs>")) return 0;
    }
    for (index = 0U; index < scene->path_count; ++index) {
        if (!render_path(writer, scene, &scene->paths[index])) return 0;
    }
    return writer_text(writer, "</svg>");
}

ReaperVectorStatus reaper_vector_scene_create(
    double width,
    double height,
    size_t path_capacity,
    size_t command_capacity,
    size_t gradient_capacity,
    ReaperVectorScene **out_scene)
{
    ReaperVectorScene *scene;

    if (out_scene == NULL || !finite_between(width, 1.0, 32768.0) ||
        !finite_between(height, 1.0, 32768.0) ||
        path_capacity == 0U || path_capacity > REAPER_VECTOR_CANVAS_MAX_PATHS ||
        command_capacity == 0U ||
        command_capacity > REAPER_VECTOR_CANVAS_MAX_COMMANDS ||
        gradient_capacity > REAPER_VECTOR_CANVAS_MAX_GRADIENTS) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    *out_scene = NULL;
    scene = (ReaperVectorScene *)calloc(1U, sizeof *scene);
    if (scene == NULL) return REAPER_VECTOR_CAPACITY_EXCEEDED;

    scene->paths = (ReaperVectorPath *)calloc(path_capacity, sizeof *scene->paths);
    scene->commands = (ReaperVectorPathCommand *)calloc(command_capacity, sizeof *scene->commands);
    if (gradient_capacity > 0U) {
        scene->gradients = (ReaperVectorGradient *)calloc(
            gradient_capacity, sizeof *scene->gradients);
    }
    if (scene->paths == NULL || scene->commands == NULL ||
        (gradient_capacity > 0U && scene->gradients == NULL)) {
        reaper_vector_scene_destroy(scene);
        return REAPER_VECTOR_CAPACITY_EXCEEDED;
    }

    scene->width = width;
    scene->height = height;
    scene->path_capacity = path_capacity;
    scene->command_capacity = command_capacity;
    scene->gradient_capacity = gradient_capacity;
    *out_scene = scene;
    return REAPER_VECTOR_OK;
}

void reaper_vector_scene_destroy(ReaperVectorScene *scene)
{
    if (scene == NULL) return;
    free(scene->paths);
    free(scene->commands);
    free(scene->gradients);
    free(scene);
}

ReaperVectorStatus reaper_vector_scene_add_gradient(
    ReaperVectorScene *scene,
    const ReaperVectorGradientDesc *description)
{
    ReaperVectorGradient gradient;
    size_t index;

    if (scene == NULL || description == NULL ||
        !copy_identifier(gradient.id, description->id) ||
        (description->kind != REAPER_VECTOR_GRADIENT_LINEAR &&
         description->kind != REAPER_VECTOR_GRADIENT_RADIAL) ||
        !finite_between(description->x1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                        REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
        !finite_between(description->y1, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                        REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
        !finite_between(description->x2, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                        REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
        !finite_between(description->y2, -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                        REAPER_VECTOR_CANVAS_MAX_EXTENT) ||
        description->stops == NULL ||
        description->stop_count < 2U ||
        description->stop_count > REAPER_VECTOR_CANVAS_MAX_STOPS) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    if (scene->gradient_count >= scene->gradient_capacity) {
        return REAPER_VECTOR_CAPACITY_EXCEEDED;
    }
    if (find_gradient(scene, description->id) != SIZE_MAX) {
        return REAPER_VECTOR_DUPLICATE_ID;
    }
    if (description->kind == REAPER_VECTOR_GRADIENT_RADIAL &&
        description->x2 <= 0.0) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }

    memset(&gradient, 0, sizeof gradient);
    (void)copy_identifier(gradient.id, description->id);
    gradient.kind = description->kind;
    gradient.x1 = description->x1;
    gradient.y1 = description->y1;
    gradient.x2 = description->x2;
    gradient.y2 = description->y2;
    gradient.stop_count = description->stop_count;
    for (index = 0U; index < description->stop_count; ++index) {
        const ReaperVectorGradientStop *stop = &description->stops[index];
        if (!finite_between(stop->offset, 0.0, 1.0) ||
            (index > 0U && stop->offset <= description->stops[index - 1U].offset)) {
            return REAPER_VECTOR_INVALID_ARGUMENT;
        }
        gradient.stops[index] = *stop;
    }
    scene->gradients[scene->gradient_count] = gradient;
    ++scene->gradient_count;
    return REAPER_VECTOR_OK;
}

ReaperVectorStatus reaper_vector_scene_add_path(
    ReaperVectorScene *scene,
    const ReaperVectorPathDesc *description)
{
    ReaperVectorPath path;
    size_t index;
    size_t insertion;
    size_t remaining;

    if (scene == NULL || description == NULL ||
        !copy_identifier(path.id, description->id) ||
        !valid_boolean(description->fill_enabled) ||
        !valid_boolean(description->stroke_enabled) ||
        (!description->fill_enabled && !description->stroke_enabled) ||
        !valid_path_commands(description->commands, description->command_count) ||
        !finite_between(description->stroke_width, 0.0, 256.0) ||
        !finite_between(description->opacity, 0.0, 1.0)) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    if (scene->path_count >= scene->path_capacity ||
        description->command_count > scene->command_capacity - scene->command_count) {
        return REAPER_VECTOR_CAPACITY_EXCEEDED;
    }
    if (path_id_exists(scene, description->id)) {
        return REAPER_VECTOR_DUPLICATE_ID;
    }
    if (description->fill_gradient_id != NULL &&
        description->fill_gradient_id[0] != '\0') {
        char gradient_id[REAPER_VECTOR_CANVAS_ID_BYTES];
        if (!description->fill_enabled ||
            !copy_identifier(gradient_id, description->fill_gradient_id) ||
            find_gradient(scene, gradient_id) == SIZE_MAX) {
            return REAPER_VECTOR_NOT_FOUND;
        }
        memcpy(path.fill_gradient_id, gradient_id, sizeof gradient_id);
    } else {
        path.fill_gradient_id[0] = '\0';
    }

    memset(&path, 0, sizeof path);
    (void)copy_identifier(path.id, description->id);
    if (description->fill_gradient_id != NULL &&
        description->fill_gradient_id[0] != '\0') {
        (void)copy_identifier(path.fill_gradient_id, description->fill_gradient_id);
    }
    path.z_order = description->z_order;
    path.insertion_order = scene->next_insertion_order++;
    path.command_start = scene->command_count;
    path.command_count = description->command_count;
    path.fill_enabled = description->fill_enabled;
    path.fill = description->fill;
    path.stroke_enabled = description->stroke_enabled;
    path.stroke = description->stroke;
    path.stroke_width = description->stroke_width;
    path.opacity = description->opacity;

    if (description->transform == NULL) {
        path.transform[0] = 1.0;
        path.transform[3] = 1.0;
    } else {
        for (index = 0U; index < 6U; ++index) {
            if (!finite_between(description->transform[index],
                                -REAPER_VECTOR_CANVAS_MAX_EXTENT,
                                REAPER_VECTOR_CANVAS_MAX_EXTENT)) {
                return REAPER_VECTOR_INVALID_ARGUMENT;
            }
            path.transform[index] = description->transform[index];
        }
    }

    memcpy(scene->commands + scene->command_count, description->commands,
           description->command_count * sizeof *description->commands);
    scene->command_count += description->command_count;

    insertion = scene->path_count;
    while (insertion > 0U) {
        const ReaperVectorPath *previous = &scene->paths[insertion - 1U];
        if (previous->z_order < path.z_order ||
            (previous->z_order == path.z_order &&
             previous->insertion_order < path.insertion_order)) {
            break;
        }
        --insertion;
    }
    remaining = scene->path_count - insertion;
    if (remaining > 0U) {
        memmove(scene->paths + insertion + 1U, scene->paths + insertion,
                remaining * sizeof *scene->paths);
    }
    scene->paths[insertion] = path;
    ++scene->path_count;
    return REAPER_VECTOR_OK;
}

ReaperVectorStatus reaper_vector_scene_render_svg(
    const ReaperVectorScene *scene,
    char *buffer,
    size_t buffer_capacity,
    size_t *out_bytes)
{
    SvgWriter measurement = { NULL, 0U, 0U, 0 };
    SvgWriter output;
    size_t required;

    if (scene == NULL || out_bytes == NULL ||
        (buffer == NULL && buffer_capacity != 0U)) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    *out_bytes = 0U;
    if (!render_document(&measurement, scene) || measurement.failed) {
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    required = measurement.length;
    *out_bytes = required;
    if (buffer == NULL || required == SIZE_MAX || buffer_capacity < required + 1U) {
        return REAPER_VECTOR_BUFFER_TOO_SMALL;
    }

    output.buffer = buffer;
    output.capacity = buffer_capacity - 1U;
    output.length = 0U;
    output.failed = 0;
    if (!render_document(&output, scene) || output.failed || output.length != required) {
        buffer[0] = '\0';
        return REAPER_VECTOR_INVALID_ARGUMENT;
    }
    buffer[output.length] = '\0';
    return REAPER_VECTOR_OK;
}

size_t reaper_vector_scene_path_count(const ReaperVectorScene *scene)
{
    return scene == NULL ? 0U : scene->path_count;
}

size_t reaper_vector_scene_command_count(const ReaperVectorScene *scene)
{
    return scene == NULL ? 0U : scene->command_count;
}

size_t reaper_vector_scene_gradient_count(const ReaperVectorScene *scene)
{
    return scene == NULL ? 0U : scene->gradient_count;
}

const char *reaper_vector_status_name(ReaperVectorStatus status)
{
    switch (status) {
    case REAPER_VECTOR_OK: return "ok";
    case REAPER_VECTOR_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_VECTOR_CAPACITY_EXCEEDED: return "capacity_exceeded";
    case REAPER_VECTOR_DUPLICATE_ID: return "duplicate_id";
    case REAPER_VECTOR_NOT_FOUND: return "not_found";
    case REAPER_VECTOR_INVALID_PATH: return "invalid_path";
    case REAPER_VECTOR_BUFFER_TOO_SMALL: return "buffer_too_small";
    default: return "unknown";
    }
}
