#include "reaper/linguistic_pragmatics.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

static int decode_utf8(const unsigned char *input, size_t remaining,
                       uint32_t *codepoint, size_t *width) {
    unsigned char first;

    if (input == NULL || codepoint == NULL || width == NULL || remaining == 0u)
        return 0;

    first = input[0];
    if (first < 0x80u) {
        *codepoint = (uint32_t)first;
        *width = 1u;
        return 1;
    }

    if (first >= 0xC2u && first <= 0xDFu) {
        if (remaining < 2u || (input[1] & 0xC0u) != 0x80u) return 0;
        *codepoint = ((uint32_t)(first & 0x1Fu) << 6u) |
                     (uint32_t)(input[1] & 0x3Fu);
        *width = 2u;
        return 1;
    }

    if (first >= 0xE0u && first <= 0xEFu) {
        uint32_t value;
        if (remaining < 3u || (input[1] & 0xC0u) != 0x80u ||
            (input[2] & 0xC0u) != 0x80u) return 0;
        value = ((uint32_t)(first & 0x0Fu) << 12u) |
                ((uint32_t)(input[1] & 0x3Fu) << 6u) |
                (uint32_t)(input[2] & 0x3Fu);
        if (value < 0x800u || (value >= 0xD800u && value <= 0xDFFFu))
            return 0;
        if (first == 0xE0u && input[1] < 0xA0u) return 0;
        if (first == 0xEDu && input[1] >= 0xA0u) return 0;
        *codepoint = value;
        *width = 3u;
        return 1;
    }

    if (first >= 0xF0u && first <= 0xF4u) {
        uint32_t value;
        if (remaining < 4u || (input[1] & 0xC0u) != 0x80u ||
            (input[2] & 0xC0u) != 0x80u ||
            (input[3] & 0xC0u) != 0x80u) return 0;
        value = ((uint32_t)(first & 0x07u) << 18u) |
                ((uint32_t)(input[1] & 0x3Fu) << 12u) |
                ((uint32_t)(input[2] & 0x3Fu) << 6u) |
                (uint32_t)(input[3] & 0x3Fu);
        if (value < 0x10000u || value > 0x10FFFFu) return 0;
        if (first == 0xF0u && input[1] < 0x90u) return 0;
        if (first == 0xF4u && input[1] >= 0x90u) return 0;
        *codepoint = value;
        *width = 4u;
        return 1;
    }

    return 0;
}

static uint32_t fold_case(uint32_t value) {
    if (value >= (uint32_t)'A' && value <= (uint32_t)'Z')
        return value + ((uint32_t)'a' - (uint32_t)'A');
    if (value >= 0x0410u && value <= 0x042Fu)
        return value + 0x20u;
    if (value == 0x0401u) return 0x0451u;
    return value;
}

static size_t encode_utf8(uint32_t value, char output[4]) {
    if (value <= 0x7Fu) {
        output[0] = (char)value;
        return 1u;
    }
    if (value <= 0x7FFu) {
        output[0] = (char)(0xC0u | (value >> 6u));
        output[1] = (char)(0x80u | (value & 0x3Fu));
        return 2u;
    }
    if (value <= 0xFFFFu) {
        output[0] = (char)(0xE0u | (value >> 12u));
        output[1] = (char)(0x80u | ((value >> 6u) & 0x3Fu));
        output[2] = (char)(0x80u | (value & 0x3Fu));
        return 3u;
    }
    output[0] = (char)(0xF0u | (value >> 18u));
    output[1] = (char)(0x80u | ((value >> 12u) & 0x3Fu));
    output[2] = (char)(0x80u | ((value >> 6u) & 0x3Fu));
    output[3] = (char)(0x80u | (value & 0x3Fu));
    return 4u;
}

static int is_token_separator(uint32_t value) {
    static const char ascii_punctuation[] = ".,;:!?()[]{}\"'-_/\\";
    if (value <= 0x20u || value == 0x7Fu || value == 0x00A0u ||
        value == 0x200Bu || value == 0xFEFFu || value == 0x3000u)
        return 1;
    if (value >= 0x2000u && value <= 0x206Fu) return 1;
    if (value <= 0x7Fu &&
        strchr(ascii_punctuation, (int)value) != NULL) return 1;
    return value == 0x00ABu || value == 0x00BBu;
}

static int token_is(const char *token, size_t length, const char *word) {
    size_t expected_length = strlen(word);
    return length == expected_length &&
           memcmp(token, word, expected_length) == 0;
}

static unsigned advance_pattern(unsigned state, const char *token,
                                size_t length) {
    int thanks = token_is(token, length, "спасибо");
    int contrast = token_is(token, length, "но");
    int first_person = token_is(token, length, "я");
    int hope = token_is(token, length, "надеюсь");
    int clause_marker = token_is(token, length, "что");
    int negative = token_is(token, length, "нет");

    if (state == 0u) return thanks ? 1u : 0u;
    if (state == 1u) {
        if (contrast) return 2u;
        return thanks ? 1u : 0u;
    }
    if (state == 2u) {
        if (hope) return 4u;
        if (first_person) return 3u;
        return thanks ? 1u : 0u;
    }
    if (state == 3u) {
        if (hope) return 4u;
        return thanks ? 1u : 0u;
    }
    if (state == 4u) {
        if (clause_marker) return 5u;
        return thanks ? 1u : 0u;
    }
    if (state == 5u) {
        if (negative) return 6u;
        return thanks ? 1u : 0u;
    }
    return 6u;
}

static int scan_phrase(const char *input, size_t length) {
    char token[32];
    size_t token_length = 0u;
    size_t offset = 0u;
    unsigned state = 0u;
    int token_overflow = 0;
    int matched = 0;

    while (offset < length) {
        uint32_t codepoint = 0u;
        size_t width = 0u;

        if (!decode_utf8((const unsigned char *)input + offset,
                         length - offset, &codepoint, &width))
            return -1;
        offset += width;

        if (is_token_separator(codepoint)) {
            if (token_length > 0u && !token_overflow) {
                state = advance_pattern(state, token, token_length);
                if (state == 6u) matched = 1;
            }
            token_length = 0u;
            token_overflow = 0;
            continue;
        }

        if (!token_overflow) {
            char encoded[4];
            size_t encoded_length = encode_utf8(fold_case(codepoint), encoded);
            if (token_length + encoded_length >= sizeof token) {
                token_overflow = 1;
            } else {
                memcpy(token + token_length, encoded, encoded_length);
                token_length += encoded_length;
            }
        }
    }

    if (token_length > 0u && !token_overflow)
        state = advance_pattern(state, token, token_length);

    return matched || state == 6u ? 1 : 0;
}

ReaperPragmaticsStatus reaper_pragmatics_analyze_ru(
    const char *utf8_text,
    ReaperPragmaticAnalysis *analysis) {
    size_t length = 0u;
    int matched;

    if (analysis == NULL) return REAPER_PRAGMATICS_STATUS_INVALID_ARGUMENT;
    memset(analysis, 0, sizeof *analysis);
    analysis->abi_version = REAPER_LINGUISTIC_PRAGMATICS_ABI_VERSION;

    if (utf8_text == NULL) return REAPER_PRAGMATICS_STATUS_INVALID_ARGUMENT;
    while (length <= REAPER_LINGUISTIC_PRAGMATICS_MAX_INPUT_BYTES &&
           utf8_text[length] != '\0') ++length;
    if (length > REAPER_LINGUISTIC_PRAGMATICS_MAX_INPUT_BYTES)
        return REAPER_PRAGMATICS_STATUS_INPUT_TOO_LONG;

    matched = scan_phrase(utf8_text, length);
    if (matched < 0) return REAPER_PRAGMATICS_STATUS_INVALID_UTF8;
    if (matched == 0) return REAPER_PRAGMATICS_STATUS_OK;

    analysis->intent = REAPER_PRAGMATICS_INTENT_POLITE_NEGATIVE_EXPECTATION;
    analysis->consent_signal = REAPER_PRAGMATICS_CONSENT_NOT_EXPRESSED;
    analysis->action_hint = REAPER_PRAGMATICS_ACTION_ASK_FOR_CONTEXT;
    analysis->evidence_flags =
        REAPER_PRAGMATICS_EVIDENCE_THANKS |
        REAPER_PRAGMATICS_EVIDENCE_CONTRAST |
        REAPER_PRAGMATICS_EVIDENCE_HOPE |
        REAPER_PRAGMATICS_EVIDENCE_CLAUSAL_NEGATION |
        REAPER_PRAGMATICS_EVIDENCE_NEGATIVE_EXPECTATION;
    analysis->context_required = 1;
    return REAPER_PRAGMATICS_STATUS_OK;
}
