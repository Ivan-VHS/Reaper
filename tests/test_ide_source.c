#include "reaper/ide_source.h"

#include <assert.h>
#include <stddef.h>

int main(void) {
    const char source[] = "a\xf0\x9f\x98\x80\r\n\xce\xb2\n";
    ReaperIdeSourceIndex index = {0};
    ReaperIdeSourcePosition position = {0};
    size_t byte_offset = 0U;

    assert(reaper_ide_source_index_init(
        &index, source, sizeof(source) - 1U
    ) == REAPER_IDE_SOURCE_OK);
    assert(index.line_count == 3U);
    assert(reaper_ide_source_byte_to_position(
        &index, 5U, &position
    ) == REAPER_IDE_SOURCE_OK);
    assert(position.line == 0U && position.character == 3U);
    assert(reaper_ide_source_byte_to_position(
        &index, 6U, &position
    ) == REAPER_IDE_SOURCE_OK);
    assert(position.line == 0U && position.character == 3U);
    assert(reaper_ide_source_byte_to_position(
        &index, 7U, &position
    ) == REAPER_IDE_SOURCE_OK);
    assert(position.line == 1U && position.character == 0U);
    assert(reaper_ide_source_position_to_byte(
        &index, (ReaperIdeSourcePosition){0U, 1U}, &byte_offset
    ) == REAPER_IDE_SOURCE_OK);
    assert(byte_offset == 1U);
    assert(reaper_ide_source_position_to_byte(
        &index, (ReaperIdeSourcePosition){0U, 2U}, &byte_offset
    ) == REAPER_IDE_SOURCE_OUT_OF_RANGE);
    assert(reaper_ide_source_position_to_byte(
        &index, (ReaperIdeSourcePosition){1U, 1U}, &byte_offset
    ) == REAPER_IDE_SOURCE_OK);
    assert(byte_offset == 9U);
    reaper_ide_source_index_dispose(&index);

    {
        const char invalid[] = {(char)0xc0, (char)0x80};
        assert(reaper_ide_source_index_init(
            &index, invalid, sizeof(invalid)
        ) == REAPER_IDE_SOURCE_INVALID_UTF8);
        assert(index.line_starts == NULL && index.line_ends == NULL);
    }
    assert(reaper_ide_source_index_init(
        NULL, "", 0U
    ) == REAPER_IDE_SOURCE_INVALID_ARGUMENT);
    return 0;
}
