#define _XOPEN_SOURCE 700
#include "reaper/provider_runtime.h"
#include "reaper/sha256.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int digest_file(const char *path, char output[65]) {
    FILE *file = fopen(path, "rb");
    ReaperSha256Context context;
    unsigned char buffer[16384];
    size_t count;
    if (file == NULL) return 0;
    reaper_sha256_init(&context);
    while ((count = fread(buffer, 1U, sizeof(buffer), file)) != 0U) {
        if (!reaper_sha256_update(&context, buffer, count)) {
            fclose(file);
            return 0;
        }
    }
    if (ferror(file)) {
        fclose(file);
        return 0;
    }
    fclose(file);
    unsigned char digest[32];
    reaper_sha256_final(&context, digest);
    reaper_sha256_hex(digest, output);
    return 1;
}

static ReaperTypedValue i64_value(int64_t value) {
    ReaperTypedValue item = {0};
    item.kind = REAPER_TYPED_I64;
    item.as.i64 = value;
    return item;
}

int main(int argc, char **argv) {
    static const char *consumers[] = {"Ivan-VHS/Pytyliki", "Ivan-VHS/OPlague"};
    ReaperProviderRuntime runtime;
    ReaperProviderClientV1 client = {0};
    ReaperProviderManifestEntryV1 entry = {0};
    ReaperSaturationBinding binding;
    ReaperTypedValue args[2] = {i64_value(19), i64_value(23)};
    ReaperTypedValue result = {0};
    char artifact_sha256[65] = {0};
    char error[256] = {0};

    assert(argc == 2);
    assert(digest_file(argv[1], artifact_sha256) == 1);
    assert(reaper_provider_runtime_init(&runtime) == REAPER_SATURATION_OK);

    entry.struct_size = (uint32_t)sizeof(entry);
    entry.abi_version = REAPER_PROVIDER_SDK_ABI_VERSION;
    entry.absolute_path = argv[1];
    entry.artifact_sha256 = artifact_sha256;
    entry.repository = "Ivan-VHS/ProviderFixture";
    entry.source_revision = "0123456789abcdef0123456789abcdef01234567";
    entry.manifest_sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    entry.maturity = REAPER_SATURATION_MATURITY_VERIFIED;
    entry.consumers = consumers;
    entry.consumer_count = sizeof(consumers) / sizeof(consumers[0]);

    assert(reaper_provider_runtime_load(&runtime, &entry, error, sizeof(error)) ==
        REAPER_SATURATION_OK);
    assert(reaper_provider_runtime_module_count(&runtime) == 1U);
    assert(reaper_provider_runtime_get_client(&runtime, &client) == REAPER_SATURATION_OK);
    assert(client.abi_version == REAPER_PROVIDER_CLIENT_ABI_VERSION);
    assert(client.bind != NULL && client.invoke != NULL);
    assert(reaper_provider_runtime_export_count(&runtime) == 2U);
    assert(client.bind(client.context,
        &runtime, "ProviderFixture.math.add.Pytyliki.v1",
        "Ivan-VHS/ProviderFixture", "Ivan-VHS/Pytyliki",
        1U, 0U, 0U, 0U, 0U, &binding) == REAPER_SATURATION_NOT_SEALED);
    assert(reaper_provider_runtime_seal(&runtime) == REAPER_SATURATION_OK);

    assert(reaper_provider_runtime_bind(
        &runtime, "ProviderFixture.math.add.Pytyliki.v1",
        "Ivan-VHS/ProviderFixture", "Ivan-VHS/Pytyliki",
        1U, 0U, 0U, 0U, 0U, &binding) == REAPER_SATURATION_OK);
    assert(client.invoke(client.context, &binding, args, 2U, &result) == REAPER_TYPED_OK);
    assert(result.kind == REAPER_TYPED_I64 && result.as.i64 == 42);

    assert(reaper_provider_runtime_bind(
        &runtime, "ProviderFixture.math.add.OPlague.v1",
        "Ivan-VHS/ProviderFixture", "Ivan-VHS/OPlague",
        1U, 0U, 0U, 0U, 0U, &binding) == REAPER_SATURATION_OK);
    result = i64_value(0);
    assert(reaper_provider_runtime_invoke(&runtime, &binding, args, 2U, &result) == REAPER_TYPED_OK);
    assert(result.as.i64 == 42);

    assert(reaper_provider_runtime_bind(
        &runtime, "ProviderFixture.math.add.DAK.v1",
        "Ivan-VHS/ProviderFixture", "Ivan-VHS/DAK",
        1U, 0U, 0U, 0U, 0U, &binding) == REAPER_SATURATION_NOT_FOUND);

    reaper_provider_runtime_destroy(&runtime);
    puts("provider runtime ABI v1: native load, digest pin, 2 consumer bindings and invoke passed");
    return 0;
}
