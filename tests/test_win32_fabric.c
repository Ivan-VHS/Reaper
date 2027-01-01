#include "reaper/win32_fabric.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_catalog(void) {
    assert(reaper_win32_intent_for_symbol("KERNEL32.DLL", "CreateFileW") == REAPER_WIN32_INTENT_FILE_OPEN);
    assert(reaper_win32_intent_for_symbol("kernel32.dll", "ReadFile") == REAPER_WIN32_INTENT_FILE_TRANSFER);
    assert(reaper_win32_intent_for_symbol("unknown.dll", "ReadFile") == REAPER_WIN32_INTENT_NONE);
}

static void test_provider_resolution(void) {
    const uint64_t required = (UINT64_C(1) << REAPER_WIN32_INTENT_FILE_OPEN) |
                              (UINT64_C(1) << REAPER_WIN32_INTENT_FILE_TRANSFER);
    const ReaperWin32Provider providers[] = {
        {"broad-provider", 90u, required | (UINT64_C(1) << REAPER_WIN32_INTENT_CRYPTO_OPERATION)},
        {"minimal-provider", 90u, required},
        {"high-priority", 100u, required}
    };
    size_t selected = SIZE_MAX;
    assert(reaper_win32_choose_provider(providers, 3u, required, &selected) == REAPER_WIN32_FABRIC_OK);
    assert(selected == 2u);
    assert(reaper_win32_choose_provider(providers, 3u,
        UINT64_C(1) << REAPER_WIN32_INTENT_GPU_RENDER_SUBMIT, &selected) == REAPER_WIN32_FABRIC_NO_PROVIDER);
}

static void test_graph_order_and_encoding(void) {
    const uint32_t deps_c[] = {20u};
    const uint32_t deps_d[] = {10u, 30u};
    const ReaperWin32IggNode nodes[] = {
        {40u, REAPER_WIN32_INTENT_FILE_TRANSFER, deps_d, 2u},
        {30u, REAPER_WIN32_INTENT_FILE_OPEN, NULL, 0u},
        {20u, REAPER_WIN32_INTENT_PROCESS_CREATE, NULL, 0u},
        {10u, REAPER_WIN32_INTENT_SYNCHRONIZATION_WAIT, deps_c, 1u}
    };
    uint32_t order[4] = {0u, 0u, 0u, 0u};
    uint8_t encoded[128];
    size_t encoded_size = 0u;
    ReaperWin32FabricError error;
    assert(reaper_win32_igg_topological_order(nodes, 4u, order, &error) == REAPER_WIN32_FABRIC_OK);
    assert(order[0] == 20u);
    assert(order[1] == 10u);
    assert(order[2] == 30u);
    assert(order[3] == 40u);
    assert(reaper_win32_igg_encode(nodes, 4u, encoded, sizeof encoded, &encoded_size, &error) == REAPER_WIN32_FABRIC_OK);
    assert(encoded_size > 12u);
    assert(memcmp(encoded, "RIGG", 4u) == 0);
    assert(encoded[8] == 4u && encoded[9] == 0u);
    assert(reaper_win32_igg_encode(nodes, 4u, encoded, 1u, &encoded_size, &error) == REAPER_WIN32_FABRIC_BUFFER_TOO_SMALL);
    assert(encoded_size > 12u);
}

static void test_graph_rejects_cycles_duplicates_and_unknown_edges(void) {
    const uint32_t dep_a[] = {2u};
    const uint32_t dep_b[] = {1u};
    const uint32_t missing[] = {99u};
    const ReaperWin32IggNode cycle[] = {
        {1u, REAPER_WIN32_INTENT_FILE_OPEN, dep_a, 1u},
        {2u, REAPER_WIN32_INTENT_FILE_TRANSFER, dep_b, 1u}
    };
    const ReaperWin32IggNode unknown[] = {
        {1u, REAPER_WIN32_INTENT_FILE_OPEN, missing, 1u}
    };
    const ReaperWin32IggNode duplicate[] = {
        {1u, REAPER_WIN32_INTENT_FILE_OPEN, NULL, 0u},
        {1u, REAPER_WIN32_INTENT_FILE_TRANSFER, NULL, 0u}
    };
    uint32_t order[2];
    ReaperWin32FabricError error;
    assert(reaper_win32_igg_topological_order(cycle, 2u, order, &error) == REAPER_WIN32_FABRIC_GRAPH_CYCLE);
    assert(reaper_win32_igg_topological_order(unknown, 1u, order, &error) == REAPER_WIN32_FABRIC_GRAPH_UNKNOWN_DEPENDENCY);
    assert(reaper_win32_igg_topological_order(duplicate, 2u, order, &error) == REAPER_WIN32_FABRIC_GRAPH_DUPLICATE_NODE);
}

static void test_pact(void) {
    const ReaperWin32ResourceUsage usage = {1024u, 512u, 12u, 4u, 40u, 1000u, 500u};
    const ReaperWin32PactLimits limits = {2048u, 1024u, 16u, 8u, 80u, 2000u, 1000u};
    ReaperWin32PactViolation violation = REAPER_WIN32_PACT_NONE;
    ReaperWin32ResourceUsage excessive = usage;
    assert(reaper_win32_pact_evaluate(&usage, &limits, &violation) == REAPER_WIN32_FABRIC_OK);
    assert(violation == REAPER_WIN32_PACT_NONE);
    excessive.open_files = 17u;
    assert(reaper_win32_pact_evaluate(&excessive, &limits, &violation) == REAPER_WIN32_FABRIC_RESOURCE_LIMIT);
    assert(violation == REAPER_WIN32_PACT_OPEN_FILES);
}

int main(void) {
    test_catalog();
    test_provider_resolution();
    test_graph_order_and_encoding();
    test_graph_rejects_cycles_duplicates_and_unknown_edges();
    test_pact();
    puts("Reaper Win32 Fabric tests passed");
    return 0;
}
