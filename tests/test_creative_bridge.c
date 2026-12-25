#include "reaper/creative_bridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_capability_checked_delivery(void)
{
    ReaperCreativeBridge *bridge = NULL;
    ReaperCreativeModuleDesc graphics = { "graphics", 1U, 0U, UINT64_C(1), UINT64_C(2), 1 };
    ReaperCreativeModuleDesc game = { "game", 1U, 2U, UINT64_C(2), UINT64_C(1), 1 };
    ReaperCreativeModuleDesc audio = { "audio", 1U, 0U, UINT64_C(4), UINT64_C(1), 1 };
    const char payload[] = "scene-delta";
    char received[32] = {0};
    ReaperCreativeMessageInfo info;

    assert(reaper_creative_bridge_create(4U, 2U, &bridge) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_register(bridge, &graphics) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_register(bridge, &game) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_register(bridge, &audio) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_register(bridge, &audio) == REAPER_BRIDGE_DUPLICATE_MODULE);
    assert(reaper_creative_bridge_module_count(bridge) == 3U);

    assert(reaper_creative_bridge_send(bridge, "graphics", "game", UINT64_C(1), 1U,
        "reaper.scene-delta/v1", payload, sizeof payload) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_send(bridge, "graphics", "game", UINT64_C(1), 1U,
        "reaper.scene-delta/v1", payload, sizeof payload) == REAPER_BRIDGE_SEQUENCE_REJECTED);
    assert(reaper_creative_bridge_send(bridge, "graphics", "audio", UINT64_C(1), 2U,
        "reaper.scene-delta/v1", payload, sizeof payload) == REAPER_BRIDGE_CAPABILITY_DENIED);
    assert(reaper_creative_bridge_send(bridge, "graphics", "game", UINT64_C(3), 2U,
        "reaper.scene-delta/v1", payload, sizeof payload) == REAPER_BRIDGE_INVALID_ARGUMENT);
    assert(reaper_creative_bridge_queued_count(bridge) == 1U);

    assert(reaper_creative_bridge_receive(bridge, "game", received, 2U, &info) ==
        REAPER_BRIDGE_BUFFER_TOO_SMALL);
    assert(info.payload_size == sizeof payload);
    assert(reaper_creative_bridge_queued_count(bridge) == 1U);
    assert(reaper_creative_bridge_receive(bridge, "game", received, sizeof received, &info) ==
        REAPER_BRIDGE_OK);
    assert(strcmp(received, payload) == 0);
    assert(strcmp(info.source_id, "graphics") == 0);
    assert(strcmp(info.schema, "reaper.scene-delta/v1") == 0);
    assert(reaper_creative_bridge_queued_count(bridge) == 0U);
    assert(reaper_creative_bridge_receive(bridge, "game", received, sizeof received, &info) ==
        REAPER_BRIDGE_EMPTY);
    reaper_creative_bridge_destroy(bridge);
}

static void test_queue_bounds_and_invalid_descriptors(void)
{
    ReaperCreativeBridge *bridge = NULL;
    ReaperCreativeModuleDesc source = { "source", 1U, 0U, UINT64_C(1), UINT64_C(0), 1 };
    ReaperCreativeModuleDesc target = { "target", 1U, 0U, UINT64_C(0), UINT64_C(1), 1 };
    const char payload[] = "x";

    assert(reaper_creative_bridge_create(0U, 1U, &bridge) == REAPER_BRIDGE_INVALID_ARGUMENT);
    assert(reaper_creative_bridge_create(2U, 1U, &bridge) == REAPER_BRIDGE_OK);
    source.enabled = 2;
    assert(reaper_creative_bridge_register(bridge, &source) == REAPER_BRIDGE_INVALID_ARGUMENT);
    source.enabled = 1;
    assert(reaper_creative_bridge_register(bridge, &source) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_register(bridge, &target) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_send(bridge, "source", "target", UINT64_C(1), 1U,
        "x/v1", payload, sizeof payload) == REAPER_BRIDGE_OK);
    assert(reaper_creative_bridge_send(bridge, "source", "target", UINT64_C(1), 2U,
        "x/v1", payload, sizeof payload) == REAPER_BRIDGE_CAPACITY_EXCEEDED);
    assert(reaper_creative_bridge_queued_count(bridge) == 1U);
    reaper_creative_bridge_destroy(bridge);
}

int main(void)
{
    test_capability_checked_delivery();
    test_queue_bounds_and_invalid_descriptors();
    (void)puts("Reaper creative bridge tests passed.");
    return 0;
}
