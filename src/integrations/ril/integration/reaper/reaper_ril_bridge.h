#ifndef REAPER_RIL_BRIDGE_H
#define REAPER_RIL_BRIDGE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Returns 0 on success. On failure, returns the compiler's exit code (or a
 * bridge-specific nonzero code) and writes a concise diagnostic into error_out.
 * The compiler is invoked without a shell; paths are passed as argv elements.
 */
int reaper_ril_check(const char *rilc_path,
                     const char *source_path,
                     char *error_out,
                     size_t error_capacity);

int reaper_ril_build(const char *rilc_path,
                     const char *source_path,
                     const char *output_path,
                     const char *emit_kind,
                     const char *target_triple,
                     const char *cpu_name,
                     char *error_out,
                     size_t error_capacity);

#ifdef __cplusplus
}
#endif
#endif
