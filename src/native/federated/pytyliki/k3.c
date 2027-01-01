/*
 * Copyright 2026 Ivan-VHS
 * K3 semantics adapted from Ivan-VHS/Kaskad revision
 * 4bdd61024e8f719222d1cda4651294b9e16c23ec.
 * This bounded C11 rewrite replaces arbitrary-precision integers with
 * checked signed-int64 arithmetic and fixed-size caller-owned buffers.
 * Modified file redistributed under Apache-2.0; see licenses/Kaskad-APACHE-2.0.txt.
 * SPDX-License-Identifier: Apache-2.0
 */
#include "k3.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static uint64_t pl_k3_magnitude(int64_t value)
{
    if (value >= 0) return (uint64_t)value;
    return (uint64_t)(-(value + 1)) + UINT64_C(1);
}

pl_k3_status pl_k3_parse(const char *word, int64_t *value)
{
    size_t length;
    size_t end;
    size_t position;
    size_t groups = 0u;
    uint64_t magnitude = 0u;
    uint64_t limit;
    int negative = 0;
    int terminal_zero;

    if (word == NULL || value == NULL) return PL_K3_INVALID_ARGUMENT;
    for (length = 0u; length < PL_K3_WORD_CAPACITY && word[length] != '\0'; ++length) {
    }
    if (length == 0u || length >= PL_K3_WORD_CAPACITY) return PL_K3_SYNTAX;

    position = 0u;
    if (word[position] == '-') {
        negative = 1;
        ++position;
    }
    if (position == length) return PL_K3_SYNTAX;
    if (word[position] == '0' && position + 1u == length) {
        if (negative) return PL_K3_SYNTAX;
        *value = 0;
        return PL_K3_OK;
    }

    terminal_zero = word[length - 1u] == 'k';
    end = terminal_zero ? length - 1u : length;
    if (position >= end) return PL_K3_SYNTAX;

    limit = negative
        ? (uint64_t)INT64_MAX + UINT64_C(1)
        : (uint64_t)INT64_MAX;

    while (position < end) {
        size_t group_start = position;
        uint32_t group = 0u;
        size_t digits = 0u;

        while (position < end && word[position] != 'k') {
            const unsigned char character = (unsigned char)word[position];
            if (character < (unsigned char)'0' || character > (unsigned char)'9') {
                return PL_K3_SYNTAX;
            }
            if (digits >= 3u) return PL_K3_SYNTAX;
            group = group * 10u + (uint32_t)(character - (unsigned char)'0');
            ++digits;
            ++position;
        }

        if (digits == 0u) return PL_K3_SYNTAX;
        if (digits > 1u && word[group_start] == '0') return PL_K3_SYNTAX;
        if (groups == 0u && group == 0u) return PL_K3_SYNTAX;
        if (position == end && !terminal_zero && group == 0u) {
            return PL_K3_SYNTAX;
        }
        if (magnitude > (limit - (uint64_t)group) / (uint64_t)PL_K3_RADIX) {
            return PL_K3_OVERFLOW;
        }
        magnitude = magnitude * (uint64_t)PL_K3_RADIX + (uint64_t)group;
        ++groups;
        if (groups > PL_K3_MAX_GROUPS) return PL_K3_OVERFLOW;

        if (position < end) {
            ++position;
            if (position == end) return PL_K3_SYNTAX;
        }
    }

    if (terminal_zero) {
        if (groups == 0u || magnitude > limit / (uint64_t)PL_K3_RADIX) {
            return PL_K3_OVERFLOW;
        }
        magnitude *= (uint64_t)PL_K3_RADIX;
    }

    if (negative) {
        if (magnitude == (uint64_t)INT64_MAX + UINT64_C(1)) {
            *value = INT64_MIN;
        } else {
            *value = -(int64_t)magnitude;
        }
    } else {
        *value = (int64_t)magnitude;
    }
    return PL_K3_OK;
}

pl_k3_status pl_k3_format(int64_t value, char *buffer, size_t capacity)
{
    uint32_t groups[PL_K3_MAX_GROUPS];
    size_t count = 0u;
    size_t output = 0u;
    size_t index;
    uint64_t magnitude = pl_k3_magnitude(value);
    int terminal_zero;
    char encoded[PL_K3_WORD_CAPACITY];
    size_t encoded_capacity = sizeof(encoded);

    if (buffer == NULL || capacity == 0u) return PL_K3_INVALID_ARGUMENT;
    if (magnitude == 0u) {
        encoded[0] = '0';
        encoded[1] = '\0';
    } else {
        while (magnitude != 0u && count < PL_K3_MAX_GROUPS) {
            groups[count] = (uint32_t)(magnitude % (uint64_t)PL_K3_RADIX);
            magnitude /= (uint64_t)PL_K3_RADIX;
            ++count;
        }
        if (magnitude != 0u || count == 0u) return PL_K3_OVERFLOW;

        terminal_zero = groups[0] == 0u;
        if (value < 0) encoded[output++] = '-';

        for (index = count; index > (terminal_zero ? 1u : 0u); --index) {
            int written;
            if (index != count) encoded[output++] = 'k';
            written = snprintf(encoded + output, encoded_capacity - output,
                               "%" PRIu32, groups[index - 1u]);
            if (written < 0 || (size_t)written >= encoded_capacity - output) {
                return PL_K3_BUFFER_TOO_SMALL;
            }
            output += (size_t)written;
        }
        if (terminal_zero) encoded[output++] = 'k';
        if (output >= encoded_capacity) return PL_K3_BUFFER_TOO_SMALL;
        encoded[output] = '\0';
    }

    if (strlen(encoded) + 1u > capacity) return PL_K3_BUFFER_TOO_SMALL;
    memcpy(buffer, encoded, strlen(encoded) + 1u);
    return PL_K3_OK;
}

pl_k3_status pl_k3_add(int64_t left, int64_t right, int64_t *result)
{
    if (result == NULL) return PL_K3_INVALID_ARGUMENT;
    if ((right > 0 && left > INT64_MAX - right)
        || (right < 0 && left < INT64_MIN - right)) {
        return PL_K3_OVERFLOW;
    }
    *result = left + right;
    return PL_K3_OK;
}

pl_k3_status pl_k3_subtract(int64_t left, int64_t right, int64_t *result)
{
    if (result == NULL) return PL_K3_INVALID_ARGUMENT;
    if ((right < 0 && left > INT64_MAX + right)
        || (right > 0 && left < INT64_MIN + right)) {
        return PL_K3_OVERFLOW;
    }
    *result = left - right;
    return PL_K3_OK;
}

pl_k3_status pl_k3_multiply(int64_t left, int64_t right, int64_t *result)
{
    if (result == NULL) return PL_K3_INVALID_ARGUMENT;
    if (left == 0 || right == 0) {
        *result = 0;
        return PL_K3_OK;
    }
    if ((left == -1 && right == INT64_MIN)
        || (right == -1 && left == INT64_MIN)) {
        return PL_K3_OVERFLOW;
    }
    if (left > 0) {
        if (right > 0) {
            if (left > INT64_MAX / right) return PL_K3_OVERFLOW;
        } else if (right < INT64_MIN / left) {
            return PL_K3_OVERFLOW;
        }
    } else if (right > 0) {
        if (left < INT64_MIN / right) return PL_K3_OVERFLOW;
    } else if (left < INT64_MAX / right) {
        return PL_K3_OVERFLOW;
    }
    *result = left * right;
    return PL_K3_OK;
}

const char *pl_k3_status_name(pl_k3_status status)
{
    switch (status) {
    case PL_K3_OK: return "ok";
    case PL_K3_INVALID_ARGUMENT: return "invalid_argument";
    case PL_K3_SYNTAX: return "syntax";
    case PL_K3_OVERFLOW: return "overflow";
    case PL_K3_BUFFER_TOO_SMALL: return "buffer_too_small";
    default: return "unknown";
    }
}
