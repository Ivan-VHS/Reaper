#ifndef REAPER_SOURCE_ADMISSION_H
#define REAPER_SOURCE_ADMISSION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SOURCE_ADMISSION_ABI_VERSION 1u
#define REAPER_SOURCE_ADMISSION_MAX_PATH_BYTES 4096u

typedef enum {
    REAPER_SOURCE_ADMISSION_OK = 0,
    REAPER_SOURCE_ADMISSION_INVALID_ARGUMENT,
    REAPER_SOURCE_ADMISSION_PATH_TOO_LONG,
    REAPER_SOURCE_ADMISSION_NO_EXTENSION,
    REAPER_SOURCE_ADMISSION_UNKNOWN_EXTENSION
} ReaperSourceAdmissionStatus;

typedef enum {
    REAPER_SOURCE_ROUTE_NATIVE_C17 = 0,
    REAPER_SOURCE_ROUTE_REAPER_PROFILE,
    REAPER_SOURCE_ROUTE_STATIC_VALIDATOR,
    REAPER_SOURCE_ROUTE_DELEGATED_READ_ONLY,
    REAPER_SOURCE_ROUTE_CONTRACT_VALIDATOR
} ReaperSourceRoute;

typedef struct {
    const char *extension;
    const char *format_id;
    const char *owner_repository;
    const char *adapter_id;
    const char *entrypoint;
    ReaperSourceRoute route;
    uint8_t requires_reaper_admission;
    uint8_t read_only;
    uint8_t executable_by_reaper;
} ReaperSourceAdmissionInfo;

/*
 * Pure, bounded filename routing. This function does not open or inspect the
 * file, load an adapter, spawn a process, or grant any filesystem capability.
 * Unknown suffixes are rejected; no default Reaper parser is selected.
 */
ReaperSourceAdmissionStatus reaper_source_admission_resolve(
    const char *path,
    ReaperSourceAdmissionInfo *info
);

/* The C17 expression/program CLI currently accepts only canonical .rpr input. */
int reaper_source_admission_native_c17_allowed(
    const ReaperSourceAdmissionInfo *info
);
const char *reaper_source_route_name(ReaperSourceRoute route);
const char *reaper_source_admission_status_name(
    ReaperSourceAdmissionStatus status
);

#ifdef __cplusplus
}
#endif

#endif
