#include "reaper/ivhs_installer_host.h"

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#define IVHS_HOST_OS "windows"
#elif defined(__ANDROID__)
#define IVHS_HOST_OS "android"
#elif defined(__APPLE__) && defined(__MACH__)
#define IVHS_HOST_OS "macos"
#elif defined(__FreeBSD__)
#define IVHS_HOST_OS "freebsd"
#elif defined(__OpenBSD__)
#define IVHS_HOST_OS "openbsd"
#elif defined(__NetBSD__)
#define IVHS_HOST_OS "netbsd"
#elif defined(__DragonFly__)
#define IVHS_HOST_OS "dragonfly"
#elif defined(__sun)
#define IVHS_HOST_OS "solaris"
#elif defined(__HAIKU__)
#define IVHS_HOST_OS "haiku"
#elif defined(_AIX)
#define IVHS_HOST_OS "aix"
#elif defined(__linux__)
#define IVHS_HOST_OS "linux"
#else
#define IVHS_HOST_OS "unknown"
#endif

#if defined(__x86_64__) || defined(_M_X64)
#define IVHS_HOST_ARCH "x86_64"
#elif defined(__i386__) || defined(_M_IX86)
#define IVHS_HOST_ARCH "x86"
#elif defined(__aarch64__) || defined(_M_ARM64)
#define IVHS_HOST_ARCH "aarch64"
#elif defined(__arm__) || defined(_M_ARM)
#if defined(__ARM_ARCH) && (__ARM_ARCH >= 7)
#define IVHS_HOST_ARCH "armv7"
#else
#define IVHS_HOST_ARCH "armv6"
#endif
#elif defined(__powerpc64__) && defined(__LITTLE_ENDIAN__)
#define IVHS_HOST_ARCH "ppc64le"
#elif defined(__powerpc64__)
#define IVHS_HOST_ARCH "ppc64"
#elif defined(__s390x__)
#define IVHS_HOST_ARCH "s390x"
#elif defined(__riscv) && (__riscv_xlen == 64)
#define IVHS_HOST_ARCH "riscv64"
#elif defined(__riscv) && (__riscv_xlen == 32)
#define IVHS_HOST_ARCH "riscv32"
#elif defined(__loongarch64)
#define IVHS_HOST_ARCH "loongarch64"
#elif defined(__e2k__)
#define IVHS_HOST_ARCH "e2k"
#elif defined(__wasm64__)
#define IVHS_HOST_ARCH "wasm64"
#elif defined(__wasm32__)
#define IVHS_HOST_ARCH "wasm32"
#else
#define IVHS_HOST_ARCH "unknown"
#endif

ReaperIvhsHostStatus reaper_ivhs_host_detect_v1(ReaperIvhsHostV1 *out_host) {
    uint16_t endian_marker = UINT16_C(1);
    const unsigned char *endian_bytes = (const unsigned char *)&endian_marker;
    int written = 0;

    if (out_host == NULL) {
        return REAPER_IVHS_HOST_INVALID_ARGUMENT;
    }

    memset(out_host, 0, sizeof(*out_host));
    out_host->abi_version = REAPER_IVHS_HOST_ABI_VERSION;
    out_host->struct_size = (uint32_t)sizeof(*out_host);

    written = snprintf(out_host->os, sizeof(out_host->os), "%s", IVHS_HOST_OS);
    if (written < 0 || (size_t)written >= sizeof(out_host->os)) {
        return REAPER_IVHS_HOST_INVALID_ARGUMENT;
    }
    written = snprintf(out_host->arch, sizeof(out_host->arch), "%s", IVHS_HOST_ARCH);
    if (written < 0 || (size_t)written >= sizeof(out_host->arch)) {
        return REAPER_IVHS_HOST_INVALID_ARGUMENT;
    }
    written = snprintf(out_host->target, sizeof(out_host->target), "%s-%s",
                       out_host->os, out_host->arch);
    if (written < 0 || (size_t)written >= sizeof(out_host->target)) {
        return REAPER_IVHS_HOST_INVALID_ARGUMENT;
    }

    out_host->pointer_bits = (uint16_t)(sizeof(void *) * CHAR_BIT);
    if (endian_bytes[0] == 1u) {
        (void)snprintf(out_host->endianness, sizeof(out_host->endianness), "%s", "little");
    } else {
        (void)snprintf(out_host->endianness, sizeof(out_host->endianness), "%s", "big");
    }
    out_host->supported = (uint8_t)(
        strcmp(out_host->os, "unknown") != 0 &&
        strcmp(out_host->arch, "unknown") != 0
    );
    return REAPER_IVHS_HOST_OK;
}
