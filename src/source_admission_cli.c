#include "reaper/source_admission.h"

#include <stdio.h>
#include <string.h>

static void usage(FILE *stream)
{
    fputs("Usage: reaper-source-route FILE\n"
          "       reaper-source-route --version\n", stream);
}

int main(int argc, char **argv)
{
    ReaperSourceAdmissionInfo info;
    ReaperSourceAdmissionStatus status;

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("Reaper source admission v1 (metadata-only; deny-by-default)");
        return 0;
    }
    if (argc != 2) {
        usage(stderr);
        return 2;
    }

    status = reaper_source_admission_resolve(argv[1], &info);
    if (status != REAPER_SOURCE_ADMISSION_OK) {
        fprintf(stderr, "REAPER-SOURCE-E001: %s: %s\n", argv[1],
                reaper_source_admission_status_name(status));
        return 1;
    }

    printf("format=%s\n", info.format_id);
    printf("extension=%s\n", info.extension);
    printf("owner=%s\n", info.owner_repository);
    printf("route=%s\n", reaper_source_route_name(info.route));
    printf("adapter=%s\n", info.adapter_id);
    printf("entrypoint=%s\n", info.entrypoint);
    printf("requires_reaper_admission=%s\n",
           info.requires_reaper_admission ? "true" : "false");
    printf("read_only=%s\n", info.read_only ? "true" : "false");
    printf("executable_by_reaper=%s\n",
           info.executable_by_reaper ? "true" : "false");
    return 0;
}
