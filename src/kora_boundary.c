#include "reaper/kora_boundary.h"

static int is_ascii_letter(unsigned char value) {
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z');
}

static char ascii_lower(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return (char)value;
}

ReaperKoraStatus reaper_kora_boundary_signature(
    const char *left_word,
    size_t left_length,
    const char *right_word,
    size_t right_length,
    char output[5]
) {
    size_t index;
    size_t left_start;

    if (output == NULL) {
        return REAPER_KORA_INVALID_ARGUMENT;
    }
    output[0] = '\0';

    if (left_word == NULL || right_word == NULL ||
        left_length < 2U || right_length < 2U) {
        return REAPER_KORA_INVALID_ARGUMENT;
    }

    left_start = left_length - 2U;
    for (index = 0U; index < 2U; ++index) {
        unsigned char left = (unsigned char)left_word[left_start + index];
        unsigned char right = (unsigned char)right_word[index];
        if (!is_ascii_letter(left) || !is_ascii_letter(right)) {
            return REAPER_KORA_UNSUPPORTED_CHARACTER;
        }
        output[index] = ascii_lower(left);
        output[index + 2U] = ascii_lower(right);
    }

    output[4] = '\0';
    return REAPER_KORA_OK;
}
