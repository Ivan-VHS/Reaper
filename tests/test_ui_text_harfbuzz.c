#include "reaper/ui_text_harfbuzz.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    static const uint8_t placeholder_font[] = {0u};
    ReaperUiTextShapeOptions options = {REAPER_UI_TEXT_DIRECTION_LTR, "Latn", "en", 16.0};
    ReaperUiShapedGlyph glyphs[16];
    size_t count = 99u;
    ReaperUiTextResult result;
    assert(reaper_ui_harfbuzz_available() == 0 || reaper_ui_harfbuzz_available() == 1);
    result = reaper_ui_harfbuzz_shape(placeholder_font, sizeof placeholder_font,
        "office", 6u, &options, glyphs, 16u, &count);
    if (!reaper_ui_harfbuzz_available()) {
        assert(result == REAPER_UI_TEXT_FONT_INVALID ||
               result == REAPER_UI_TEXT_BACKEND_UNAVAILABLE);
    } else {
        assert(result == REAPER_UI_TEXT_FONT_INVALID);
    }
    options.script[0] = '\0';
    assert(reaper_ui_harfbuzz_shape(placeholder_font, sizeof placeholder_font,
        "x", 1u, &options, glyphs, 16u, &count) == REAPER_UI_TEXT_INVALID_ARGUMENT);
    puts("Reaper HarfBuzz optional-contract tests passed.");
    return 0;
}
