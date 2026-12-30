#include "assistant_guard.h"

#include <stdint.h>
#include <string.h>

static int ascii_lower(int value) {
    if (value >= 'A' && value <= 'Z') {
        return value + ('a' - 'A');
    }
    return value;
}

static int word_at(const char *input,
                   size_t input_size,
                   size_t offset,
                   const char *word) {
    size_t index = 0u;

    while (word[index] != '\0') {
        if (offset + index >= input_size ||
            ascii_lower((unsigned char)input[offset + index]) !=
                ascii_lower((unsigned char)word[index])) {
            return 0;
        }
        index++;
    }
    return 1;
}

static int is_word_char(char value) {
    const unsigned char byte = (unsigned char)value;
    return (byte >= 'a' && byte <= 'z') ||
           (byte >= 'A' && byte <= 'Z') ||
           (byte >= '0' && byte <= '9') ||
           value == '_' || value == '-';
}

static int is_value_end(char value) {
    return value == '"' || value == '\'' || value == ',' ||
           value == '}' || value == ']' || value == '\n' ||
           value == '\r' || value == ' ' || value == '\t';
}

static int ranges_overlap(const void *left,
                           size_t left_size,
                           const void *right,
                           size_t right_size) {
    uintptr_t left_start;
    uintptr_t right_start;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_size == 0u || right_size == 0u) {
        return 0;
    }
    if (left == NULL || right == NULL) {
        return 1;
    }

    left_start = (uintptr_t)left;
    right_start = (uintptr_t)right;
    if ((uintmax_t)left_size > (uintmax_t)(UINTPTR_MAX - left_start) ||
        (uintmax_t)right_size > (uintmax_t)(UINTPTR_MAX - right_start)) {
        return 1;
    }

    left_end = left_start + (uintptr_t)left_size;
    right_end = right_start + (uintptr_t)right_size;
    return left_start < right_end && right_start < left_end;
}

static int append_bytes(char *output,
                        size_t capacity,
                        size_t *used,
                        const char *bytes,
                        size_t count) {
    if (*used >= capacity || count > capacity - *used - 1u) {
        return -3;
    }

    memcpy(output + *used, bytes, count);
    *used += count;
    output[*used] = '\0';
    return 0;
}

static int append_redacted(char *output,
                           size_t capacity,
                           size_t *used) {
    static const char marker[] = "[REDACTED]";
    return append_bytes(output, capacity, used, marker,
                        sizeof(marker) - 1u);
}

static int token_prefix_at(const char *input,
                           size_t input_size,
                           size_t offset,
                           size_t *prefix_size) {
    static const char *const prefixes[] = {
        "github_pat_", "ghp_", "gho_", "ghu_", "ghs_", "ghr_",
        "sk-proj-", "sk-", "xoxb-", "xoxp-"
    };
    size_t index;

    for (index = 0u; index < sizeof(prefixes) / sizeof(prefixes[0]); index++) {
        const size_t length = strlen(prefixes[index]);
        if (word_at(input, input_size, offset, prefixes[index])) {
            *prefix_size = length;
            return 1;
        }
    }
    return 0;
}

static int sensitive_key_at(const char *input,
                            size_t input_size,
                            size_t offset,
                            size_t *key_end) {
    static const char *const keys[] = {
        "authorization", "api_key", "api-key", "x-api-key", "x_api_key",
        "openai_api_key", "github_token", "gh_token", "access_token",
        "refresh_token", "token", "password", "secret", "private_key",
        "private-key", "gh_app_private_key", "client_secret",
        "aws_secret_access_key", "aws_session_token", "cookie", "set-cookie"
    };
    size_t key_start = offset;
    size_t index;
    size_t after;

    if (offset < input_size && input[offset] == '"') {
        key_start++;
    }
    if (offset > 0u && is_word_char(input[offset - 1u])) {
        return 0;
    }

    for (index = 0u; index < sizeof(keys) / sizeof(keys[0]); index++) {
        const size_t length = strlen(keys[index]);
        if (!word_at(input, input_size, key_start, keys[index])) {
            continue;
        }
        after = key_start + length;
        if (after < input_size && input[after] == '"') {
            after++;
        }
        while (after < input_size &&
               (input[after] == ' ' || input[after] == '\t')) {
            after++;
        }
        if (after < input_size &&
            (input[after] == ':' || input[after] == '=')) {
            *key_end = after + 1u;
            return 1;
        }
    }
    return 0;
}

static size_t value_end_at(const char *input,
                           size_t input_size,
                           size_t offset) {
    size_t end = offset;

    while (end < input_size &&
           (input[end] == ' ' || input[end] == '\t')) {
        end++;
    }

    if (end < input_size &&
        (input[end] == '"' || input[end] == '\'')) {
        const char quote = input[end++];
        while (end < input_size && input[end] != quote) {
            end++;
        }
        if (end < input_size) {
            end++;
        }
        return end;
    }

    while (end < input_size &&
           input[end] != ',' && input[end] != '}' &&
           input[end] != ']' && input[end] != '\n' &&
           input[end] != '\r') {
        end++;
    }
    while (end > offset &&
           (input[end - 1u] == ' ' || input[end - 1u] == '\t')) {
        end--;
    }
    return end;
}

int assistant_guard_sanitize(const char *input,
                             size_t input_size,
                             char *output,
                             size_t output_capacity,
                             size_t *output_size) {
    size_t index = 0u;
    size_t used = 0u;

    if (input == NULL || output == NULL || output_size == NULL ||
        output_capacity == 0u) {
        return -1;
    }
    *output_size = 0u;
    if (input_size > ASSISTANT_GUARD_MAX_INPUT) {
        return -2;
    }
    if (ranges_overlap(input, input_size, output, output_capacity)) {
        return -1;
    }

    output[0] = '\0';

    while (index < input_size) {
        size_t prefix_size = 0u;
        size_t key_end = 0u;
        int result;

        if (token_prefix_at(input, input_size, index, &prefix_size)) {
            index += prefix_size;
            while (index < input_size && is_word_char(input[index])) {
                index++;
            }
            result = append_redacted(output, output_capacity, &used);
            if (result != 0) return result;
            continue;
        }

        if (word_at(input, input_size, index, "bearer ") ||
            word_at(input, input_size, index, "bearer\t")) {
            index += 7u;
            while (index < input_size && !is_value_end(input[index])) {
                index++;
            }
            result = append_redacted(output, output_capacity, &used);
            if (result != 0) return result;
            continue;
        }

        if (sensitive_key_at(input, input_size, index, &key_end)) {
            size_t value_end = value_end_at(input, input_size, key_end);
            result = append_bytes(output, output_capacity, &used,
                                  input + index, key_end - index);
            if (result != 0) return result;
            result = append_redacted(output, output_capacity, &used);
            if (result != 0) return result;
            index = value_end;
            continue;
        }

        if ((unsigned char)input[index] < 0x20u &&
            input[index] != '\n' && input[index] != '\r' &&
            input[index] != '\t') {
            index++;
            continue;
        }

        result = append_bytes(output, output_capacity, &used,
                              input + index, 1u);
        if (result != 0) return result;
        index++;
    }

    *output_size = used;
    return 0;
}
