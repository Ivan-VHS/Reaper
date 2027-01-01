#include "reaper/source_admission.h"

#include <string.h>

static const ReaperSourceAdmissionInfo formats[] = {
    {".rpr", "reaper-canonical", "Reaper", "reaper-native-c17", "reaper-c", REAPER_SOURCE_ROUTE_NATIVE_C17, 1u, 0u, 1u},
    {".ka", "reaper-ka-uk", "Reaper", "reaper-profile-ka", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".most", "reaper-most-ru", "Reaper", "reaper-profile-most-ru", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".most-uk", "reaper-most-uk", "Reaper", "reaper-profile-most-uk", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".rflow", "reaper-flow", "Reaper", "reaper-flow-frontend", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".rpru", "reaper-unicode", "Reaper", "reaper-unicode-frontend", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".rclass", "reaper-classic", "Reaper", "reaper-classic-frontend", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".rpr2", "reaper-expressive-v2", "Reaper", "reaper-expressive-v2", "Reaper reference frontend / VM", REAPER_SOURCE_ROUTE_REAPER_PROFILE, 1u, 0u, 1u},
    {".gdr", "god-ra-source", "Reaper", "reaper-godra", "reaper-godra FILE.gdr", REAPER_SOURCE_ROUTE_STATIC_VALIDATOR, 1u, 1u, 0u},
    {".gdx", "god-ra-exchange", "Reaper", "reaper-godra-gdx", "reaper-godra --check-exchange FILE.gdx", REAPER_SOURCE_ROUTE_STATIC_VALIDATOR, 1u, 1u, 0u},
    {".ptl", "pytyliki-source-v1", "Pytyliki", "pytyliki-ptl-v1", "KREMNIY v1 semantic subset or hardware-syntax structural frontend (domain/version selected)", REAPER_SOURCE_ROUTE_CONTRACT_VALIDATOR, 1u, 1u, 0u},
    {".opl", "oplague-inspection-v1", "OPlague", "oplague-opl-v1", "python -m oplague.lang check|run FILE.opl", REAPER_SOURCE_ROUTE_DELEGATED_READ_ONLY, 1u, 1u, 0u}
};

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum + 1u;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static unsigned char ascii_lower(unsigned char value)
{
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z') {
        return (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'));
    }
    return value;
}

static int suffix_equal(const char *left, const char *right)
{
    size_t left_length = strlen(left);
    size_t right_length = strlen(right);
    size_t index;

    if (left_length != right_length) return 0;
    for (index = 0u; index < left_length; ++index) {
        if (ascii_lower((unsigned char)left[index]) !=
            ascii_lower((unsigned char)right[index])) return 0;
    }
    return 1;
}

ReaperSourceAdmissionStatus reaper_source_admission_resolve(
    const char *path,
    ReaperSourceAdmissionInfo *info
)
{
    const char *basename;
    const char *extension;
    size_t path_length;
    size_t index;

    if (info != NULL) memset(info, 0, sizeof *info);
    if (path == NULL || info == NULL || path[0] == '\0') {
        return REAPER_SOURCE_ADMISSION_INVALID_ARGUMENT;
    }

    path_length = bounded_length(path, REAPER_SOURCE_ADMISSION_MAX_PATH_BYTES);
    if (path_length > REAPER_SOURCE_ADMISSION_MAX_PATH_BYTES) {
        return REAPER_SOURCE_ADMISSION_PATH_TOO_LONG;
    }

    basename = path;
    for (index = 0u; index < path_length; ++index) {
        if (path[index] == '/' || path[index] == '\\') basename = path + index + 1u;
    }
    if (basename[0] == '\0') return REAPER_SOURCE_ADMISSION_NO_EXTENSION;

    extension = strrchr(basename, '.');
    if (extension == NULL || extension == basename || extension[1] == '\0') {
        return REAPER_SOURCE_ADMISSION_NO_EXTENSION;
    }

    for (index = 0u; index < sizeof formats / sizeof formats[0]; ++index) {
        if (suffix_equal(extension, formats[index].extension)) {
            *info = formats[index];
            return REAPER_SOURCE_ADMISSION_OK;
        }
    }
    return REAPER_SOURCE_ADMISSION_UNKNOWN_EXTENSION;
}

int reaper_source_admission_native_c17_allowed(
    const ReaperSourceAdmissionInfo *info
)
{
    return info != NULL && info->route == REAPER_SOURCE_ROUTE_NATIVE_C17 &&
           info->executable_by_reaper != 0u &&
           suffix_equal(info->extension, ".rpr");
}

const char *reaper_source_route_name(ReaperSourceRoute route)
{
    switch (route) {
        case REAPER_SOURCE_ROUTE_NATIVE_C17: return "native-c17";
        case REAPER_SOURCE_ROUTE_REAPER_PROFILE: return "reaper-profile";
        case REAPER_SOURCE_ROUTE_STATIC_VALIDATOR: return "static-validator";
        case REAPER_SOURCE_ROUTE_DELEGATED_READ_ONLY: return "delegated-read-only";
        case REAPER_SOURCE_ROUTE_CONTRACT_VALIDATOR: return "contract-validator";
        default: return "unknown-route";
    }
}

const char *reaper_source_admission_status_name(
    ReaperSourceAdmissionStatus status
)
{
    switch (status) {
        case REAPER_SOURCE_ADMISSION_OK: return "ok";
        case REAPER_SOURCE_ADMISSION_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_SOURCE_ADMISSION_PATH_TOO_LONG: return "path-too-long";
        case REAPER_SOURCE_ADMISSION_NO_EXTENSION: return "no-extension";
        case REAPER_SOURCE_ADMISSION_UNKNOWN_EXTENSION: return "unknown-extension";
        default: return "unknown-status";
    }
}
