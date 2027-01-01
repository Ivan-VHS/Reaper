#ifndef REAPER_UI_TEXT_HARFBUZZ_H
#define REAPER_UI_TEXT_HARFBUZZ_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_TEXT_MAX_FONT_BYTES (64u * 1024u * 1024u)
#define REAPER_UI_TEXT_MAX_UTF8_BYTES (4u * 1024u * 1024u)
#define REAPER_UI_TEXT_SCRIPT_BYTES 5u
#define REAPER_UI_TEXT_LANGUAGE_BYTES 32u

typedef enum {
    REAPER_UI_TEXT_OK = 0,
    REAPER_UI_TEXT_INVALID_ARGUMENT,
    REAPER_UI_TEXT_CAPACITY_EXCEEDED,
    REAPER_UI_TEXT_OUT_OF_MEMORY,
    REAPER_UI_TEXT_FONT_INVALID,
    REAPER_UI_TEXT_BACKEND_UNAVAILABLE
} ReaperUiTextResult;

typedef enum {
    REAPER_UI_TEXT_DIRECTION_LTR = 0,
    REAPER_UI_TEXT_DIRECTION_RTL,
    REAPER_UI_TEXT_DIRECTION_TTB,
    REAPER_UI_TEXT_DIRECTION_BTT
} ReaperUiTextDirection;

typedef struct {
    ReaperUiTextDirection direction;
    char script[REAPER_UI_TEXT_SCRIPT_BYTES];
    char language[REAPER_UI_TEXT_LANGUAGE_BYTES];
    double font_size;
} ReaperUiTextShapeOptions;

typedef struct {
    uint32_t glyph_id;
    uint32_t cluster;
    int32_t x_advance_26_6;
    int32_t y_advance_26_6;
    int32_t x_offset_26_6;
    int32_t y_offset_26_6;
} ReaperUiShapedGlyph;

typedef struct {
    const uint8_t *bytes;
    size_t length;
} ReaperUiFontBlob;

int reaper_ui_harfbuzz_available(void);
ReaperUiTextResult reaper_ui_harfbuzz_shape(const uint8_t *font_bytes, size_t font_length,
                                             const char *utf8, size_t utf8_bytes,
                                             const ReaperUiTextShapeOptions *options,
                                             ReaperUiShapedGlyph *glyphs,
                                             size_t glyph_capacity, size_t *out_glyph_count);
ReaperUiTextResult reaper_ui_harfbuzz_select_fallback(const ReaperUiFontBlob *fonts,
                                                       size_t font_count,
                                                       const char *utf8, size_t utf8_bytes,
                                                       size_t *out_font_index);
const char *reaper_ui_text_result_name(ReaperUiTextResult result);

#ifdef __cplusplus
}
#endif
#endif
