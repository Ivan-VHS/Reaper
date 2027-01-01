#include "reaper/ecosystem_module_host.h"
#include "reaper/sha256.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_file_sha256(const char *path, char output[65]) {
    FILE *file = fopen(path, "rb");
    unsigned char *bytes = NULL;
    long end;
    size_t length;
    int ok = 0;

    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0) goto cleanup;
    end = ftell(file);
    if (end <= 0L || (unsigned long)end > 32UL * 1024UL * 1024UL) goto cleanup;
    if (fseek(file, 0L, SEEK_SET) != 0) goto cleanup;
    length = (size_t)end;
    bytes = (unsigned char *)malloc(length);
    if (bytes == NULL) goto cleanup;
    if (fread(bytes, 1U, length, file) != length) goto cleanup;
    if (!reaper_sha256_buffer(bytes, length, output)) goto cleanup;
    ok = 1;

cleanup:
    free(bytes);
    fclose(file);
    return ok;
}

static ReaperEcosystemRequestV1 make_request(
    const void *input, size_t input_bytes
) {
    ReaperEcosystemRequestV1 request;
    memset(&request, 0, sizeof(request));
    request.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.request_id = UINT64_C(71);
    request.capability = REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH;
    request.input = input;
    request.input_bytes = input_bytes;
    return request;
}

static ReaperEcosystemResponseV1 make_response(void *output, size_t capacity) {
    ReaperEcosystemResponseV1 response;
    memset(&response, 0, sizeof(response));
    response.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    response.struct_size = (uint32_t)sizeof(response);
    response.output = output;
    response.output_capacity = capacity;
    return response;
}

int main(int argc, char **argv) {
    ReaperEcosystemModuleHostV1 host;
    ReaperEcosystemRegistryV1 registry;
    ReaperEcosystemStatus status;
    char digest[65] = {0};
    char wrong_digest[65];
    char error[256] = {0};
    const char input[] = "pinned native module dispatch";
    char output[64] = {0};
    ReaperEcosystemRequestV1 request;
    ReaperEcosystemResponseV1 response;

    assert(argc == 2);
    assert(argv[1] != NULL);
    assert(read_file_sha256(argv[1], digest));

    rpr_ecosystem_module_host_init_v1(&host);
    rpr_ecosystem_registry_init(&registry);
    assert(host.abi_version == REAPER_ECOSYSTEM_MODULE_HOST_ABI_VERSION);

    status = rpr_ecosystem_provider_module_load_v1(
        &host, &registry, "kaskad", argv[1], digest,
        "rpr_test_kaskad_provider_v1", NULL, error, sizeof(error)
    );
    assert(status == REAPER_ECOSYSTEM_OK);
    assert(error[0] == '\0');
    assert(host.module_count == 1U);
    assert(rpr_ecosystem_provider_is_registered(&registry, "kaskad"));

    request = make_request(input, sizeof(input));
    response = make_response(output, sizeof(output));
    assert(rpr_ecosystem_invoke(
        &registry, "kaskad", &request, 0U, &response
    ) == REAPER_ECOSYSTEM_OK);
    assert(response.output_bytes == sizeof(input));
    assert(memcmp(output, input, sizeof(input)) == 0);

    assert(rpr_ecosystem_provider_module_load_v1(
        &host, &registry, "kaskad", argv[1], digest,
        "rpr_test_kaskad_provider_v1", NULL, error, sizeof(error)
    ) == REAPER_ECOSYSTEM_DUPLICATE_PROVIDER);
    assert(host.module_count == 1U);

    /* The initializer cannot register one repository under another owner. */
    assert(rpr_ecosystem_provider_module_load_v1(
        &host, &registry, "dak", argv[1], digest,
        "rpr_test_kaskad_provider_v1", NULL, error, sizeof(error)
    ) == REAPER_ECOSYSTEM_CAPABILITY_DENIED);
    assert(host.module_count == 1U);
    assert(!rpr_ecosystem_provider_is_registered(&registry, "dak"));

    memcpy(wrong_digest, digest, sizeof(wrong_digest));
    wrong_digest[0] = wrong_digest[0] == '0' ? '1' : '0';
    assert(rpr_ecosystem_provider_module_load_v1(
        &host, &registry, "kaskad", argv[1], wrong_digest,
        "rpr_test_kaskad_provider_v1", NULL, error, sizeof(error)
    ) == REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE);
    assert(host.module_count == 1U);

    assert(rpr_ecosystem_provider_module_load_v1(
        &host, &registry, "kaskad", argv[1], digest,
        "missing_provider_initializer", NULL, error, sizeof(error)
    ) == REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE);
    assert(host.module_count == 1U);

    assert(rpr_ecosystem_module_host_release_v1(&host, &registry) ==
        REAPER_ECOSYSTEM_OK);
    assert(host.module_count == 0U);
    assert(rpr_ecosystem_registered_provider_count(&registry) == 0U);
    assert(!rpr_ecosystem_provider_is_registered(&registry, "kaskad"));

    puts("REAPER_ECOSYSTEM_PINNED_MODULE_HOST_V1:PASS");
    return 0;
}
