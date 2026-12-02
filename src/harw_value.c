#include "reaper/harw_value.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const unsigned char *source;
    size_t length;
    size_t offset;
    ReaperHarwValue *value;
    ReaperHarwValueError *error;
    int strict_json;
    int failed;
} HarwValueParser;

static void value_error(HarwValueParser *parser, const char *message)
{
    if (parser->failed) return;
    parser->failed = 1;
    if (parser->error == NULL) return;

    size_t line = 1u;
    size_t column = 1u;
    const size_t end = parser->offset < parser->length
        ? parser->offset : parser->length;
    for (size_t i = 0u; i < end; ++i) {
        if (parser->source[i] == '\n') {
            ++line;
            column = 1u;
        } else if ((parser->source[i] & 0xc0u) != 0x80u) {
            ++column;
        }
    }
    parser->error->code = 1;
    parser->error->byte_offset = parser->offset;
    parser->error->line = line;
    parser->error->column = column;
    (void)snprintf(parser->error->message,
                   sizeof parser->error->message, "%s", message);
}

static int utf8_validate(const unsigned char *source, size_t length,
                         size_t *bad_offset)
{
    size_t i = 0u;
    while (i < length) {
        const unsigned char lead = source[i];
        size_t width;
        if (lead == 0u) goto invalid;
        if (lead <= 0x7fu) width = 1u;
        else if (lead >= 0xc2u && lead <= 0xdfu) width = 2u;
        else if (lead >= 0xe0u && lead <= 0xefu) width = 3u;
        else if (lead >= 0xf0u && lead <= 0xf4u) width = 4u;
        else goto invalid;
        if (width > length - i) goto invalid;
        for (size_t j = 1u; j < width; ++j) {
            const unsigned char next = source[i + j];
            if ((next & 0xc0u) != 0x80u) goto invalid;
            if (j == 1u &&
                ((lead == 0xe0u && next < 0xa0u) ||
                 (lead == 0xedu && next > 0x9fu) ||
                 (lead == 0xf0u && next < 0x90u) ||
                 (lead == 0xf4u && next > 0x8fu))) goto invalid;
        }
        i += width;
    }
    return 1;

invalid:
    if (bad_offset != NULL) *bad_offset = i;
    return 0;
}

static void skip_trivia(HarwValueParser *parser)
{
    for (;;) {
        while (parser->offset < parser->length) {
            const unsigned char c = parser->source[parser->offset];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                ++parser->offset;
            } else {
                break;
            }
        }
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != '#') return;
        if (parser->strict_json) {
            value_error(parser, "comments are not part of JSON");
            return;
        }
        while (parser->offset < parser->length &&
               parser->source[parser->offset] != '\n') {
            ++parser->offset;
        }
    }
}

static int ascii_ident_start(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int ascii_ident_more(unsigned char c)
{
    return ascii_ident_start(c) || (c >= '0' && c <= '9');
}

static int value_delimiter(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' ||
           c == ',' || c == ']' || c == '}' || c == ')' || c == '#';
}

static char *copy_bytes(const char *source, size_t length)
{
    if (length == SIZE_MAX) return NULL;
    char *copy = (char *)malloc(length + 1u);
    if (copy == NULL) return NULL;
    if (length != 0u) memcpy(copy, source, length);
    copy[length] = '\0';
    return copy;
}

static int append_node(HarwValueParser *parser, ReaperHarwValueKind kind,
                       uint32_t parent, const char *key, size_t key_length,
                       const char *text, size_t text_length, int boolean_value,
                       uint32_t *out_index)
{
    ReaperHarwValue *value = parser->value;
    if (value->length >= REAPER_HARW_VALUE_MAX_NODES ||
        value->length >= UINT32_MAX) {
        value_error(parser, "HARW value exceeds the node-count limit");
        return 0;
    }
    if (value->length == value->capacity) {
        size_t next = value->capacity == 0u ? 32u : value->capacity * 2u;
        if (next < value->capacity || next > REAPER_HARW_VALUE_MAX_NODES)
            next = REAPER_HARW_VALUE_MAX_NODES;
        if (next <= value->capacity ||
            next > SIZE_MAX / sizeof *value->nodes) {
            value_error(parser, "HARW value node allocation overflow");
            return 0;
        }
        ReaperHarwValueNode *nodes = (ReaperHarwValueNode *)realloc(
            value->nodes, next * sizeof *nodes);
        if (nodes == NULL) {
            value_error(parser, "out of memory while building HARW value");
            return 0;
        }
        value->nodes = nodes;
        value->capacity = next;
    }

    char *key_copy = key == NULL ? NULL : copy_bytes(key, key_length);
    char *text_copy = text == NULL ? NULL : copy_bytes(text, text_length);
    if ((key != NULL && key_copy == NULL) ||
        (text != NULL && text_copy == NULL)) {
        free(key_copy);
        free(text_copy);
        value_error(parser, "out of memory while copying HARW value text");
        return 0;
    }

    const uint32_t index = (uint32_t)value->length;
    value->nodes[value->length++] = (ReaperHarwValueNode) {
        .kind = kind,
        .first_child = REAPER_HARW_VALUE_NO_NODE,
        .last_child = REAPER_HARW_VALUE_NO_NODE,
        .next_sibling = REAPER_HARW_VALUE_NO_NODE,
        .child_count = 0u,
        .key = key_copy,
        .key_length = key_length,
        .key_is_dictionary_ref = 0,
        .text = text_copy,
        .text_length = text_length,
        .boolean_value = boolean_value
    };

    if (parent == REAPER_HARW_VALUE_NO_NODE) {
        if (value->length != 1u) {
            value_error(parser, "HARW value has more than one root");
            return 0;
        }
        value->root = index;
    } else {
        if ((size_t)parent >= value->length - 1u) {
            value_error(parser, "invalid internal HARW parent index");
            return 0;
        }
        ReaperHarwValueNode *owner = &value->nodes[parent];
        if (owner->last_child == REAPER_HARW_VALUE_NO_NODE) {
            owner->first_child = index;
        } else {
            value->nodes[owner->last_child].next_sibling = index;
        }
        owner->last_child = index;
        ++owner->child_count;
    }

    *out_index = index;
    return 1;
}

static int append_codepoint(char *output, size_t capacity, size_t *length,
                            uint32_t codepoint)
{
    unsigned char bytes[4];
    size_t count;
    if (codepoint <= 0x7fu) {
        bytes[0] = (unsigned char)codepoint;
        count = 1u;
    } else if (codepoint <= 0x7ffu) {
        bytes[0] = (unsigned char)(0xc0u | (codepoint >> 6u));
        bytes[1] = (unsigned char)(0x80u | (codepoint & 0x3fu));
        count = 2u;
    } else if (codepoint <= 0xffffu) {
        bytes[0] = (unsigned char)(0xe0u | (codepoint >> 12u));
        bytes[1] = (unsigned char)(0x80u | ((codepoint >> 6u) & 0x3fu));
        bytes[2] = (unsigned char)(0x80u | (codepoint & 0x3fu));
        count = 3u;
    } else if (codepoint <= 0x10ffffu) {
        bytes[0] = (unsigned char)(0xf0u | (codepoint >> 18u));
        bytes[1] = (unsigned char)(0x80u | ((codepoint >> 12u) & 0x3fu));
        bytes[2] = (unsigned char)(0x80u | ((codepoint >> 6u) & 0x3fu));
        bytes[3] = (unsigned char)(0x80u | (codepoint & 0x3fu));
        count = 4u;
    } else {
        return 0;
    }
    if (count > capacity - *length) return 0;
    memcpy(output + *length, bytes, count);
    *length += count;
    return 1;
}

static int read_hex_digit(unsigned char c, uint32_t *value)
{
    if (c >= '0' && c <= '9') *value = (uint32_t)(c - '0');
    else if (c >= 'a' && c <= 'f') *value = (uint32_t)(c - 'a') + 10u;
    else if (c >= 'A' && c <= 'F') *value = (uint32_t)(c - 'A') + 10u;
    else return 0;
    return 1;
}

static int parse_hex4(HarwValueParser *parser, uint32_t *codepoint)
{
    uint32_t value = 0u;
    if (parser->length - parser->offset < 4u) {
        value_error(parser, "incomplete Unicode escape");
        return 0;
    }
    for (unsigned i = 0u; i < 4u; ++i) {
        uint32_t digit;
        if (!read_hex_digit(parser->source[parser->offset++], &digit)) {
            value_error(parser, "invalid hexadecimal digit in Unicode escape");
            return 0;
        }
        value = (value << 4u) | digit;
    }
    *codepoint = value;
    return 1;
}

static int parse_unicode_escape(HarwValueParser *parser,
                                char *output, size_t capacity,
                                size_t *output_length)
{
    uint32_t codepoint = 0u;
    if (parser->offset >= parser->length || parser->source[parser->offset] != 'u')
        return 0;
    ++parser->offset;

    if (parser->strict_json && parser->offset < parser->length &&
        parser->source[parser->offset] == '{') {
        /* Ordinary JSON objects are parsed below; this branch is intentionally
         * not used as a separate syntax path. */
    }
    if (parser->offset < parser->length &&
        parser->source[parser->offset] == '{') {
        if (parser->strict_json) {
            value_error(parser, "HARW Unicode scalar escapes are not part of JSON");
            return 0;
        }
        ++parser->offset;
        unsigned digits = 0u;
        while (parser->offset < parser->length &&
               parser->source[parser->offset] != '}') {
            uint32_t digit;
            if (digits >= 6u ||
                !read_hex_digit(parser->source[parser->offset], &digit)) {
                value_error(parser, "invalid Unicode scalar escape");
                return 0;
            }
            ++parser->offset;
            codepoint = (codepoint << 4u) | digit;
            ++digits;
        }
        if (digits == 0u || parser->offset >= parser->length ||
            parser->source[parser->offset] != '}') {
            value_error(parser, "unterminated Unicode scalar escape");
            return 0;
        }
        ++parser->offset;
        if (codepoint > 0x10ffffu ||
            (codepoint >= 0xd800u && codepoint <= 0xdfffu)) {
            value_error(parser, "Unicode escape is not a scalar value");
            return 0;
        }
    } else {
        if (!parse_hex4(parser, &codepoint)) return 0;
        if (codepoint >= 0xd800u && codepoint <= 0xdbffu) {
            if (parser->length - parser->offset < 6u ||
                parser->source[parser->offset] != '\\' ||
                parser->source[parser->offset + 1u] != 'u') {
                value_error(parser, "high surrogate requires a low surrogate");
                return 0;
            }
            parser->offset += 2u;
            uint32_t low;
            if (!parse_hex4(parser, &low)) return 0;
            if (low < 0xdc00u || low > 0xdfffu) {
                value_error(parser, "invalid low surrogate");
                return 0;
            }
            codepoint = 0x10000u +
                (((codepoint - 0xd800u) << 10u) | (low - 0xdc00u));
        } else if (codepoint >= 0xdc00u && codepoint <= 0xdfffu) {
            value_error(parser, "unpaired low surrogate");
            return 0;
        }
    }
    if (!append_codepoint(output, capacity, output_length, codepoint)) {
        value_error(parser, "decoded string exceeds the input-size limit");
        return 0;
    }
    return 1;
}

static int parse_string(HarwValueParser *parser, char **out,
                        size_t *out_length)
{
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '"') {
        value_error(parser, "expected a quoted string");
        return 0;
    }
    ++parser->offset;

    const size_t capacity = parser->length - parser->offset + 1u;
    char *decoded = (char *)malloc(capacity);
    if (decoded == NULL) {
        value_error(parser, "out of memory while decoding HARW string");
        return 0;
    }
    size_t used = 0u;

    while (parser->offset < parser->length) {
        const unsigned char c = parser->source[parser->offset++];
        if (c == '"') {
            decoded[used] = '\0';
            *out = decoded;
            *out_length = used;
            return 1;
        }
        if (c < 0x20u) {
            free(decoded);
            value_error(parser, "unescaped control byte in HARW string");
            return 0;
        }
        if (c != '\\') {
            if (used >= capacity - 1u) {
                free(decoded);
                value_error(parser, "decoded string exceeds its input bound");
                return 0;
            }
            decoded[used++] = (char)c;
            continue;
        }
        if (parser->offset >= parser->length) {
            free(decoded);
            value_error(parser, "incomplete HARW string escape");
            return 0;
        }
        const unsigned char escape = parser->source[parser->offset++];
        char value;
        switch (escape) {
            case '"': value = '"'; break;
            case '\\': value = '\\'; break;
            case '/': value = '/'; break;
            case 'b': value = '\b'; break;
            case 'f': value = '\f'; break;
            case 'n': value = '\n'; break;
            case 'r': value = '\r'; break;
            case 't': value = '\t'; break;
            case 'u':
                --parser->offset;
                if (!parse_unicode_escape(parser, decoded, capacity, &used)) {
                    free(decoded);
                    return 0;
                }
                continue;
            default:
                free(decoded);
                value_error(parser, "unknown HARW string escape");
                return 0;
        }
        if (used >= capacity - 1u) {
            free(decoded);
            value_error(parser, "decoded string exceeds its input bound");
            return 0;
        }
        decoded[used++] = value;
    }

    free(decoded);
    value_error(parser, "unterminated HARW string");
    return 0;
}

static int parse_number_slice(HarwValueParser *parser,
                              size_t *start, size_t *length)
{
    const size_t begin = parser->offset;
    if (parser->offset < parser->length &&
        parser->source[parser->offset] == '-') ++parser->offset;

    if (parser->offset >= parser->length) goto invalid;
    if (parser->source[parser->offset] == '0') {
        ++parser->offset;
        if (parser->offset < parser->length &&
            parser->source[parser->offset] >= '0' &&
            parser->source[parser->offset] <= '9') goto invalid;
    } else if (parser->source[parser->offset] >= '1' &&
               parser->source[parser->offset] <= '9') {
        while (parser->offset < parser->length &&
               parser->source[parser->offset] >= '0' &&
               parser->source[parser->offset] <= '9') ++parser->offset;
    } else {
        goto invalid;
    }

    if (parser->offset < parser->length &&
        parser->source[parser->offset] == '.') {
        ++parser->offset;
        const size_t fraction_start = parser->offset;
        while (parser->offset < parser->length &&
               parser->source[parser->offset] >= '0' &&
               parser->source[parser->offset] <= '9') ++parser->offset;
        if (parser->offset == fraction_start) goto invalid;
    }

    if (parser->offset < parser->length &&
        (parser->source[parser->offset] == 'e' ||
         parser->source[parser->offset] == 'E')) {
        ++parser->offset;
        if (parser->offset < parser->length &&
            (parser->source[parser->offset] == '+' ||
             parser->source[parser->offset] == '-')) ++parser->offset;
        const size_t exponent_start = parser->offset;
        while (parser->offset < parser->length &&
               parser->source[parser->offset] >= '0' &&
               parser->source[parser->offset] <= '9') ++parser->offset;
        if (parser->offset == exponent_start) goto invalid;
    }

    *start = begin;
    *length = parser->offset - begin;
    return 1;

invalid:
    parser->offset = begin;
    value_error(parser, "invalid or non-canonical decimal number");
    return 0;
}

static int decimal_string_valid(const char *text, size_t length)
{
    size_t i = 0u;
    if (length == 0u) return 0;
    if (text[i] == '-') {
        ++i;
        if (i == length) return 0;
    }
    const size_t integer_start = i;
    if (text[i] == '0') {
        ++i;
        if (i < length && text[i] >= '0' && text[i] <= '9') return 0;
    } else if (text[i] >= '1' && text[i] <= '9') {
        while (i < length && text[i] >= '0' && text[i] <= '9') ++i;
    } else {
        return 0;
    }
    if (i == integer_start) return 0;
    if (i < length && text[i] == '.') {
        ++i;
        const size_t fraction = i;
        while (i < length && text[i] >= '0' && text[i] <= '9') ++i;
        if (i == fraction) return 0;
    }
    return i == length;
}

static int integer_type_valid(const char *type,
                              const char *text, size_t length)
{
    if (length == 0u || memchr(text, '.', length) != NULL ||
        memchr(text, 'e', length) != NULL ||
        memchr(text, 'E', length) != NULL) return 0;

    if (type[0] == 'u') {
        if (text[0] == '-') return 0;
        errno = 0;
        char *end = NULL;
        const uintmax_t parsed = strtoumax(text, &end, 10);
        if (errno == ERANGE || end != text + length) return 0;
        if (strcmp(type, "u8") == 0) return parsed <= UINT8_MAX;
        if (strcmp(type, "u16") == 0) return parsed <= UINT16_MAX;
        if (strcmp(type, "u32") == 0) return parsed <= UINT32_MAX;
        return parsed <= UINT64_MAX;
    }

    errno = 0;
    char *end = NULL;
    const intmax_t parsed = strtoimax(text, &end, 10);
    if (errno == ERANGE || end != text + length) return 0;
    if (strcmp(type, "i8") == 0) return parsed >= INT8_MIN && parsed <= INT8_MAX;
    if (strcmp(type, "i16") == 0) return parsed >= INT16_MIN && parsed <= INT16_MAX;
    if (strcmp(type, "i32") == 0) return parsed >= INT32_MIN && parsed <= INT32_MAX;
    return parsed >= INT64_MIN && parsed <= INT64_MAX;
}

static int base64url_valid(const char *text, size_t length)
{
    if (length % 4u == 1u) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return 1;
}

static int uuid_valid(const char *text, size_t length)
{
    static const size_t hyphens[] = {8u, 13u, 18u, 23u};
    if (length != 36u) return 0;
    for (size_t i = 0u; i < length; ++i) {
        int is_hyphen = 0;
        for (size_t j = 0u; j < sizeof hyphens / sizeof hyphens[0]; ++j)
            if (i == hyphens[j]) is_hyphen = 1;
        if (is_hyphen) {
            if (text[i] != '-') return 0;
        } else {
            uint32_t digit;
            if (!read_hex_digit((unsigned char)text[i], &digit)) return 0;
        }
    }
    return 1;
}

static unsigned two_digits(const char *text, size_t offset)
{
    return (unsigned)(text[offset] - '0') * 10u +
           (unsigned)(text[offset + 1u] - '0');
}

static int time_valid(const char *text, size_t length)
{
    static const unsigned char month_days[] = {
        31u, 28u, 31u, 30u, 31u, 30u,
        31u, 31u, 30u, 31u, 30u, 31u
    };
    if (length < 20u || text[4] != '-' || text[7] != '-' ||
        text[10] != 'T' || text[13] != ':' || text[16] != ':') return 0;
    for (size_t i = 0u; i < 19u; ++i) {
        if (i == 4u || i == 7u || i == 10u || i == 13u || i == 16u)
            continue;
        if (text[i] < '0' || text[i] > '9') return 0;
    }

    const unsigned year = (unsigned)(text[0] - '0') * 1000u +
        (unsigned)(text[1] - '0') * 100u +
        (unsigned)(text[2] - '0') * 10u +
        (unsigned)(text[3] - '0');
    const unsigned month = two_digits(text, 5u);
    const unsigned day = two_digits(text, 8u);
    const unsigned hour = two_digits(text, 11u);
    const unsigned minute = two_digits(text, 14u);
    const unsigned second = two_digits(text, 17u);
    if (year == 0u || month == 0u || month > 12u || hour > 23u ||
        minute > 59u || second > 60u) return 0;

    unsigned maximum_day = month_days[month - 1u];
    const int leap_year = (year % 4u == 0u) &&
        ((year % 100u != 0u) || (year % 400u == 0u));
    if (month == 2u && leap_year) maximum_day = 29u;
    if (day == 0u || day > maximum_day) return 0;

    size_t i = 19u;
    if (i < length && text[i] == '.') {
        ++i;
        const size_t fraction_start = i;
        while (i < length && text[i] >= '0' && text[i] <= '9') ++i;
        if (i == fraction_start) return 0;
    }
    if (i < length && text[i] == 'Z') return i + 1u == length;
    if (i + 6u == length && (text[i] == '+' || text[i] == '-') &&
        text[i + 3u] == ':' &&
        text[i + 1u] >= '0' && text[i + 1u] <= '9' &&
        text[i + 2u] >= '0' && text[i + 2u] <= '9' &&
        text[i + 4u] >= '0' && text[i + 4u] <= '9' &&
        text[i + 5u] >= '0' && text[i + 5u] <= '9') {
        return two_digits(text, i + 1u) <= 23u &&
               two_digits(text, i + 4u) <= 59u;
    }
    return 0;
}

static int duration_valid(const char *text, size_t length)
{
    size_t unit = 0u;
    while (unit < length &&
           ((text[unit] >= '0' && text[unit] <= '9') ||
            text[unit] == '-' || text[unit] == '.')) ++unit;
    if (unit == 0u || unit == length ||
        !decimal_string_valid(text, unit)) return 0;
    const char *suffix = text + unit;
    const size_t suffix_length = length - unit;
    return (suffix_length == 2u &&
            (memcmp(suffix, "ns", 2u) == 0 ||
             memcmp(suffix, "us", 2u) == 0 ||
             memcmp(suffix, "ms", 2u) == 0)) ||
           (suffix_length == 1u &&
            (suffix[0] == 's' || suffix[0] == 'm' ||
             suffix[0] == 'h' || suffix[0] == 'd'));
}

static int ref_token_valid(const char *text, size_t length)
{
    if (length == 0u || length > 63u) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        const int alpha = (c >= 'A' && c <= 'Z') ||
                          (c >= 'a' && c <= 'z');
        const int digit = c >= '0' && c <= '9';
        if (!alpha && !digit && c != '_' && c != '-' &&
            c != '.' && c != ':' && c != '/') return 0;
    }
    return 1;
}

static int typed_constructor_valid(const ReaperHarwValue *value,
                                   uint32_t index)
{
    const ReaperHarwValueNode *typed = &value->nodes[index];
    if (typed->text == NULL || typed->child_count != 1u ||
        typed->first_child == REAPER_HARW_VALUE_NO_NODE ||
        (size_t)typed->first_child >= value->length) return 0;
    const ReaperHarwValueNode *argument = &value->nodes[typed->first_child];
    const char *type = typed->text;

    if (strcmp(type, "i8") == 0 || strcmp(type, "i16") == 0 ||
        strcmp(type, "i32") == 0 || strcmp(type, "i64") == 0 ||
        strcmp(type, "u8") == 0 || strcmp(type, "u16") == 0 ||
        strcmp(type, "u32") == 0 || strcmp(type, "u64") == 0) {
        return argument->kind == REAPER_HARW_VALUE_NUMBER &&
               integer_type_valid(type, argument->text, argument->text_length);
    }
    if (strcmp(type, "f32") == 0 || strcmp(type, "f64") == 0)
        return argument->kind == REAPER_HARW_VALUE_NUMBER;
    if (strcmp(type, "dec") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               decimal_string_valid(argument->text, argument->text_length);
    if (strcmp(type, "bytes") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               base64url_valid(argument->text, argument->text_length);
    if (strcmp(type, "uuid") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               uuid_valid(argument->text, argument->text_length);
    if (strcmp(type, "time") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               time_valid(argument->text, argument->text_length);
    if (strcmp(type, "duration") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               duration_valid(argument->text, argument->text_length);
    if (strcmp(type, "ref") == 0)
        return argument->kind == REAPER_HARW_VALUE_STRING &&
               ref_token_valid(argument->text, argument->text_length);
    return 0;
}

static int object_has_key(const ReaperHarwValue *value, uint32_t object,
                          const char *key, size_t key_length,
                          int key_is_dictionary_ref)
{
    uint32_t child = value->nodes[object].first_child;
    for (uint32_t i = 0u; i < value->nodes[object].child_count; ++i) {
        const ReaperHarwValueNode *node = &value->nodes[child];
        if (node->key_is_dictionary_ref == key_is_dictionary_ref &&
            node->key_length == key_length &&
            (key_length == 0u || memcmp(node->key, key, key_length) == 0))
            return 1;
        child = node->next_sibling;
    }
    return 0;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index);

static int parse_array(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    ++parser->offset;
    uint32_t array;
    if (!append_node(parser, REAPER_HARW_VALUE_ARRAY, parent,
                     key, key_length, NULL, 0u, 0, &array)) return 0;
    skip_trivia(parser);
    if (parser->failed) return 0;
    if (parser->offset < parser->length &&
        parser->source[parser->offset] == ']') {
        ++parser->offset;
        *out_index = array;
        return 1;
    }

    for (;;) {
        uint32_t child;
        if (!parse_value_node(parser, array, NULL, 0u,
                              depth + 1u, &child)) return 0;
        skip_trivia(parser);
        if (parser->failed || parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW array");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == ']') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or ']' in HARW array");
            return 0;
        }
        skip_trivia(parser);
        if (parser->failed) return 0;
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == ']') {
            value_error(parser, "trailing commas are not allowed in HARW arrays");
            return 0;
        }
    }
    *out_index = array;
    return 1;
}

static int parse_object(HarwValueParser *parser, uint32_t parent,
                        const char *key, size_t key_length,
                        unsigned depth, uint32_t *out_index)
{
    ++parser->offset;
    uint32_t object;
    if (!append_node(parser, REAPER_HARW_VALUE_OBJECT, parent,
                     key, key_length, NULL, 0u, 0, &object)) return 0;
    skip_trivia(parser);
    if (parser->failed) return 0;
    if (parser->offset < parser->length &&
        parser->source[parser->offset] == '}') {
        ++parser->offset;
        *out_index = object;
        return 1;
    }

    for (;;) {
        if (parser->value->nodes[object].child_count >=
            REAPER_HARW_VALUE_MAX_OBJECT_FIELDS) {
            value_error(parser, "HARW object exceeds the 512-field limit");
            return 0;
        }
        char *decoded_key = NULL;
        size_t decoded_length = 0u;
        int key_is_dictionary_ref = 0;

        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '"') {
            if (!parse_string(parser, &decoded_key, &decoded_length)) return 0;
        } else if (parser->offset < parser->length &&
                   parser->source[parser->offset] == '$') {
            if (parser->strict_json) {
                value_error(parser, "dictionary references are not part of JSON");
                return 0;
            }
            ++parser->offset;
            const size_t start = parser->offset;
            uint32_t dictionary_id = 0u;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') {
                const uint32_t digit =
                    (uint32_t)(parser->source[parser->offset] - '0');
                if (dictionary_id > (UINT32_MAX - digit) / 10u) {
                    value_error(parser, "dictionary object key ID exceeds 32 bits");
                    return 0;
                }
                dictionary_id = dictionary_id * 10u + digit;
                ++parser->offset;
            }
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes(
                (const char *)parser->source + start, decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            if (parser->strict_json) {
                value_error(parser, "JSON object keys must be quoted strings");
                return 0;
            }
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes(
                (const char *)parser->source + start, decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object, decoded_key,
                           decoded_length, key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }

        skip_trivia(parser);
        if (parser->failed || parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;
        parser->value->nodes[child].key_is_dictionary_ref =
            key_is_dictionary_ref;

        skip_trivia(parser);
        if (parser->failed || parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->failed) return 0;
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    uint32_t dictionary_id = 0u;
    if (length == 0u || length > 10u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical 32-bit ID");
        return 0;
    }
    for (size_t digit = 0u; digit < length; ++digit) {
        const uint32_t value = (uint32_t)(parser->source[start + digit] - '0');
        if (dictionary_id > (UINT32_MAX - value) / 10u) {
            value_error(parser, "dictionary reference ID exceeds 32 bits");
            return 0;
        }
        dictionary_id = dictionary_id * 10u + value;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->failed || parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') {
        if (parser->strict_json) {
            value_error(parser, "dictionary references are not part of JSON");
            return 0;
        }
        return parse_dictionary_ref(parser, parent, key, key_length, out_index);
    }
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first)) {
        if (parser->strict_json) {
            value_error(parser, "only true, false and null are JSON literals");
            return 0;
        }
        return parse_typed(parser, parent, key, key_length, depth, out_index);
    }

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

static int parse_value_mode(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error, int strict_json)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .strict_json = strict_json,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.failed || parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    return parse_value_mode(source, source_length, out, error, 0);
}

int reaper_harw_value_parse_json(const void *source, size_t source_length,
                                 ReaperHarwValue *out,
                                 ReaperHarwValueError *error)
{
    return parse_value_mode(source, source_length, out, error, 1);
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;
    if (node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) {
        if (node->text_length == 0u || node->text_length > 10u ||
            (node->text_length > 1u && node->text[0] == '0')) return 0;
        for (size_t i = 0u; i < node->text_length; ++i)
            if (node->text[i] < '0' || node->text[i] > '9') return 0;
        uint32_t id = 0u;
        for (size_t i = 0u; i < node->text_length; ++i) {
            const uint32_t digit = (uint32_t)(node->text[i] - '0');
            if (id > (UINT32_MAX - digit) / 10u) return 0;
            id = id * 10u + digit;
        }
    }

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                if (field->key_is_dictionary_ref != 0) {
                    if (field->key_length == 0u ||
                        (field->key_length > 1u && field->key[0] == '0'))
                        return 0;
                    uint32_t dictionary_id = 0u;
                    for (size_t k = 0u; k < field->key_length; ++k) {
                        if (field->key[k] < '0' || field->key[k] > '9')
                            return 0;
                        const uint32_t digit =
                            (uint32_t)(field->key[k] - '0');
                        if (dictionary_id > (UINT32_MAX - digit) / 10u)
                            return 0;
                        dictionary_id = dictionary_id * 10u + digit;
                    }
                }
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_is_dictionary_ref ==
                            field->key_is_dictionary_ref &&
                        other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL ||
                       field->key_is_dictionary_ref != 0) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    if (node->kind == REAPER_HARW_VALUE_OBJECT) {
        uint32_t field = node->first_child;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if (value->nodes[field].key_is_dictionary_ref != 0) return 0;
            field = value->nodes[field].next_sibling;
        }
    }
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (field->key_is_dictionary_ref != 0) {
                    if (json || fputc('
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            uint32_t dictionary_id = 0u;
            if (decoded_length == 0u || decoded_length > 10u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical 32-bit ID");
                return 0;
            }
            for (size_t digit = 0u; digit < decoded_length; ++digit) {
                const uint32_t value =
                    (uint32_t)(parser->source[start + digit] - '0');
                if (dictionary_id > (UINT32_MAX - value) / 10u) {
                    value_error(parser, "dictionary object key ID exceeds 32 bits");
                    return 0;
                }
                dictionary_id = dictionary_id * 10u + value;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
            } else {
            if (parser->strict_json) {
                value_error(parser, "JSON object keys must be quoted strings");
                return 0;
            }
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
        if (parser->strict_json) {
            value_error(parser, "dictionary references are not part of JSON");
            return 0;
        }
        return parse_dictionary_ref(parser, parent, key, key_length, out_index);
    }
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;
    if (node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) {
        if (node->text_length == 0u || node->text_length > 10u ||
            (node->text_length > 1u && node->text[0] == '0')) return 0;
        for (size_t i = 0u; i < node->text_length; ++i)
            if (node->text[i] < '0' || node->text[i] > '9') return 0;
        uint32_t id = 0u;
        for (size_t i = 0u; i < node->text_length; ++i) {
            const uint32_t digit = (uint32_t)(node->text[i] - '0');
            if (id > (UINT32_MAX - digit) / 10u) return 0;
            id = id * 10u + digit;
        }
    }

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                if (field->key_is_dictionary_ref != 0) {
                    if (field->key_length == 0u ||
                        (field->key_length > 1u && field->key[0] == '0'))
                        return 0;
                    uint32_t dictionary_id = 0u;
                    for (size_t k = 0u; k < field->key_length; ++k) {
                        if (field->key[k] < '0' || field->key[k] > '9')
                            return 0;
                        const uint32_t digit =
                            (uint32_t)(field->key[k] - '0');
                        if (dictionary_id > (UINT32_MAX - digit) / 10u)
                            return 0;
                        dictionary_id = dictionary_id * 10u + digit;
                    }
                }
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_is_dictionary_ref ==
                            field->key_is_dictionary_ref &&
                        other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL ||
                       field->key_is_dictionary_ref != 0) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    if (node->kind == REAPER_HARW_VALUE_OBJECT) {
        uint32_t field = node->first_child;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if (value->nodes[field].key_is_dictionary_ref != 0) return 0;
            field = value->nodes[field].next_sibling;
        }
    }
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (field->key_is_dictionary_ref != 0) {
                    if (json || fputc('
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            uint32_t dictionary_id = 0u;
            if (decoded_length == 0u || decoded_length > 10u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical 32-bit ID");
                return 0;
            }
            for (size_t digit = 0u; digit < decoded_length; ++digit) {
                const uint32_t value =
                    (uint32_t)(parser->source[start + digit] - '0');
                if (dictionary_id > (UINT32_MAX - value) / 10u) {
                    value_error(parser, "dictionary object key ID exceeds 32 bits");
                    return 0;
                }
                dictionary_id = dictionary_id * 10u + value;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
            } else {
            if (parser->strict_json) {
                value_error(parser, "JSON object keys must be quoted strings");
                return 0;
            }
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static unsigned char encoded_key_byte(const ReaperHarwValueNode *node,
                                       size_t offset)
{
    if (node->key_is_dictionary_ref != 0) {
        if (offset == 0u) return '

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
, output) == EOF ||
                        !write_bytes(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (json ||
                           !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
;
        --offset;
    }
    return (unsigned char)node->key[offset];
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t a_length = a->key_length +
        (a->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t b_length = b->key_length +
        (b->key_is_dictionary_ref != 0 ? 1u : 0u);
    const size_t common = a_length < b_length ? a_length : b_length;
    for (size_t i = 0u; i < common; ++i) {
        const unsigned char ac = encoded_key_byte(a, i);
        const unsigned char bc = encoded_key_byte(b, i);
        if (ac < bc) return -1;
        if (ac > bc) return 1;
    }
    if (a_length < b_length) return -1;
    if (a_length > b_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
) {
            ++parser->offset;
            const size_t start = parser->offset;
            while (parser->offset < parser->length &&
                   parser->source[parser->offset] >= '0' &&
                   parser->source[parser->offset] <= '9') ++parser->offset;
            decoded_length = parser->offset - start;
            if (decoded_length == 0u ||
                (decoded_length > 1u && parser->source[start] == '0')) {
                value_error(parser, "dictionary object key requires a canonical numeric ID");
                return 0;
            }
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            key_is_dictionary_ref = 1;
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding dictionary key");
                return 0;
            }
        } else {
            const size_t start = parser->offset;
            if (start >= parser->length ||
                !ascii_ident_start(parser->source[start])) {
                value_error(parser, "object key must be quoted, a bare identifier or a dictionary reference");
                return 0;
            }
            ++parser->offset;
            while (parser->offset < parser->length &&
                   ascii_ident_more(parser->source[parser->offset]))
                ++parser->offset;
            decoded_length = parser->offset - start;
            decoded_key = copy_bytes((const char *)parser->source + start,
                                     decoded_length);
            if (decoded_key == NULL) {
                value_error(parser, "out of memory while decoding object key");
                return 0;
            }
        }

        if (object_has_key(parser->value, object,
                           decoded_key, decoded_length,
                           key_is_dictionary_ref)) {
            free(decoded_key);
            value_error(parser, "duplicate object key in HARW value");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset >= parser->length ||
            parser->source[parser->offset] != ':') {
            free(decoded_key);
            value_error(parser, "expected ':' after HARW object key");
            return 0;
        }
        ++parser->offset;

        uint32_t child;
        const int parsed = parse_value_node(parser, object,
            decoded_key, decoded_length, depth + 1u, &child);
        free(decoded_key);
        if (!parsed) return 0;

        skip_trivia(parser);
        if (parser->offset >= parser->length) {
            value_error(parser, "unterminated HARW object");
            return 0;
        }
        const unsigned char delimiter = parser->source[parser->offset++];
        if (delimiter == '}') break;
        if (delimiter != ',') {
            value_error(parser, "expected ',' or '}' in HARW object");
            return 0;
        }
        skip_trivia(parser);
        if (parser->offset < parser->length &&
            parser->source[parser->offset] == '}') {
            value_error(parser, "trailing commas are not allowed in HARW objects");
            return 0;
        }
    }

    *out_index = object;
    return 1;
}

static int type_name_valid(const unsigned char *text, size_t length)
{
    static const char *const names[] = {
        "i8", "u8", "i16", "u16", "i32", "u32", "i64", "u64",
        "f32", "f64", "dec", "bytes", "uuid", "time", "duration", "ref"
    };
    for (size_t i = 0u; i < sizeof names / sizeof names[0]; ++i)
        if (strlen(names[i]) == length &&
            memcmp(text, names[i], length) == 0) return 1;
    return 0;
}

static int parse_typed(HarwValueParser *parser, uint32_t parent,
                       const char *key, size_t key_length,
                       unsigned depth, uint32_t *out_index)
{
    const size_t start = parser->offset;
    ++parser->offset;
    while (parser->offset < parser->length &&
           ascii_ident_more(parser->source[parser->offset])) ++parser->offset;
    const size_t name_length = parser->offset - start;
    if (!type_name_valid(parser->source + start, name_length)) {
        value_error(parser, "unknown HARW typed constructor");
        return 0;
    }
    const char *name = (const char *)parser->source + start;

    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != '(') {
        value_error(parser, "typed constructor requires '('");
        return 0;
    }
    ++parser->offset;

    uint32_t typed;
    if (!append_node(parser, REAPER_HARW_VALUE_TYPED, parent,
                     key, key_length, name, name_length, 0, &typed)) return 0;
    uint32_t argument;
    if (!parse_value_node(parser, typed, NULL, 0u,
                          depth + 1u, &argument)) return 0;
    skip_trivia(parser);
    if (parser->offset >= parser->length ||
        parser->source[parser->offset] != ')') {
        value_error(parser, "typed constructor requires exactly one argument");
        return 0;
    }
    ++parser->offset;
    if (!typed_constructor_valid(parser->value, typed)) {
        value_error(parser, "typed constructor argument violates its type contract");
        return 0;
    }
    *out_index = typed;
    return 1;
}

static int parse_dictionary_ref(HarwValueParser *parser, uint32_t parent,
                                const char *key, size_t key_length,
                                uint32_t *out_index)
{
    ++parser->offset;
    const size_t start = parser->offset;
    while (parser->offset < parser->length &&
           parser->source[parser->offset] >= '0' &&
           parser->source[parser->offset] <= '9') ++parser->offset;
    const size_t length = parser->offset - start;
    if (length == 0u ||
        (length > 1u && parser->source[start] == '0')) {
        value_error(parser, "dictionary reference requires a canonical numeric ID");
        return 0;
    }
    if (parser->offset < parser->length &&
        !value_delimiter(parser->source[parser->offset])) {
        value_error(parser, "invalid character after dictionary reference");
        return 0;
    }
    return append_node(parser, REAPER_HARW_VALUE_DICTIONARY_REF,
                       parent, key, key_length,
                       (const char *)parser->source + start, length,
                       0, out_index);
}

static int literal_matches(HarwValueParser *parser, const char *literal,
                           size_t length)
{
    if (length > parser->length - parser->offset ||
        memcmp(parser->source + parser->offset, literal, length) != 0)
        return 0;
    if (parser->offset + length < parser->length &&
        !value_delimiter(parser->source[parser->offset + length])) return 0;
    parser->offset += length;
    return 1;
}

static int parse_value_node(HarwValueParser *parser, uint32_t parent,
                            const char *key, size_t key_length,
                            unsigned depth, uint32_t *out_index)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH) {
        value_error(parser, "HARW value nesting limit exceeded");
        return 0;
    }
    skip_trivia(parser);
    if (parser->offset >= parser->length) {
        value_error(parser, "expected a HARW value");
        return 0;
    }

    const unsigned char first = parser->source[parser->offset];
    if (first == '{') return parse_object(parser, parent, key, key_length,
                                          depth, out_index);
    if (first == '[') return parse_array(parser, parent, key, key_length,
                                         depth, out_index);
    if (first == '"') {
        char *text = NULL;
        size_t text_length = 0u;
        if (!parse_string(parser, &text, &text_length)) return 0;
        const int result = append_node(parser, REAPER_HARW_VALUE_STRING,
            parent, key, key_length, text, text_length, 0, out_index);
        free(text);
        return result;
    }
    if (first == '$') return parse_dictionary_ref(parser, parent, key,
                                                   key_length, out_index);
    if (first == '-' || (first >= '0' && first <= '9')) {
        size_t start;
        size_t length;
        if (!parse_number_slice(parser, &start, &length)) return 0;
        return append_node(parser, REAPER_HARW_VALUE_NUMBER, parent,
            key, key_length, (const char *)parser->source + start, length,
            0, out_index);
    }
    if (first == 't' && literal_matches(parser, "true", 4u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 1, out_index);
    if (first == 'f' && literal_matches(parser, "false", 5u))
        return append_node(parser, REAPER_HARW_VALUE_BOOLEAN, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (first == 'n' && literal_matches(parser, "null", 4u))
        return append_node(parser, REAPER_HARW_VALUE_NULL, parent,
                           key, key_length, NULL, 0u, 0, out_index);
    if (ascii_ident_start(first))
        return parse_typed(parser, parent, key, key_length, depth, out_index);

    value_error(parser, "unexpected byte while parsing HARW value");
    return 0;
}

int reaper_harw_value_parse(const void *source, size_t source_length,
                            ReaperHarwValue *out,
                            ReaperHarwValueError *error)
{
    if (out == NULL) return 0;
    memset(out, 0, sizeof *out);
    out->root = REAPER_HARW_VALUE_NO_NODE;
    if (error != NULL) memset(error, 0, sizeof *error);

    if (source == NULL || source_length == 0u ||
        source_length > REAPER_HARW_VALUE_MAX_BYTES) {
        if (error != NULL) {
            error->code = 1;
            (void)snprintf(error->message, sizeof error->message,
                source_length > REAPER_HARW_VALUE_MAX_BYTES
                    ? "HARW value exceeds the 16 MiB input limit"
                    : "HARW source and non-empty input are required");
        }
        return 0;
    }

    const unsigned char *bytes = (const unsigned char *)source;
    size_t bad_offset = 0u;
    if (!utf8_validate(bytes, source_length, &bad_offset)) {
        if (error != NULL) {
            error->code = 1;
            error->byte_offset = bad_offset;
            error->line = 1u;
            error->column = bad_offset + 1u;
            (void)snprintf(error->message, sizeof error->message,
                           "HARW value contains invalid UTF-8 or raw NUL");
        }
        return 0;
    }

    HarwValueParser parser = {
        .source = bytes,
        .length = source_length,
        .offset = 0u,
        .value = out,
        .error = error,
        .failed = 0
    };
    uint32_t root;
    if (!parse_value_node(&parser, REAPER_HARW_VALUE_NO_NODE,
                          NULL, 0u, 0u, &root)) {
        reaper_harw_value_free(out);
        return 0;
    }
    skip_trivia(&parser);
    if (parser.offset != parser.length) {
        value_error(&parser, "trailing data after HARW value");
        reaper_harw_value_free(out);
        return 0;
    }
    out->root = root;
    return 1;
}

void reaper_harw_value_free(ReaperHarwValue *value)
{
    if (value == NULL) return;
    for (size_t i = 0u; i < value->length; ++i) {
        free(value->nodes[i].key);
        free(value->nodes[i].text);
    }
    free(value->nodes);
    memset(value, 0, sizeof *value);
    value->root = REAPER_HARW_VALUE_NO_NODE;
}

const char *reaper_harw_value_kind_name(ReaperHarwValueKind kind)
{
    switch (kind) {
        case REAPER_HARW_VALUE_NULL: return "null";
        case REAPER_HARW_VALUE_BOOLEAN: return "boolean";
        case REAPER_HARW_VALUE_NUMBER: return "number";
        case REAPER_HARW_VALUE_STRING: return "string";
        case REAPER_HARW_VALUE_ARRAY: return "array";
        case REAPER_HARW_VALUE_OBJECT: return "object";
        case REAPER_HARW_VALUE_TYPED: return "typed";
        case REAPER_HARW_VALUE_DICTIONARY_REF: return "dictionary_ref";
        default: return "invalid";
    }
}

static int write_bytes(FILE *output, const char *bytes, size_t length)
{
    return length == 0u || fwrite(bytes, 1u, length, output) == length;
}

static int write_string(FILE *output, const char *text, size_t length)
{
    static const char hex[] = "0123456789abcdef";
    if (fputc('"', output) == EOF) return 0;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char c = (unsigned char)text[i];
        switch (c) {
            case '"': if (fputs("\\\"", output) == EOF) return 0; break;
            case '\\': if (fputs("\\\\", output) == EOF) return 0; break;
            case '\b': if (fputs("\\b", output) == EOF) return 0; break;
            case '\f': if (fputs("\\f", output) == EOF) return 0; break;
            case '\n': if (fputs("\\n", output) == EOF) return 0; break;
            case '\r': if (fputs("\\r", output) == EOF) return 0; break;
            case '\t': if (fputs("\\t", output) == EOF) return 0; break;
            default:
                if (c < 0x20u) {
                    if (fputs("\\u00", output) == EOF ||
                        fputc(hex[c >> 4u], output) == EOF ||
                        fputc(hex[c & 0x0fu], output) == EOF) return 0;
                } else if (fputc(c, output) == EOF) {
                    return 0;
                }
                break;
        }
    }
    return fputc('"', output) != EOF;
}

static int bare_key_valid(const char *key, size_t length)
{
    if (length == 0u || !ascii_ident_start((unsigned char)key[0])) return 0;
    for (size_t i = 1u; i < length; ++i)
        if (!ascii_ident_more((unsigned char)key[i])) return 0;
    return 1;
}

static int compare_child_keys(const void *left, const void *right)
{
    const ReaperHarwValueNode *a =
        *(const ReaperHarwValueNode *const *)left;
    const ReaperHarwValueNode *b =
        *(const ReaperHarwValueNode *const *)right;
    const size_t common = a->key_length < b->key_length
        ? a->key_length : b->key_length;
    const int order = common == 0u ? 0 : memcmp(a->key, b->key, common);
    if (order != 0) return order;
    if (a->key_length < b->key_length) return -1;
    if (a->key_length > b->key_length) return 1;
    return 0;
}

static int validate_tree_node(const ReaperHarwValue *value,
                              uint32_t index, unsigned depth,
                              unsigned char *visited)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length || visited[index] != 0u) return 0;
    visited[index] = 1u;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind <= REAPER_HARW_VALUE_INVALID ||
        node->kind > REAPER_HARW_VALUE_DICTIONARY_REF) return 0;

    if ((node->kind == REAPER_HARW_VALUE_NUMBER ||
         node->kind == REAPER_HARW_VALUE_STRING ||
         node->kind == REAPER_HARW_VALUE_TYPED ||
         node->kind == REAPER_HARW_VALUE_DICTIONARY_REF) &&
        node->text == NULL) return 0;

    if (node->kind == REAPER_HARW_VALUE_ARRAY ||
        node->kind == REAPER_HARW_VALUE_OBJECT ||
        node->kind == REAPER_HARW_VALUE_TYPED) {
        if ((node->child_count == 0u) !=
            (node->first_child == REAPER_HARW_VALUE_NO_NODE)) return 0;
        uint32_t child = node->first_child;
        uint32_t last = REAPER_HARW_VALUE_NO_NODE;
        for (uint32_t i = 0u; i < node->child_count; ++i) {
            if ((size_t)child >= value->length) return 0;
            const ReaperHarwValueNode *field = &value->nodes[child];
            if (node->kind == REAPER_HARW_VALUE_OBJECT) {
                if (field->key == NULL) return 0;
                uint32_t previous = node->first_child;
                for (uint32_t j = 0u; j < i; ++j) {
                    if (previous == REAPER_HARW_VALUE_NO_NODE ||
                        (size_t)previous >= value->length) return 0;
                    const ReaperHarwValueNode *other = &value->nodes[previous];
                    if (other->key == NULL) return 0;
                    if (other->key_length == field->key_length &&
                        (field->key_length == 0u ||
                         memcmp(other->key, field->key, field->key_length) == 0))
                        return 0;
                    previous = other->next_sibling;
                }
            } else if (field->key != NULL) {
                return 0;
            }
            if (!validate_tree_node(value, child, depth + 1u, visited))
                return 0;
            last = child;
            child = field->next_sibling;
        }
        if (child != REAPER_HARW_VALUE_NO_NODE || last != node->last_child)
            return 0;
        if (node->kind == REAPER_HARW_VALUE_TYPED &&
            !typed_constructor_valid(value, index)) return 0;
    } else if (node->child_count != 0u ||
               node->first_child != REAPER_HARW_VALUE_NO_NODE ||
               node->last_child != REAPER_HARW_VALUE_NO_NODE) {
        return 0;
    }
    return 1;
}

static int validate_tree(const ReaperHarwValue *value)
{
    if (value == NULL || value->nodes == NULL || value->length == 0u ||
        value->length > REAPER_HARW_VALUE_MAX_NODES ||
        value->root >= value->length ||
        value->nodes[value->root].key != NULL ||
        value->nodes[value->root].next_sibling != REAPER_HARW_VALUE_NO_NODE)
        return 0;
    unsigned char *visited = (unsigned char *)calloc(value->length, 1u);
    if (visited == NULL) return 0;
    const int valid = validate_tree_node(value, value->root, 0u, visited);
    if (valid) {
        for (size_t i = 0u; i < value->length; ++i) {
            if (visited[i] == 0u) {
                free(visited);
                return 0;
            }
        }
    }
    free(visited);
    return valid;
}

static int value_is_json_compatible(const ReaperHarwValue *value,
                                    uint32_t index, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];
    if (node->kind == REAPER_HARW_VALUE_TYPED ||
        node->kind == REAPER_HARW_VALUE_DICTIONARY_REF ||
        node->kind == REAPER_HARW_VALUE_INVALID) return 0;
    uint32_t child = node->first_child;
    for (uint32_t i = 0u; i < node->child_count; ++i) {
        if (child == REAPER_HARW_VALUE_NO_NODE ||
            (size_t)child >= value->length ||
            !value_is_json_compatible(value, child, depth + 1u)) return 0;
        child = value->nodes[child].next_sibling;
    }
    return child == REAPER_HARW_VALUE_NO_NODE;
}

static int write_value(const ReaperHarwValue *value, uint32_t index,
                       FILE *output, int json, unsigned depth)
{
    if (depth > REAPER_HARW_VALUE_MAX_DEPTH ||
        (size_t)index >= value->length) return 0;
    const ReaperHarwValueNode *node = &value->nodes[index];

    switch (node->kind) {
        case REAPER_HARW_VALUE_NULL:
            return fputs("null", output) != EOF;
        case REAPER_HARW_VALUE_BOOLEAN:
            return fputs(node->boolean_value ? "true" : "false", output) != EOF;
        case REAPER_HARW_VALUE_NUMBER:
            return write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_STRING:
            return write_string(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_DICTIONARY_REF:
            return !json && fputc('$', output) != EOF &&
                   write_bytes(output, node->text, node->text_length);
        case REAPER_HARW_VALUE_TYPED:
            if (json || !write_bytes(output, node->text, node->text_length) ||
                fputc('(', output) == EOF ||
                node->child_count != 1u ||
                !write_value(value, node->first_child, output, json,
                             depth + 1u) ||
                fputc(')', output) == EOF) return 0;
            return 1;
        case REAPER_HARW_VALUE_ARRAY: {
            if (fputc('[', output) == EOF) return 0;
            uint32_t child = node->first_child;
            for (uint32_t i = 0u; i < node->child_count; ++i) {
                if ((size_t)child >= value->length) return 0;
                if (i != 0u && fputs(",", output) == EOF) return 0;
                if (!write_value(value, child, output, json, depth + 1u))
                    return 0;
                child = value->nodes[child].next_sibling;
            }
            return child == REAPER_HARW_VALUE_NO_NODE &&
                   fputc(']', output) != EOF;
        }
        case REAPER_HARW_VALUE_OBJECT: {
            if (fputc('{', output) == EOF) return 0;
            const size_t count = node->child_count;
            const ReaperHarwValueNode **children = NULL;
            if (count != 0u) {
                if (count > SIZE_MAX / sizeof *children) return 0;
                children = (const ReaperHarwValueNode **)malloc(
                    count * sizeof *children);
                if (children == NULL) return 0;
            }
            uint32_t child = node->first_child;
            for (size_t i = 0u; i < count; ++i) {
                if ((size_t)child >= value->length) {
                    free(children);
                    return 0;
                }
                children[i] = &value->nodes[child];
                child = value->nodes[child].next_sibling;
            }
            if (child != REAPER_HARW_VALUE_NO_NODE) {
                free(children);
                return 0;
            }
            if (count > 1u)
                qsort(children, count, sizeof *children, compare_child_keys);
            for (size_t i = 0u; i < count; ++i) {
                if (i != 0u && fputs(",", output) == EOF) {
                    free(children);
                    return 0;
                }
                const ReaperHarwValueNode *field = children[i];
                if (json || !bare_key_valid(field->key, field->key_length)) {
                    if (!write_string(output, field->key, field->key_length)) {
                        free(children);
                        return 0;
                    }
                } else if (!write_bytes(output, field->key, field->key_length)) {
                    free(children);
                    return 0;
                }
                if (fputc(':', output) == EOF) {
                    free(children);
                    return 0;
                }
                const uint32_t field_index = (uint32_t)(
                    field - value->nodes);
                if (!write_value(value, field_index, output, json, depth + 1u)) {
                    free(children);
                    return 0;
                }
            }
            free(children);
            return fputc('}', output) != EOF;
        }
        default:
            return 0;
    }
}

int reaper_harw_value_write_harw(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value)) return 0;
    return write_value(value, value->root, output, 0, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}

int reaper_harw_value_write_json(const ReaperHarwValue *value, FILE *output)
{
    if (value == NULL || output == NULL || !validate_tree(value) ||
        !value_is_json_compatible(value, value->root, 0u)) return 0;
    return write_value(value, value->root, output, 1, 0u) &&
           fputc('\n', output) != EOF && !ferror(output);
}
