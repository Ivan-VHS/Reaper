#include "reaper/format_fabric.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static ReaperFormatStatus format_fail(
    ReaperFormatError *error, ReaperFormatStatus status,
    size_t offset, const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->offset = offset;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "format operation failed");
    }
    return status;
}

static void format_clear_error(ReaperFormatError *error) {
    if (error == NULL) return;
    error->status = REAPER_FORMAT_OK;
    error->offset = 0U;
    error->message[0] = '\0';
}

static int ascii_space(uint8_t value) {
    return value == (uint8_t)' ' || value == (uint8_t)'\t' ||
           value == (uint8_t)'\n' || value == (uint8_t)'\r' ||
           value == (uint8_t)'\f' || value == (uint8_t)'\v';
}

static uint8_t ascii_lower(uint8_t value) {
    if (value >= (uint8_t)'A' && value <= (uint8_t)'Z')
        return (uint8_t)(value + ((uint8_t)'a' - (uint8_t)'A'));
    return value;
}

static int ascii_equal_n(const uint8_t *left, const char *right, size_t length) {
    size_t index;
    for (index = 0U; index < length; ++index)
        if (ascii_lower(left[index]) != ascii_lower((uint8_t)right[index])) return 0;
    return right[length] == '\0';
}

static int valid_utf8(const uint8_t *text, size_t length) {
    size_t index = 0U;
    while (index < length) {
        uint8_t first = text[index];
        if (first <= 0x7fU) {
            ++index;
        } else if (first >= 0xc2U && first <= 0xdfU) {
            if (index + 1U >= length || (text[index + 1U] & 0xc0U) != 0x80U) return 0;
            index += 2U;
        } else if (first == 0xe0U) {
            if (index + 2U >= length || text[index + 1U] < 0xa0U ||
                text[index + 1U] > 0xbfU || (text[index + 2U] & 0xc0U) != 0x80U) return 0;
            index += 3U;
        } else if ((first >= 0xe1U && first <= 0xecU) ||
                   (first >= 0xeeU && first <= 0xefU)) {
            if (index + 2U >= length || (text[index + 1U] & 0xc0U) != 0x80U ||
                (text[index + 2U] & 0xc0U) != 0x80U) return 0;
            index += 3U;
        } else if (first == 0xedU) {
            if (index + 2U >= length || text[index + 1U] < 0x80U ||
                text[index + 1U] > 0x9fU || (text[index + 2U] & 0xc0U) != 0x80U) return 0;
            index += 3U;
        } else if (first == 0xf0U) {
            if (index + 3U >= length || text[index + 1U] < 0x90U ||
                text[index + 1U] > 0xbfU || (text[index + 2U] & 0xc0U) != 0x80U ||
                (text[index + 3U] & 0xc0U) != 0x80U) return 0;
            index += 4U;
        } else if (first >= 0xf1U && first <= 0xf3U) {
            if (index + 3U >= length || (text[index + 1U] & 0xc0U) != 0x80U ||
                (text[index + 2U] & 0xc0U) != 0x80U ||
                (text[index + 3U] & 0xc0U) != 0x80U) return 0;
            index += 4U;
        } else if (first == 0xf4U) {
            if (index + 3U >= length || text[index + 1U] < 0x80U ||
                text[index + 1U] > 0x8fU || (text[index + 2U] & 0xc0U) != 0x80U ||
                (text[index + 3U] & 0xc0U) != 0x80U) return 0;
            index += 4U;
        } else return 0;
    }
    return 1;
}

/* ---------- JSON validator ---------- */

typedef struct {
    const uint8_t *source;
    size_t length;
    size_t position;
    size_t tokens;
    size_t maximum_depth;
    const ReaperFormatBudget *budget;
    ReaperFormatError *error;
} JsonParser;

static void json_space(JsonParser *parser) {
    while (parser->position < parser->length &&
           ascii_space(parser->source[parser->position])) ++parser->position;
}

static int json_token(JsonParser *parser) {
    if (parser->tokens >= parser->budget->max_tokens ||
        parser->tokens >= REAPER_JSON_HARD_MAX_TOKENS) {
        (void)format_fail(parser->error, REAPER_FORMAT_LIMIT_EXCEEDED,
                          parser->position, "JSON token budget exceeded");
        return 0;
    }
    ++parser->tokens;
    return 1;
}

static int json_hex4(JsonParser *parser, uint32_t *value) {
    size_t index;
    uint32_t result = 0U;
    if (parser->position + 4U > parser->length) return 0;
    for (index = 0U; index < 4U; ++index) {
        uint8_t digit = parser->source[parser->position + index];
        result <<= 4U;
        if (digit >= (uint8_t)'0' && digit <= (uint8_t)'9')
            result |= (uint32_t)(digit - (uint8_t)'0');
        else if (digit >= (uint8_t)'a' && digit <= (uint8_t)'f')
            result |= (uint32_t)(digit - (uint8_t)'a' + 10U);
        else if (digit >= (uint8_t)'A' && digit <= (uint8_t)'F')
            result |= (uint32_t)(digit - (uint8_t)'A' + 10U);
        else return 0;
    }
    parser->position += 4U;
    *value = result;
    return 1;
}

static int json_string(JsonParser *parser) {
    if (parser->position >= parser->length ||
        parser->source[parser->position] != (uint8_t)'"') return 0;
    ++parser->position;
    while (parser->position < parser->length) {
        uint8_t value = parser->source[parser->position];
        if (value == (uint8_t)'"') {
            ++parser->position;
            return 1;
        }
        if (value < 0x20U) return 0;
        if (value == (uint8_t)'\\') {
            uint8_t escape;
            uint32_t codepoint;
            ++parser->position;
            if (parser->position >= parser->length) return 0;
            escape = parser->source[parser->position++];
            if (escape == (uint8_t)'u') {
                if (!json_hex4(parser, &codepoint)) return 0;
                if (codepoint >= 0xd800U && codepoint <= 0xdbffU) {
                    uint32_t low;
                    if (parser->position + 2U > parser->length ||
                        parser->source[parser->position] != (uint8_t)'\\' ||
                        parser->source[parser->position + 1U] != (uint8_t)'u') return 0;
                    parser->position += 2U;
                    if (!json_hex4(parser, &low) || low < 0xdc00U || low > 0xdfffU) return 0;
                } else if (codepoint >= 0xdc00U && codepoint <= 0xdfffU) return 0;
            } else if (escape != (uint8_t)'"' && escape != (uint8_t)'\\' &&
                       escape != (uint8_t)'/' && escape != (uint8_t)'b' &&
                       escape != (uint8_t)'f' && escape != (uint8_t)'n' &&
                       escape != (uint8_t)'r' && escape != (uint8_t)'t') return 0;
        } else if (value < 0x80U) {
            ++parser->position;
        } else {
            size_t start = parser->position;
            size_t remaining = parser->length - start;
            size_t sequence = (value >= 0xc2U && value <= 0xdfU) ? 2U :
                              (value >= 0xe0U && value <= 0xefU) ? 3U :
                              (value >= 0xf0U && value <= 0xf4U) ? 4U : 0U;
            if (sequence == 0U || sequence > remaining ||
                !valid_utf8(parser->source + start, sequence)) return 0;
            parser->position += sequence;
        }
    }
    return 0;
}

static int json_number(JsonParser *parser) {
    size_t start = parser->position;
    const uint8_t *text = parser->source;
    if (parser->position < parser->length && text[parser->position] == (uint8_t)'-')
        ++parser->position;
    if (parser->position >= parser->length) return 0;
    if (text[parser->position] == (uint8_t)'0') {
        ++parser->position;
        if (parser->position < parser->length &&
            text[parser->position] >= (uint8_t)'0' &&
            text[parser->position] <= (uint8_t)'9') return 0;
    } else {
        if (text[parser->position] < (uint8_t)'1' ||
            text[parser->position] > (uint8_t)'9') return 0;
        while (parser->position < parser->length &&
               text[parser->position] >= (uint8_t)'0' &&
               text[parser->position] <= (uint8_t)'9') ++parser->position;
    }
    if (parser->position < parser->length && text[parser->position] == (uint8_t)'.') {
        ++parser->position;
        if (parser->position >= parser->length ||
            text[parser->position] < (uint8_t)'0' ||
            text[parser->position] > (uint8_t)'9') return 0;
        while (parser->position < parser->length &&
               text[parser->position] >= (uint8_t)'0' &&
               text[parser->position] <= (uint8_t)'9') ++parser->position;
    }
    if (parser->position < parser->length &&
        (text[parser->position] == (uint8_t)'e' ||
         text[parser->position] == (uint8_t)'E')) {
        ++parser->position;
        if (parser->position < parser->length &&
            (text[parser->position] == (uint8_t)'+' ||
             text[parser->position] == (uint8_t)'-')) ++parser->position;
        if (parser->position >= parser->length ||
            text[parser->position] < (uint8_t)'0' ||
            text[parser->position] > (uint8_t)'9') return 0;
        while (parser->position < parser->length &&
               text[parser->position] >= (uint8_t)'0' &&
               text[parser->position] <= (uint8_t)'9') ++parser->position;
    }
    return parser->position > start;
}

static int json_value(JsonParser *parser, size_t depth);

static int json_object(JsonParser *parser, size_t depth) {
    ++parser->position;
    json_space(parser);
    if (parser->position < parser->length &&
        parser->source[parser->position] == (uint8_t)'}') {
        ++parser->position;
        return 1;
    }
    for (;;) {
        if (!json_token(parser) || !json_string(parser)) return 0;
        json_space(parser);
        if (parser->position >= parser->length ||
            parser->source[parser->position++] != (uint8_t)':') return 0;
        json_space(parser);
        if (!json_value(parser, depth + 1U)) return 0;
        json_space(parser);
        if (parser->position >= parser->length) return 0;
        if (parser->source[parser->position] == (uint8_t)'}') {
            ++parser->position;
            return 1;
        }
        if (parser->source[parser->position++] != (uint8_t)',') return 0;
        json_space(parser);
    }
}

static int json_array(JsonParser *parser, size_t depth) {
    ++parser->position;
    json_space(parser);
    if (parser->position < parser->length &&
        parser->source[parser->position] == (uint8_t)']') {
        ++parser->position;
        return 1;
    }
    for (;;) {
        if (!json_value(parser, depth + 1U)) return 0;
        json_space(parser);
        if (parser->position >= parser->length) return 0;
        if (parser->source[parser->position] == (uint8_t)']') {
            ++parser->position;
            return 1;
        }
        if (parser->source[parser->position++] != (uint8_t)',') return 0;
        json_space(parser);
    }
}

static int json_value(JsonParser *parser, size_t depth) {
    const uint8_t *text = parser->source;
    size_t remaining;
    if (depth > parser->budget->max_depth || depth > REAPER_JSON_HARD_MAX_DEPTH) {
        (void)format_fail(parser->error, REAPER_FORMAT_LIMIT_EXCEEDED,
                          parser->position, "JSON nesting depth exceeded");
        return 0;
    }
    if (depth > parser->maximum_depth) parser->maximum_depth = depth;
    if (!json_token(parser) || parser->position >= parser->length) return 0;
    remaining = parser->length - parser->position;
    if (text[parser->position] == (uint8_t)'{') return json_object(parser, depth);
    if (text[parser->position] == (uint8_t)'[') return json_array(parser, depth);
    if (text[parser->position] == (uint8_t)'"') return json_string(parser);
    if (text[parser->position] == (uint8_t)'t' && remaining >= 4U &&
        memcmp(text + parser->position, "true", 4U) == 0) {
        parser->position += 4U;
        return 1;
    }
    if (text[parser->position] == (uint8_t)'f' && remaining >= 5U &&
        memcmp(text + parser->position, "false", 5U) == 0) {
        parser->position += 5U;
        return 1;
    }
    if (text[parser->position] == (uint8_t)'n' && remaining >= 4U &&
        memcmp(text + parser->position, "null", 4U) == 0) {
        parser->position += 4U;
        return 1;
    }
    return json_number(parser);
}

ReaperFormatStatus reaper_json_validate_v1(
    const uint8_t *source, size_t source_size,
    const ReaperFormatBudget *budget,
    ReaperFormatReport *report, ReaperFormatError *error
) {
    JsonParser parser;
    ReaperFormatError local_error;
    ReaperFormatError *effective_error = error != NULL ? error : &local_error;
    format_clear_error(effective_error);
    if (source == NULL || budget == NULL || source_size == 0U ||
        budget->max_source_bytes == 0U || budget->max_tokens == 0U ||
        budget->max_depth == 0U)
        return format_fail(effective_error, REAPER_FORMAT_INVALID_ARGUMENT, 0U,
                           "JSON source and non-zero budgets are required");
    if (source_size > budget->max_source_bytes)
        return format_fail(effective_error, REAPER_FORMAT_LIMIT_EXCEEDED, 0U,
                           "JSON source byte budget exceeded");
    if (!valid_utf8(source, source_size))
        return format_fail(effective_error, REAPER_FORMAT_SYNTAX_ERROR, 0U,
                           "JSON source is not valid UTF-8");
    (void)memset(&parser, 0, sizeof parser);
    parser.source = source;
    parser.length = source_size;
    parser.budget = budget;
    parser.error = effective_error;
    json_space(&parser);
    if (!json_value(&parser, 0U)) {
        if (effective_error->status == REAPER_FORMAT_OK)
            (void)format_fail(effective_error, REAPER_FORMAT_SYNTAX_ERROR,
                              parser.position, "invalid JSON value");
        return effective_error->status;
    }
    json_space(&parser);
    if (parser.position != parser.length)
        return format_fail(effective_error, REAPER_FORMAT_SYNTAX_ERROR,
                           parser.position, "trailing bytes after JSON value");
    if (report != NULL) {
        report->source_bytes = source_size;
        report->token_count = parser.tokens;
        report->maximum_depth = parser.maximum_depth;
        report->output_bytes = 0U;
    }
    format_clear_error(error);
    return REAPER_FORMAT_OK;
}

/* ---------- HTML safe-fragment parser and sanitizer ---------- */

typedef struct {
    char *output;
    size_t capacity;
    size_t length;
} HtmlWriter;

static int html_append(HtmlWriter *writer, const char *text, size_t length) {
    if (length > SIZE_MAX - writer->length) return 0;
    if (writer->output != NULL && length != 0U) {
        if (writer->length > writer->capacity ||
            length > writer->capacity - writer->length) return 0;
        (void)memcpy(writer->output + writer->length, text, length);
    }
    writer->length += length;
    return 1;
}

static int html_literal(HtmlWriter *writer, const char *text) {
    return html_append(writer, text, strlen(text));
}

static int html_escape_text(HtmlWriter *writer, const uint8_t *text, size_t length) {
    size_t index;
    for (index = 0U; index < length; ++index) {
        const char *replacement = NULL;
        if (text[index] == (uint8_t)'&') replacement = "&amp;";
        else if (text[index] == (uint8_t)'<') replacement = "&lt;";
        else if (text[index] == (uint8_t)'>') replacement = "&gt;";
        if (replacement != NULL) {
            if (!html_literal(writer, replacement)) return 0;
        } else if (!html_append(writer, (const char *)(text + index), 1U)) return 0;
    }
    return 1;
}

static int html_escape_attribute(HtmlWriter *writer, const uint8_t *text, size_t length) {
    size_t index;
    for (index = 0U; index < length; ++index) {
        const char *replacement = NULL;
        if (text[index] == (uint8_t)'&') replacement = "&amp;";
        else if (text[index] == (uint8_t)'<') replacement = "&lt;";
        else if (text[index] == (uint8_t)'>') replacement = "&gt;";
        else if (text[index] == (uint8_t)'"') replacement = "&quot;";
        else if (text[index] == (uint8_t)'\'') replacement = "&#39;";
        if (replacement != NULL) {
            if (!html_literal(writer, replacement)) return 0;
        } else if (!html_append(writer, (const char *)(text + index), 1U)) return 0;
    }
    return 1;
}

static int html_name_char(uint8_t value) {
    return (value >= (uint8_t)'a' && value <= (uint8_t)'z') ||
           (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
           (value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
           value == (uint8_t)'-';
}

static int html_name_allowed(const char *name) {
    static const char *const names[] = {
        "p", "strong", "em", "b", "i", "code", "pre", "ul", "ol",
        "li", "blockquote", "h1", "h2", "h3", "h4", "h5", "h6",
        "a", "br", "hr"
    };
    size_t index;
    for (index = 0U; index < sizeof names / sizeof names[0]; ++index)
        if (strcmp(name, names[index]) == 0) return 1;
    return 0;
}

static int html_void_tag(const char *name) {
    return strcmp(name, "br") == 0 || strcmp(name, "hr") == 0;
}

static int html_safe_href(const uint8_t *href, size_t length) {
    size_t index;
    int secure = length >= 8U && memcmp(href, "https://", 8U) == 0;
    int mail = length >= 7U && memcmp(href, "mailto:", 7U) == 0;
    if ((!secure && !mail) || length == (secure ? 8U : 7U)) return 0;
    for (index = 0U; index < length; ++index)
        if (href[index] <= 0x20U || href[index] == 0x7fU ||
            href[index] == (uint8_t)'<' || href[index] == (uint8_t)'>' ||
            href[index] == (uint8_t)'"' || href[index] == (uint8_t)'\'') return 0;
    return 1;
}

static ReaperFormatStatus html_fragment_pass(
    const uint8_t *source, size_t source_size, HtmlWriter *writer,
    size_t *token_count, size_t *maximum_depth, ReaperFormatError *error
) {
    char stack[REAPER_HTML_MAX_NESTING][8];
    size_t depth = 0U;
    size_t position = 0U;
    *token_count = 0U;
    *maximum_depth = 0U;
    while (position < source_size) {
        if (source[position] != (uint8_t)'<') {
            size_t start = position;
            while (position < source_size && source[position] != (uint8_t)'<') {
                uint8_t value = source[position];
                if (value == 0U || (value < 0x20U && value != (uint8_t)'\t' &&
                                    value != (uint8_t)'\n' && value != (uint8_t)'\r'))
                    return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                       "unsupported control byte in HTML text");
                ++position;
            }
            if (!html_escape_text(writer, source + start, position - start))
                return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                   "HTML output size overflow");
            continue;
        }
        {
            char name[8];
            size_t name_length = 0U;
            int closing = 0;
            int self_closing = 0;
            int href_seen = 0;
            uint8_t href[REAPER_HTML_MAX_URL_BYTES];
            size_t href_length = 0U;
            if (position + 1U < source_size && source[position + 1U] == (uint8_t)'!')
                return format_fail(error, REAPER_FORMAT_UNSUPPORTED, position,
                                   "HTML comments and declarations are outside the safe profile");
            ++position;
            if (position < source_size && source[position] == (uint8_t)'/') {
                closing = 1;
                ++position;
            }
            while (position < source_size && html_name_char(source[position])) {
                if (name_length + 1U >= sizeof name)
                    return format_fail(error, REAPER_FORMAT_UNSUPPORTED, position,
                                       "HTML element name is outside the safe profile");
                name[name_length++] = (char)ascii_lower(source[position++]);
            }
            if (name_length == 0U)
                return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                   "expected HTML element name");
            name[name_length] = '\0';
            if (!html_name_allowed(name))
                return format_fail(error, REAPER_FORMAT_UNSUPPORTED,
                                   position - name_length,
                                   "element is not in the safe HTML fragment profile");
            if (closing) {
                while (position < source_size && ascii_space(source[position])) ++position;
                if (position >= source_size || source[position++] != (uint8_t)'>' ||
                    depth == 0U || strcmp(stack[depth - 1U], name) != 0)
                    return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                       "mismatched HTML closing element");
                --depth;
                if (!html_literal(writer, "</") || !html_literal(writer, name) ||
                    !html_literal(writer, ">"))
                    return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                       "HTML output size overflow");
            } else {
                for (;;) {
                    while (position < source_size && ascii_space(source[position])) ++position;
                    if (position >= source_size)
                        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                           "unterminated HTML start element");
                    if (source[position] == (uint8_t)'>') {
                        ++position;
                        break;
                    }
                    if (source[position] == (uint8_t)'/' &&
                        position + 1U < source_size &&
                        source[position + 1U] == (uint8_t)'>') {
                        self_closing = 1;
                        position += 2U;
                        break;
                    }
                    {
                        size_t attr_start = position;
                        size_t attr_length = 0U;
                        while (position < source_size && html_name_char(source[position])) {
                            ++position;
                            ++attr_length;
                        }
                        if (attr_length == 0U || attr_length >= 16U)
                            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                               "invalid HTML attribute");
                        if (strcmp(name, "a") != 0 || attr_length != 4U ||
                            !ascii_equal_n(source + attr_start, "href", attr_length) ||
                            href_seen)
                            return format_fail(error, REAPER_FORMAT_UNSUPPORTED, attr_start,
                                               "only one href attribute is allowed on links");
                        while (position < source_size && ascii_space(source[position])) ++position;
                        if (position >= source_size || source[position++] != (uint8_t)'=')
                            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                               "HTML href attribute requires a value");
                        while (position < source_size && ascii_space(source[position])) ++position;
                        if (position >= source_size ||
                            (source[position] != (uint8_t)'"' &&
                             source[position] != (uint8_t)'\''))
                            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                                               "HTML href must be quoted");
                        {
                            uint8_t quote = source[position++];
                            size_t value_start = position;
                            while (position < source_size && source[position] != quote) ++position;
                            href_length = position - value_start;
                            if (position >= source_size || href_length == 0U ||
                                href_length >= sizeof href)
                                return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED,
                                                   value_start, "HTML href exceeds its size limit");
                            (void)memcpy(href, source + value_start, href_length);
                            ++position;
                        }
                        if (!html_safe_href(href, href_length))
                            return format_fail(error, REAPER_FORMAT_UNSUPPORTED, attr_start,
                                               "link must use an explicit https or mailto scheme");
                        href_seen = 1;
                    }
                }
                if (self_closing && !html_void_tag(name))
                    return format_fail(error, REAPER_FORMAT_UNSUPPORTED, position,
                                       "only void HTML elements may self-close");
                if (!html_literal(writer, "<") || !html_literal(writer, name))
                    return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                       "HTML output size overflow");
                if (href_seen && (!html_literal(writer, " href=\"") ||
                    !html_escape_attribute(writer, href, href_length) ||
                    !html_literal(writer, "\"")))
                    return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                       "HTML output size overflow");
                if (!html_literal(writer, ">"))
                    return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                       "HTML output size overflow");
                if (!html_void_tag(name)) {
                    if (depth >= REAPER_HTML_MAX_NESTING)
                        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, position,
                                           "HTML element nesting limit exceeded");
                    (void)snprintf(stack[depth], sizeof stack[depth], "%s", name);
                    ++depth;
                    if (depth > *maximum_depth) *maximum_depth = depth;
                }
            }
            ++*token_count;
        }
    }
    if (depth != 0U)
        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, source_size,
                           "HTML fragment has unclosed elements");
    return REAPER_FORMAT_OK;
}

ReaperFormatStatus reaper_html_sanitize_fragment_v1(
    const uint8_t *source, size_t source_size,
    char *output, size_t output_capacity, size_t *required_capacity,
    const ReaperFormatBudget *budget,
    ReaperFormatReport *report, ReaperFormatError *error
) {
    HtmlWriter measure;
    HtmlWriter render;
    size_t tokens = 0U;
    size_t maximum_depth = 0U;
    ReaperFormatStatus status;
    format_clear_error(error);
    if (source == NULL || budget == NULL || required_capacity == NULL ||
        source_size == 0U || budget->max_source_bytes == 0U ||
        budget->max_output_bytes == 0U)
        return format_fail(error, REAPER_FORMAT_INVALID_ARGUMENT, 0U,
                           "HTML source, output size and non-zero budgets are required");
    if (source_size > budget->max_source_bytes)
        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, 0U,
                           "HTML source byte budget exceeded");
    if (!valid_utf8(source, source_size))
        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, 0U,
                           "HTML source is not valid UTF-8");
    measure.output = NULL;
    measure.capacity = 0U;
    measure.length = 0U;
    status = html_fragment_pass(source, source_size, &measure, &tokens,
                                &maximum_depth, error);
    if (status != REAPER_FORMAT_OK) return status;
    if (measure.length == SIZE_MAX)
        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, source_size,
                           "HTML output size overflow");
    *required_capacity = measure.length + 1U;
    if (measure.length > budget->max_output_bytes)
        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, source_size,
                           "HTML output byte budget exceeded");
    if (output == NULL && output_capacity == 0U) {
        if (report != NULL) {
            report->source_bytes = source_size;
            report->token_count = tokens;
            report->maximum_depth = maximum_depth;
            report->output_bytes = measure.length;
        }
        format_clear_error(error);
        return REAPER_FORMAT_OK;
    }
    if (output == NULL || output_capacity < *required_capacity)
        return format_fail(error, REAPER_FORMAT_BUFFER_TOO_SMALL, 0U,
                           "HTML output buffer is too small");
    render.output = output;
    render.capacity = output_capacity - 1U;
    render.length = 0U;
    status = html_fragment_pass(source, source_size, &render, &tokens,
                                &maximum_depth, error);
    if (status != REAPER_FORMAT_OK) return status;
    output[render.length] = '\0';
    if (report != NULL) {
        report->source_bytes = source_size;
        report->token_count = tokens;
        report->maximum_depth = maximum_depth;
        report->output_bytes = render.length;
    }
    format_clear_error(error);
    return REAPER_FORMAT_OK;
}

/* ---------- Read-only SQL SELECT planner ---------- */

typedef struct {
    const uint8_t *text;
    size_t length;
    size_t position;
} SqlParser;

static void sql_space(SqlParser *parser) {
    while (parser->position < parser->length &&
           ascii_space(parser->text[parser->position])) ++parser->position;
}

static int sql_keyword(SqlParser *parser, const char *word) {
    size_t length = strlen(word);
    size_t remaining = parser->length - parser->position;
    size_t index;
    if (remaining < length || !ascii_equal_n(parser->text + parser->position, word, length))
        return 0;
    if (remaining > length) {
        uint8_t next = parser->text[parser->position + length];
        if ((next >= (uint8_t)'a' && next <= (uint8_t)'z') ||
            (next >= (uint8_t)'A' && next <= (uint8_t)'Z') ||
            (next >= (uint8_t)'0' && next <= (uint8_t)'9') ||
            next == (uint8_t)'_') return 0;
    }
    for (index = 0U; index < length; ++index) ++parser->position;
    return 1;
}

static int sql_identifier(SqlParser *parser,
                          char output[REAPER_SQL_IDENTIFIER_CAPACITY]) {
    size_t start = parser->position;
    size_t length;
    if (start >= parser->length ||
        !((parser->text[start] >= (uint8_t)'a' && parser->text[start] <= (uint8_t)'z') ||
          (parser->text[start] >= (uint8_t)'A' && parser->text[start] <= (uint8_t)'Z') ||
          parser->text[start] == (uint8_t)'_')) return 0;
    ++parser->position;
    while (parser->position < parser->length) {
        uint8_t value = parser->text[parser->position];
        if (!((value >= (uint8_t)'a' && value <= (uint8_t)'z') ||
              (value >= (uint8_t)'A' && value <= (uint8_t)'Z') ||
              (value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
              value == (uint8_t)'_')) break;
        ++parser->position;
    }
    length = parser->position - start;
    if (length >= REAPER_SQL_IDENTIFIER_CAPACITY) return 0;
    (void)memcpy(output, parser->text + start, length);
    output[length] = '\0';
    return 1;
}

static int sql_expect_keyword(SqlParser *parser, const char *word) {
    sql_space(parser);
    if (!sql_keyword(parser, word)) return 0;
    sql_space(parser);
    return 1;
}

static int sql_parse_limit(SqlParser *parser, uint64_t *limit) {
    uint64_t value = 0U;
    size_t digits = 0U;
    while (parser->position < parser->length) {
        uint8_t current = parser->text[parser->position];
        uint64_t digit;
        if (current < (uint8_t)'0' || current > (uint8_t)'9') break;
        digit = (uint64_t)(current - (uint8_t)'0');
        if (value > (UINT64_C(1000000) - digit) / UINT64_C(10)) return 0;
        value = value * UINT64_C(10) + digit;
        ++parser->position;
        ++digits;
    }
    if (digits == 0U) return 0;
    *limit = value;
    return 1;
}

ReaperFormatStatus reaper_sql_plan_select_v1(
    const uint8_t *query, size_t query_size, size_t max_source_bytes,
    ReaperSqlSelectPlan *plan, ReaperFormatError *error
) {
    SqlParser parser;
    ReaperSqlSelectPlan candidate;
    format_clear_error(error);
    if (query == NULL || plan == NULL || query_size == 0U || max_source_bytes == 0U)
        return format_fail(error, REAPER_FORMAT_INVALID_ARGUMENT, 0U,
                           "SQL query, plan and source budget are required");
    if (query_size > max_source_bytes || query_size > REAPER_SQL_MAX_QUERY_BYTES)
        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, 0U,
                           "SQL query byte budget exceeded");
    if (!valid_utf8(query, query_size))
        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, 0U,
                           "SQL query is not valid UTF-8");
    (void)memset(&candidate, 0, sizeof candidate);
    candidate.abi_version = REAPER_FORMAT_FABRIC_ABI_VERSION;
    candidate.struct_size = (uint32_t)sizeof candidate;
    parser.text = query;
    parser.length = query_size;
    parser.position = 0U;
    sql_space(&parser);
    if (!sql_expect_keyword(&parser, "select"))
        return format_fail(error, REAPER_FORMAT_UNSUPPORTED, parser.position,
                           "only a single read-only SELECT statement is supported");
    if (parser.position < parser.length &&
        parser.text[parser.position] == (uint8_t)'*') {
        candidate.select_all = 1U;
        ++parser.position;
        sql_space(&parser);
    } else {
        for (;;) {
            if (candidate.projection_count >= REAPER_SQL_MAX_COLUMNS ||
                !sql_identifier(&parser, candidate.projections[candidate.projection_count]))
                return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, parser.position,
                                   "expected a supported projection identifier");
            ++candidate.projection_count;
            sql_space(&parser);
            if (parser.position >= parser.length ||
                parser.text[parser.position] != (uint8_t)',') break;
            ++parser.position;
            sql_space(&parser);
        }
    }
    if (!sql_expect_keyword(&parser, "from") ||
        !sql_identifier(&parser, candidate.table))
        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, parser.position,
                           "SELECT requires exactly one table name after FROM");
    sql_space(&parser);
    if (sql_keyword(&parser, "where")) {
        candidate.has_where = 1U;
        sql_space(&parser);
        if (!sql_identifier(&parser, candidate.where_column))
            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, parser.position,
                               "WHERE requires a column identifier");
        sql_space(&parser);
        if (parser.position < parser.length &&
            (parser.text[parser.position] == (uint8_t)'=' ||
             parser.text[parser.position] == (uint8_t)'<' ||
             parser.text[parser.position] == (uint8_t)'>' ||
             parser.text[parser.position] == (uint8_t)'!')) {
            size_t operator_start = parser.position++;
            if (parser.position < parser.length &&
                (parser.text[parser.position] == (uint8_t)'=' ||
                 (parser.text[operator_start] == (uint8_t)'<' &&
                  parser.text[parser.position] == (uint8_t)'>'))) ++parser.position;
            if (parser.position - operator_start >= sizeof candidate.where_operator)
                return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, operator_start,
                                   "unsupported SQL comparison operator");
            (void)memcpy(candidate.where_operator, parser.text + operator_start,
                         parser.position - operator_start);
            if (strcmp(candidate.where_operator, "=") != 0 &&
                strcmp(candidate.where_operator, "!=") != 0 &&
                strcmp(candidate.where_operator, "<>") != 0 &&
                strcmp(candidate.where_operator, "<") != 0 &&
                strcmp(candidate.where_operator, "<=") != 0 &&
                strcmp(candidate.where_operator, ">") != 0 &&
                strcmp(candidate.where_operator, ">=") != 0) {
                return format_fail(error, REAPER_FORMAT_UNSUPPORTED, operator_start,
                                   "SQL comparison operator is outside the supported profile");
            }
        } else return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, parser.position,
                                  "WHERE requires a comparison operator");
        sql_space(&parser);
        if (parser.position >= parser.length ||
            parser.text[parser.position++] != (uint8_t)'?')
            return format_fail(error, REAPER_FORMAT_UNSUPPORTED, parser.position,
                               "WHERE values must use one positional parameter");
        candidate.parameter_count = 1U;
        sql_space(&parser);
    }
    if (sql_keyword(&parser, "order")) {
        candidate.has_order = 1U;
        if (!sql_expect_keyword(&parser, "by") ||
            !sql_identifier(&parser, candidate.order_column))
            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, parser.position,
                               "ORDER BY requires one column identifier");
        sql_space(&parser);
        if (sql_keyword(&parser, "desc")) candidate.order_descending = 1U;
        else (void)sql_keyword(&parser, "asc");
        sql_space(&parser);
    }
    if (sql_keyword(&parser, "limit")) {
        candidate.has_limit = 1U;
        sql_space(&parser);
        if (!sql_parse_limit(&parser, &candidate.row_limit))
            return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, parser.position,
                               "LIMIT must be an integer between 0 and 1000000");
        sql_space(&parser);
    }
    if (parser.position < parser.length &&
        parser.text[parser.position] == (uint8_t)';') {
        ++parser.position;
        sql_space(&parser);
    }
    if (parser.position != parser.length)
        return format_fail(error, REAPER_FORMAT_UNSUPPORTED, parser.position,
                           "SQL construct is outside the read-only SELECT profile");
    *plan = candidate;
    format_clear_error(error);
    return REAPER_FORMAT_OK;
}

/* ---------- Malbolge 3^10 reference virtual machine ---------- */

static const char malbolge_cipher[95] =
    "5z]&gqtyfr$(we4{WP)H-Zn,[%\\3dL+Q;>U!pJS72FhOA1CB6v^=I_0/8|jsb9m<.TVac\x60uY*MK'X~xDl}REokN:#?G\"i@";

static uint16_t malbolge_crazy(uint16_t left, uint16_t right) {
    static const uint8_t table[3][3] = {
        {1U, 0U, 0U}, {1U, 0U, 2U}, {2U, 2U, 1U}
    };
    uint32_t result = 0U;
    uint32_t place = 1U;
    unsigned int index;
    for (index = 0U; index < 10U; ++index) {
        uint32_t left_trit = (uint32_t)left % 3U;
        uint32_t right_trit = (uint32_t)right % 3U;
        result += (uint32_t)table[right_trit][left_trit] * place;
        left = (uint16_t)(left / 3U);
        right = (uint16_t)(right / 3U);
        place *= 3U;
    }
    return (uint16_t)result;
}

static uint16_t malbolge_rotate_right(uint16_t value) {
    return (uint16_t)((uint32_t)value / 3U +
                      ((uint32_t)value % 3U) * 19683U);
}

static int malbolge_opcode_valid(uint32_t opcode) {
    return opcode == 4U || opcode == 5U || opcode == 23U ||
           opcode == 39U || opcode == 40U || opcode == 62U ||
           opcode == 68U || opcode == 81U;
}

ReaperFormatStatus reaper_malbolge_load_v1(
    ReaperMalbolgeVm *vm, const uint8_t *source, size_t source_size,
    size_t max_source_bytes, ReaperFormatError *error
) {
    size_t position = 0U;
    size_t loaded = 0U;
    format_clear_error(error);
    if (vm == NULL || source == NULL || source_size == 0U || max_source_bytes == 0U)
        return format_fail(error, REAPER_FORMAT_INVALID_ARGUMENT, 0U,
                           "Malbolge VM, source and source budget are required");
    if (source_size > max_source_bytes)
        return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, 0U,
                           "Malbolge source byte budget exceeded");
    (void)memset(vm, 0, sizeof *vm);
    while (position < source_size) {
        uint8_t value = source[position];
        uint32_t opcode;
        if (ascii_space(value)) {
            ++position;
            continue;
        }
        if (value < 33U || value > 126U || loaded >= REAPER_MALBOLGE_MEMORY_WORDS)
            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                               "Malbolge source must contain printable ASCII instructions");
        opcode = ((uint32_t)value + (uint32_t)loaded) % 94U;
        if (!malbolge_opcode_valid(opcode))
            return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, position,
                               "character is not an instruction at this source address");
        vm->memory[loaded] = (uint16_t)value;
        ++loaded;
        ++position;
    }
    if (loaded < 2U)
        return format_fail(error, REAPER_FORMAT_SYNTAX_ERROR, source_size,
                           "Malbolge source requires at least two instruction cells");
    for (position = loaded; position < REAPER_MALBOLGE_MEMORY_WORDS; ++position)
        vm->memory[position] = malbolge_crazy(vm->memory[position - 1U],
                                              vm->memory[position - 2U]);
    vm->loaded = 1U;
    format_clear_error(error);
    return REAPER_FORMAT_OK;
}

ReaperFormatStatus reaper_malbolge_run_v1(
    ReaperMalbolgeVm *vm, const ReaperMalbolgeIo *io,
    const ReaperMalbolgeBudget *budget,
    size_t *output_bytes, ReaperFormatError *error
) {
    uint64_t executed = 0U;
    size_t written = 0U;
    format_clear_error(error);
    if (vm == NULL || budget == NULL || output_bytes == NULL ||
        vm->loaded == 0U || budget->max_steps == 0U)
        return format_fail(error, REAPER_FORMAT_INVALID_ARGUMENT, 0U,
                           "loaded Malbolge VM and non-zero step budget are required");
    *output_bytes = 0U;
    if (vm->halted != 0U) return REAPER_FORMAT_OK;
    if (vm->steps >= budget->max_steps)
        return format_fail(error, REAPER_FORMAT_STEP_LIMIT, (size_t)vm->code_pointer,
                           "Malbolge cumulative VM step budget is exhausted");
    while (executed < budget->max_steps - vm->steps) {
        uint32_t current = (uint32_t)vm->code_pointer;
        uint32_t opcode = ((uint32_t)vm->memory[current] + current) % 94U;
        int halt = 0;
        switch (opcode) {
            case 4U:
                vm->code_pointer = vm->memory[vm->data_pointer];
                break;
            case 5U:
                if (written >= budget->max_output_bytes) {
                    *output_bytes = written;
                    return format_fail(error, REAPER_FORMAT_LIMIT_EXCEEDED, current,
                                       "Malbolge output byte budget exceeded");
                }
                if (io == NULL || io->write_byte == NULL ||
                    io->write_byte(io->context,
                                   (uint8_t)(vm->accumulator % 256U)) != 0) {
                    *output_bytes = written;
                    return format_fail(error, REAPER_FORMAT_CALLBACK_FAILED, current,
                                       "Malbolge output callback failed or is unavailable");
                }
                ++written;
                break;
            case 23U: {
                uint8_t value = 0U;
                int read_status = io != NULL && io->read_byte != NULL
                    ? io->read_byte(io->context, &value) : 1;
                if (read_status < 0) {
                    *output_bytes = written;
                    return format_fail(error, REAPER_FORMAT_CALLBACK_FAILED, current,
                                       "Malbolge input callback failed");
                }
                vm->accumulator = read_status == 0 ? (uint16_t)value :
                    (uint16_t)REAPER_MALBOLGE_WORD_MAX;
                break;
            }
            case 39U:
                vm->accumulator = malbolge_rotate_right(vm->memory[vm->data_pointer]);
                vm->memory[vm->data_pointer] = vm->accumulator;
                break;
            case 40U:
                vm->data_pointer = vm->memory[vm->data_pointer];
                break;
            case 62U:
                vm->accumulator = malbolge_crazy(vm->accumulator,
                                                 vm->memory[vm->data_pointer]);
                vm->memory[vm->data_pointer] = vm->accumulator;
                break;
            case 68U:
                break;
            case 81U:
                halt = 1;
                vm->halted = 1U;
                break;
            default:
                break; /* Encrypted cells may decode to a no-op. */
        }
        ++executed;
        if (vm->steps != UINT64_MAX) ++vm->steps;
        if (halt) {
            *output_bytes = written;
            return REAPER_FORMAT_OK;
        }
        if (vm->memory[vm->code_pointer] >= 33U &&
            vm->memory[vm->code_pointer] <= 126U)
            vm->memory[vm->code_pointer] =
                (uint16_t)(uint8_t)malbolge_cipher[vm->memory[vm->code_pointer] - 33U];
        vm->code_pointer = (uint16_t)(((uint32_t)vm->code_pointer + 1U) %
                                      REAPER_MALBOLGE_MEMORY_WORDS);
        vm->data_pointer = (uint16_t)(((uint32_t)vm->data_pointer + 1U) %
                                      REAPER_MALBOLGE_MEMORY_WORDS);
    }
    *output_bytes = written;
    return format_fail(error, REAPER_FORMAT_STEP_LIMIT, (size_t)vm->code_pointer,
                       "Malbolge execution step budget exhausted before halt");
}

const char *reaper_format_status_name(ReaperFormatStatus status) {
    switch (status) {
        case REAPER_FORMAT_OK: return "ok";
        case REAPER_FORMAT_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_FORMAT_LIMIT_EXCEEDED: return "limit-exceeded";
        case REAPER_FORMAT_SYNTAX_ERROR: return "syntax-error";
        case REAPER_FORMAT_UNSUPPORTED: return "unsupported";
        case REAPER_FORMAT_BUFFER_TOO_SMALL: return "buffer-too-small";
        case REAPER_FORMAT_CALLBACK_FAILED: return "callback-failed";
        case REAPER_FORMAT_STEP_LIMIT: return "step-limit";
        case REAPER_FORMAT_NOT_HALTED: return "not-halted";
        default: return "unknown";
    }
}
