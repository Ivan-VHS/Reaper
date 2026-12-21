#ifndef IVHS_NATIVE_H
#define IVHS_NATIVE_H

#include <stdbool.h>
#include <stdint.h>

#if defined(IVHS_NATIVE_SHARED) && defined(_WIN32)
#  if defined(IVHS_NATIVE_BUILD)
#    define IVHS_NATIVE_API __declspec(dllexport)
#  else
#    define IVHS_NATIVE_API __declspec(dllimport)
#  endif
#else
#  define IVHS_NATIVE_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

bool ivhs_checked_add_i32(int32_t lhs, int32_t rhs, int32_t *out_value);
bool ivhs_checked_add_i64(int64_t lhs, int64_t rhs, int64_t *out_value);
bool ivhs_checked_sub_i64(int64_t lhs, int64_t rhs, int64_t *out_value);
bool ivhs_checked_mul_i64(int64_t lhs, int64_t rhs, int64_t *out_value);

#if defined(IVHS_HAVE_X86_64_GAS)
int64_t ivhs_asm_add_gas(int64_t lhs, int64_t rhs);
#endif

#if defined(IVHS_HAVE_NASM)
int64_t ivhs_asm_add_nasm(int64_t lhs, int64_t rhs);
#endif

#ifdef __cplusplus
}
#endif

#endif