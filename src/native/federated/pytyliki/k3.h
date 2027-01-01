/*
 * Copyright 2026 Ivan-VHS
 * K3 semantics adapted from Ivan-VHS/Kaskad revision
 * 4bdd61024e8f719222d1cda4651294b9e16c23ec.
 * This bounded C11 rewrite replaces arbitrary-precision integers with
 * checked signed-int64 arithmetic and fixed-size caller-owned buffers.
 * Modified file redistributed under Apache-2.0; see licenses/Kaskad-APACHE-2.0.txt.
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef PYTYLIKI_K3_H
#define PYTYLIKI_K3_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_K3_RADIX UINT32_C(1000)
#define PL_K3_WORD_CAPACITY 64u
#define PL_K3_MAX_GROUPS 7u

typedef enum pl_k3_status {
    PL_K3_OK = 0,
    PL_K3_INVALID_ARGUMENT = -1,
    PL_K3_SYNTAX = -2,
    PL_K3_OVERFLOW = -3,
    PL_K3_BUFFER_TOO_SMALL = -4
} pl_k3_status;

/* Strict canonical K3 integer parsing; the value domain is signed int64. */
pl_k3_status pl_k3_parse(const char *word, int64_t *value);

/* Encode a signed int64 as its unique strict canonical K3 word. */
pl_k3_status pl_k3_format(int64_t value, char *buffer, size_t capacity);

/* Checked signed arithmetic; output is written only when the operation succeeds. */
pl_k3_status pl_k3_add(int64_t left, int64_t right, int64_t *result);
pl_k3_status pl_k3_subtract(int64_t left, int64_t right, int64_t *result);
pl_k3_status pl_k3_multiply(int64_t left, int64_t right, int64_t *result);

const char *pl_k3_status_name(pl_k3_status status);

#ifdef __cplusplus
}
#endif

#endif
