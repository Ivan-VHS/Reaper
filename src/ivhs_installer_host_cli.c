#include "reaper/ivhs_installer_host.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    ReaperIvhsHostV1 host;
    ReaperIvhsHostStatus status;

    if (argc != 2 || argv == NULL || argv[1] == NULL ||
        strcmp(argv[1], "--json") != 0) {
        (void)fprintf(stderr, "usage: ivhs-installer-host --json\n");
        return 64;
    }

    status = reaper_ivhs_host_detect_v1(&host);
    if (status != REAPER_IVHS_HOST_OK) {
        (void)fprintf(stderr, "ivhs-installer-host: host detection failed (%u)\n",
                      (unsigned int)status);
        return 1;
    }

    (void)printf(
        "{\"schema\":\"ivhs.host.v1\",\"os\":\"%s\",\"arch\":\"%s\","
        "\"target\":\"%s\",\"pointer_bits\":%u,\"endianness\":\"%s\","
        "\"supported\":%s}\n",
        host.os, host.arch, host.target, (unsigned int)host.pointer_bits,
        host.endianness, host.supported ? "true" : "false"
    );
    return host.supported ? 0 : 2;
}
