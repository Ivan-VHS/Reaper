#include "reaper/ide_source.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int decode_utf8(const unsigned char *text, size_t remaining,
                       size_t *width, size_t *utf16_units) {
    unsigned char first;
    if (text == NULL || width == NULL || utf16_units == NULL || remaining == 0U) {
        return 0;
    }
    first = text[0];
    if (first <= 0x7fU) {
        *width = 1U;
        *utf16_units = 1U;
        return 1;
    }
    if (first >= 0xc2U && first <= 0xdfU) {
        if (remaining < 2U || (text[1] & 0xc0U) != 0x80U) return 0;
        *width = 2U;
        *utf16_units = 1U;
        return 1;
    }
    if (first >= 0xe0U && first <= 0xefU) {
        if (remaining < 3U || (text[1] & 0xc0U) != 0x80U ||
            (text[2] & 0xc0U) != 0x80U) return 0;
        if ((first == 0xe0U && text[1] < 0xa0U) ||
            (first == 0xedU && text[1] >= 0xa0U)) return 0;
        *width = 3U;
        *utf16_units = 1U;
        return 1;
    }
    if (first >= 0xf0U && first <= 0xf4U) {
        if (remaining < 4U || (text[1] & 0xc0U) != 0x80U ||
            (text[2] & 0xc0U) != 0x80U ||
            (text[3] & 0xc0U) != 0x80U) return 0;
        if ((first == 0xf0U && text[1] < 0x90U) ||
            (first == 0xf4U && text[1] > 0x8fU)) return 0;
        *width = 4U;
        *utf16_units = 2U;
        return 1;
    }
    return 0;
}

static int valid_boundary(const ReaperIdeSourceIndex *index, size_t offset) {
    size_t cursor = 0U;
    if (offset > index->byte_length) return 0;
    while (cursor < offset) {
        size_t width = 0U, units = 0U;
        if (!decode_utf8((const unsigned char *)index->text + cursor,
                         index->byte_length - cursor, &width, &units)) return 0;
        (void)units;
        cursor += width;
    }
    return cursor == offset;
}

static size_t utf16_length(const ReaperIdeSourceIndex *index,
                           size_t start, size_t end) {
    size_t cursor = start, units_total = 0U;
    while (cursor < end) {
        size_t width = 0U, units = 0U;
        if (!decode_utf8((const unsigned char *)index->text + cursor,
                         end - cursor, &width, &units)) return SIZE_MAX;
        cursor += width;
        units_total += units;
    }
    return units_total;
}

static size_t line_for_byte(const ReaperIdeSourceIndex *index, size_t offset) {
    size_t low = 0U, high = index->line_count;
    while (low + 1U < high) {
        const size_t middle = low + (high - low) / 2U;
        if (index->line_starts[middle] <= offset) low = middle;
        else high = middle;
    }
    return low;
}

ReaperIdeSourceStatus reaper_ide_source_index_init(
    ReaperIdeSourceIndex *index, const char *text, size_t byte_length) {
    size_t line_count = 1U, cursor, line = 0U;
    if (index == NULL || (text == NULL && byte_length != 0U)) {
        return REAPER_IDE_SOURCE_INVALID_ARGUMENT;
    }
    memset(index, 0, sizeof(*index));
    for (cursor = 0U; cursor < byte_length; ++cursor) {
        if (text[cursor] == '\n') {
            if (line_count == SIZE_MAX) return REAPER_IDE_SOURCE_NO_MEMORY;
            ++line_count;
        }
    }
    if (line_count > SIZE_MAX / sizeof(size_t)) return REAPER_IDE_SOURCE_NO_MEMORY;
    index->line_starts = (size_t *)calloc(line_count, sizeof(size_t));
    index->line_ends = (size_t *)calloc(line_count, sizeof(size_t));
    if (index->line_starts == NULL || index->line_ends == NULL) {
        reaper_ide_source_index_dispose(index);
        return REAPER_IDE_SOURCE_NO_MEMORY;
    }
    index->text = text != NULL ? text : "";
    index->byte_length = byte_length;
    index->line_count = line_count;
    index->line_starts[0] = 0U;
    cursor = 0U;
    while (cursor < byte_length) {
        size_t width = 0U, units = 0U;
        if (!decode_utf8((const unsigned char *)index->text + cursor,
                         byte_length - cursor, &width, &units)) {
            reaper_ide_source_index_dispose(index);
            return REAPER_IDE_SOURCE_INVALID_UTF8;
        }
        (void)units;
        if (index->text[cursor] == '\n') {
            index->line_ends[line] = cursor;
            if (cursor > 0U && index->text[cursor - 1U] == '\r') {
                index->line_ends[line] = cursor - 1U;
            }
            ++line;
            index->line_starts[line] = cursor + 1U;
        }
        cursor += width;
    }
    index->line_ends[line_count - 1U] = byte_length;
    return REAPER_IDE_SOURCE_OK;
}

void reaper_ide_source_index_dispose(ReaperIdeSourceIndex *index) {
    if (index == NULL) return;
    free(index->line_starts);
    free(index->line_ends);
    memset(index, 0, sizeof(*index));
}

ReaperIdeSourceStatus reaper_ide_source_byte_to_position(
    const ReaperIdeSourceIndex *index, size_t byte_offset,
    ReaperIdeSourcePosition *position) {
    size_t line, clamped;
    if (index == NULL || position == NULL || index->line_starts == NULL ||
        index->line_ends == NULL || index->line_count == 0U) {
        return REAPER_IDE_SOURCE_INVALID_ARGUMENT;
    }
    if (byte_offset > index->byte_length || !valid_boundary(index, byte_offset)) {
        return REAPER_IDE_SOURCE_OUT_OF_RANGE;
    }
    line = line_for_byte(index, byte_offset);
    clamped = byte_offset;
    if (clamped > index->line_ends[line]) clamped = index->line_ends[line];
    position->line = line;
    position->character = utf16_length(index, index->line_starts[line], clamped);
    if (position->character == SIZE_MAX) return REAPER_IDE_SOURCE_INVALID_UTF8;
    return REAPER_IDE_SOURCE_OK;
}

ReaperIdeSourceStatus reaper_ide_source_position_to_byte(
    const ReaperIdeSourceIndex *index, ReaperIdeSourcePosition position,
    size_t *byte_offset) {
    size_t cursor, units_total = 0U;
    if (index == NULL || byte_offset == NULL || index->line_starts == NULL ||
        index->line_ends == NULL || index->line_count == 0U) {
        return REAPER_IDE_SOURCE_INVALID_ARGUMENT;
    }
    if (position.line >= index->line_count) return REAPER_IDE_SOURCE_OUT_OF_RANGE;
    cursor = index->line_starts[position.line];
    while (cursor < index->line_ends[position.line]) {
        size_t width = 0U, units = 0U;
        if (!decode_utf8((const unsigned char *)index->text + cursor,
                         index->line_ends[position.line] - cursor,
                         &width, &units)) return REAPER_IDE_SOURCE_INVALID_UTF8;
        if (units_total == position.character) {
            *byte_offset = cursor;
            return REAPER_IDE_SOURCE_OK;
        }
        if (units_total > position.character ||
            (units == 2U && position.character == units_total + 1U)) {
            return REAPER_IDE_SOURCE_OUT_OF_RANGE;
        }
        units_total += units;
        cursor += width;
    }
    if (units_total == position.character) {
        *byte_offset = cursor;
        return REAPER_IDE_SOURCE_OK;
    }
    return REAPER_IDE_SOURCE_OUT_OF_RANGE;
}

const char *reaper_ide_source_status_name(ReaperIdeSourceStatus status) {
    switch (status) {
        case REAPER_IDE_SOURCE_OK: return "ok";
        case REAPER_IDE_SOURCE_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_IDE_SOURCE_INVALID_UTF8: return "invalid-utf8";
        case REAPER_IDE_SOURCE_OUT_OF_RANGE: return "out-of-range";
        case REAPER_IDE_SOURCE_NO_MEMORY: return "no-memory";
        default: return "unknown";
    }
}
