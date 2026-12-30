#include "reaper/ui_text_harfbuzz.h"

#include <limits.h>
#include <math.h>
#include <string.h>

#ifdef REAPER_UI_HAS_HARFBUZZ
#include <hb.h>
#include <hb-ot.h>
#endif

static int valid_utf8(const char *text, size_t length) {
    size_t offset = 0u;
    if (text == NULL || length == 0u || length > REAPER_UI_TEXT_MAX_UTF8_BYTES ||
        length > (size_t)INT_MAX) return 0;
    while (offset < length) {
        unsigned char first = (unsigned char)text[offset];
        uint32_t codepoint;
        size_t count, index;
        if (first <= 0x7fu) { codepoint = first; count = 1u; }
        else if (first >= 0xc2u && first <= 0xdfu) { codepoint = first & 0x1fu; count = 2u; }
        else if (first >= 0xe0u && first <= 0xefu) { codepoint = first & 0x0fu; count = 3u; }
        else if (first >= 0xf0u && first <= 0xf4u) { codepoint = first & 0x07u; count = 4u; }
        else return 0;
        if (count > length - offset) return 0;
        for (index = 1u; index < count; ++index) {
            unsigned char next = (unsigned char)text[offset + index];
            if ((next & 0xc0u) != 0x80u) return 0;
            codepoint = (codepoint << 6u) | (uint32_t)(next & 0x3fu);
        }
        if ((count == 2u && codepoint < 0x80u) ||
            (count == 3u && codepoint < 0x800u) ||
            (count == 4u && codepoint < 0x10000u) ||
            (codepoint >= 0xd800u && codepoint <= 0xdfffu) ||
            codepoint > 0x10ffffu) return 0;
        offset += count;
    }
    return 1;
}

static int options_valid(const ReaperUiTextShapeOptions *options) {
    return options != NULL &&
        options->direction >= REAPER_UI_TEXT_DIRECTION_LTR &&
        options->direction <= REAPER_UI_TEXT_DIRECTION_BTT &&
        isfinite(options->font_size) && options->font_size >= 1.0 &&
        options->font_size <= 512.0 &&
        options->script[0] != '\0' && options->language[0] != '\0' &&
        memchr(options->script, '\0', sizeof options->script) != NULL &&
        memchr(options->language, '\0', sizeof options->language) != NULL;
}

int reaper_ui_harfbuzz_available(void) {
#ifdef REAPER_UI_HAS_HARFBUZZ
    return 1;
#else
    return 0;
#endif
}

#ifdef REAPER_UI_HAS_HARFBUZZ
static hb_direction_t map_direction(ReaperUiTextDirection direction) {
    switch (direction) {
        case REAPER_UI_TEXT_DIRECTION_LTR: return HB_DIRECTION_LTR;
        case REAPER_UI_TEXT_DIRECTION_RTL: return HB_DIRECTION_RTL;
        case REAPER_UI_TEXT_DIRECTION_TTB: return HB_DIRECTION_TTB;
        case REAPER_UI_TEXT_DIRECTION_BTT: return HB_DIRECTION_BTT;
        default: return HB_DIRECTION_INVALID;
    }
}
#endif

ReaperUiTextResult reaper_ui_harfbuzz_shape(const uint8_t *font_bytes, size_t font_length,
                                             const char *utf8, size_t utf8_bytes,
                                             const ReaperUiTextShapeOptions *options,
                                             ReaperUiShapedGlyph *glyphs,
                                             size_t glyph_capacity, size_t *out_glyph_count) {
    if (out_glyph_count == NULL) return REAPER_UI_TEXT_INVALID_ARGUMENT;
    *out_glyph_count = 0u;
    if (!valid_utf8(utf8, utf8_bytes) || !options_valid(options) ||
        glyphs == NULL || glyph_capacity == 0u ||
        font_bytes == NULL || font_length == 0u ||
        font_length > REAPER_UI_TEXT_MAX_FONT_BYTES)
        return REAPER_UI_TEXT_INVALID_ARGUMENT;
#ifndef REAPER_UI_HAS_HARFBUZZ
    (void)font_bytes; (void)font_length; (void)glyphs; (void)glyph_capacity;
    return REAPER_UI_TEXT_BACKEND_UNAVAILABLE;
#else
    {
        hb_blob_t *blob = NULL;
        hb_face_t *face = NULL;
        hb_font_t *font = NULL;
        hb_buffer_t *buffer = NULL;
        const hb_glyph_info_t *infos;
        const hb_glyph_position_t *positions;
        unsigned int count = 0u, index;
        double scale = options->font_size * 64.0;
        hb_direction_t direction = map_direction(options->direction);
        ReaperUiTextResult result = REAPER_UI_TEXT_FONT_INVALID;
        if (direction == HB_DIRECTION_INVALID || font_length > (size_t)UINT_MAX ||
            !isfinite(scale) || scale > (double)INT_MAX)
            return REAPER_UI_TEXT_INVALID_ARGUMENT;
        blob = hb_blob_create((const char *)font_bytes, (unsigned int)font_length,
                              HB_MEMORY_MODE_READONLY, NULL, NULL);
        if (blob == NULL) return REAPER_UI_TEXT_OUT_OF_MEMORY;
        face = hb_face_create(blob, 0u);
        if (face == NULL || hb_face_get_glyph_count(face) == 0u) goto cleanup;
        font = hb_font_create(face);
        if (font == NULL) { result = REAPER_UI_TEXT_OUT_OF_MEMORY; goto cleanup; }
        hb_ot_font_set_funcs(font);
        hb_font_set_scale(font, (int)llround(scale), (int)llround(scale));
        buffer = hb_buffer_create();
        if (buffer == NULL || !hb_buffer_allocation_successful(buffer)) {
            result = REAPER_UI_TEXT_OUT_OF_MEMORY; goto cleanup;
        }
        hb_buffer_set_direction(buffer, direction);
        hb_buffer_set_script(buffer, hb_script_from_string(options->script, -1));
        hb_buffer_set_language(buffer, hb_language_from_string(options->language, -1));
        hb_buffer_set_cluster_level(buffer, HB_BUFFER_CLUSTER_LEVEL_MONOTONE_CHARACTERS);
        hb_buffer_add_utf8(buffer, utf8, (int)utf8_bytes, 0u, (int)utf8_bytes);
        if (!hb_buffer_allocation_successful(buffer)) {
            result = REAPER_UI_TEXT_OUT_OF_MEMORY; goto cleanup;
        }
        hb_shape(font, buffer, NULL, 0u);
        infos = hb_buffer_get_glyph_infos(buffer, &count);
        positions = hb_buffer_get_glyph_positions(buffer, NULL);
        if (infos == NULL || positions == NULL) goto cleanup;
        if ((size_t)count > glyph_capacity) {
            *out_glyph_count = (size_t)count;
            result = REAPER_UI_TEXT_CAPACITY_EXCEEDED;
            goto cleanup;
        }
        for (index = 0u; index < count; ++index) {
            glyphs[index].glyph_id = infos[index].codepoint;
            glyphs[index].cluster = infos[index].cluster;
            glyphs[index].x_advance_26_6 = positions[index].x_advance;
            glyphs[index].y_advance_26_6 = positions[index].y_advance;
            glyphs[index].x_offset_26_6 = positions[index].x_offset;
            glyphs[index].y_offset_26_6 = positions[index].y_offset;
        }
        *out_glyph_count = (size_t)count;
        result = REAPER_UI_TEXT_OK;
cleanup:
        if (buffer != NULL) hb_buffer_destroy(buffer);
        if (font != NULL) hb_font_destroy(font);
        if (face != NULL) hb_face_destroy(face);
        if (blob != NULL) hb_blob_destroy(blob);
        return result;
    }
#endif
}

ReaperUiTextResult reaper_ui_harfbuzz_select_fallback(const ReaperUiFontBlob *fonts,
                                                       size_t font_count,
                                                       const char *utf8, size_t utf8_bytes,
                                                       size_t *out_font_index) {
    if (fonts == NULL || font_count == 0u || font_count > 64u || out_font_index == NULL ||
        !valid_utf8(utf8, utf8_bytes)) return REAPER_UI_TEXT_INVALID_ARGUMENT;
#ifndef REAPER_UI_HAS_HARFBUZZ
    return REAPER_UI_TEXT_BACKEND_UNAVAILABLE;
#else
    {
        size_t font_index, offset;
        for (font_index = 0u; font_index < font_count; ++font_index) {
            hb_blob_t *blob;
            hb_face_t *face;
            hb_font_t *font;
            int supported = 1;
            if (fonts[font_index].bytes == NULL || fonts[font_index].length == 0u ||
                fonts[font_index].length > REAPER_UI_TEXT_MAX_FONT_BYTES ||
                fonts[font_index].length > (size_t)UINT_MAX) continue;
            blob = hb_blob_create((const char *)fonts[font_index].bytes,
                (unsigned int)fonts[font_index].length, HB_MEMORY_MODE_READONLY, NULL, NULL);
            if (blob == NULL) continue;
            face = hb_face_create(blob, 0u);
            font = face != NULL ? hb_font_create(face) : NULL;
            if (font == NULL) {
                if (face != NULL) hb_face_destroy(face);
                hb_blob_destroy(blob);
                continue;
            }
            hb_ot_font_set_funcs(font);
            offset = 0u;
            while (offset < utf8_bytes) {
                hb_codepoint_t codepoint = 0u, glyph = 0u;
                unsigned char first = (unsigned char)utf8[offset];
                size_t count = first <= 0x7fu ? 1u : first <= 0xdfu ? 2u : first <= 0xefu ? 3u : 4u;
                size_t j;
                codepoint = first & (count == 1u ? 0x7fu : count == 2u ? 0x1fu :
                                     count == 3u ? 0x0fu : 0x07u);
                for (j = 1u; j < count; ++j)
                    codepoint = (codepoint << 6u) | ((unsigned char)utf8[offset+j] & 0x3fu);
                offset += count;
                if (!hb_font_get_nominal_glyph(font, codepoint, &glyph)) {
                    supported = 0; break;
                }
            }
            hb_font_destroy(font); hb_face_destroy(face); hb_blob_destroy(blob);
            if (supported) { *out_font_index = font_index; return REAPER_UI_TEXT_OK; }
        }
        return REAPER_UI_TEXT_FONT_INVALID;
    }
#endif
}

const char *reaper_ui_text_result_name(ReaperUiTextResult result) {
    switch (result) {
        case REAPER_UI_TEXT_OK: return "ok";
        case REAPER_UI_TEXT_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_UI_TEXT_CAPACITY_EXCEEDED: return "capacity-exceeded";
        case REAPER_UI_TEXT_OUT_OF_MEMORY: return "out-of-memory";
        case REAPER_UI_TEXT_FONT_INVALID: return "font-invalid";
        case REAPER_UI_TEXT_BACKEND_UNAVAILABLE: return "backend-unavailable";
        default: return "unknown";
    }
}
