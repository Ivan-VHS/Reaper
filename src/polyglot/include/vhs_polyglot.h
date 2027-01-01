#ifndef VHS_POLYGLOT_H
#define VHS_POLYGLOT_H

#include <stdint.h>

#if defined(_WIN32) && defined(VHS_POLYGLOT_BUILD)
#  define VHS_POLYGLOT_API __declspec(dllexport)
#elif defined(_WIN32)
#  define VHS_POLYGLOT_API __declspec(dllimport)
#elif defined(__GNUC__) || defined(__clang__)
#  define VHS_POLYGLOT_API __attribute__((visibility("default")))
#else
#  define VHS_POLYGLOT_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define VHS_POLYGLOT_ABI_VERSION 1u

typedef int32_t vhs_polyglot_status;

enum {
    VHS_POLYGLOT_OK = 0,
    VHS_POLYGLOT_E_NULL_ARGUMENT = 1,
    VHS_POLYGLOT_E_ABI_MISMATCH = 2,
    VHS_POLYGLOT_E_STRUCT_TOO_SMALL = 3,
    VHS_POLYGLOT_E_EMPTY_MODULE_ID = 4,
    VHS_POLYGLOT_E_EMPTY_MODULE_VERSION = 5
};

/* UTF-8 strings are borrowed and remain valid for the duration of the call. */
typedef struct vhs_polyglot_module_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *module_id_utf8;
    const char *module_version_utf8;
    uint64_t capabilities;
} vhs_polyglot_module_v1;

VHS_POLYGLOT_API uint32_t vhs_polyglot_abi_version(void);
VHS_POLYGLOT_API vhs_polyglot_status
vhs_polyglot_validate_module_v1(const vhs_polyglot_module_v1 *module);
VHS_POLYGLOT_API const char *vhs_polyglot_status_name(vhs_polyglot_status status);

#ifdef __cplusplus
}
#endif

#endif
