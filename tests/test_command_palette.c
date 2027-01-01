#include "reaper/command_palette.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static bool count_success(void *context) {
    size_t *count = (size_t *)context;
    if (count == NULL) return false;
    ++*count;
    return true;
}

static bool count_failure(void *context) {
    size_t *count = (size_t *)context;
    if (count == NULL) return false;
    ++*count;
    return false;
}

int main(void) {
    const ReaperPaletteCommand commands[] = {
        {"open-file", "Open File", "project document load"},
        {"open-settings", "Settings", "open preferences configure"},
        {"run-tests", "Run Tests", "quality verify"},
        {"toggle-xray", "X-Ray Mode", "performance telemetry hud"}
    };
    ReaperPaletteMatch matches[4];
    size_t count;
    size_t handler_calls = 0u;
    size_t selected = REAPER_PALETTE_NO_SELECTION;
    const ReaperPaletteAction actions[] = {
        {{"format-document", "Format Document", "format style tidy"},
         0u, REAPER_PALETTE_EFFECT_PURE, count_success, &handler_calls},
        {{"open-project", "Open Project", "project file load"},
         REAPER_PALETTE_CAP_FILE_READ, REAPER_PALETTE_EFFECT_FILE_READ,
         count_success, &handler_calls},
        {{"run-build", "Run Build", "compile build task"},
         REAPER_PALETTE_CAP_PROCESS, REAPER_PALETTE_EFFECT_PROCESS,
         count_failure, &handler_calls}
    };
    ReaperPaletteAction duplicate_actions[2];
    ReaperPaletteAction invalid_effect;
    char long_id[REAPER_PALETTE_ID_MAX + 2u];

    count = reaper_palette_rank(commands, 4u, "open file", matches, 4u);
    assert(count == 1u && matches[0].command_index == 0u);

    count = reaper_palette_rank(commands, 4u, "pref", matches, 4u);
    assert(count == 1u && matches[0].command_index == 1u);

    count = reaper_palette_rank(commands, 4u, "telemetry", matches, 4u);
    assert(count == 1u && matches[0].command_index == 3u);

    count = reaper_palette_rank(commands, 4u, "open", matches, 2u);
    assert(count == 2u);
    assert(matches[0].command_index == 0u);
    assert(matches[1].command_index == 1u);

    assert(reaper_palette_rank(commands, 4u, "", matches, 4u) == 0u);
    assert(reaper_palette_rank(NULL, 4u, "open", matches, 4u) == 0u);
    assert(reaper_palette_registry_valid(actions, 3u));
    assert(reaper_palette_dispatch(actions, 3u, "format-document", 0u,
                                  &selected) == REAPER_PALETTE_DISPATCH_OK);
    assert(selected == 0u && handler_calls == 1u);

    assert(reaper_palette_dispatch(actions, 3u, "open-project", 0u,
                                  &selected) == REAPER_PALETTE_DISPATCH_CAPABILITY_DENIED);
    assert(selected == 1u && handler_calls == 1u);
    assert(reaper_palette_dispatch(actions, 3u, "open-project",
                                  REAPER_PALETTE_CAP_FILE_READ,
                                  &selected) == REAPER_PALETTE_DISPATCH_OK);
    assert(selected == 1u && handler_calls == 2u);

    assert(reaper_palette_dispatch(actions, 3u, "run-build",
                                  REAPER_PALETTE_CAP_PROCESS,
                                  &selected) == REAPER_PALETTE_DISPATCH_HANDLER_FAILED);
    assert(selected == 2u && handler_calls == 3u);
    assert(reaper_palette_dispatch(actions, 3u, "missing-command", 0u,
                                  &selected) == REAPER_PALETTE_DISPATCH_NOT_FOUND);
    assert(selected == REAPER_PALETTE_NO_SELECTION);
    assert(reaper_palette_dispatch(actions, 3u, "format-document",
                                  REAPER_PALETTE_CAP_ALL << 1u,
                                  NULL) == REAPER_PALETTE_DISPATCH_INVALID_ARGUMENT);
    assert(reaper_palette_dispatch(actions, REAPER_PALETTE_ACTION_MAX + 1u,
                                  "format-document", 0u, NULL) ==
           REAPER_PALETTE_DISPATCH_INVALID_REGISTRY);

    duplicate_actions[0] = actions[0];
    duplicate_actions[1] = actions[0];
    assert(!reaper_palette_registry_valid(duplicate_actions, 2u));
    assert(reaper_palette_dispatch(duplicate_actions, 2u, "format-document", 0u,
                                  NULL) == REAPER_PALETTE_DISPATCH_INVALID_REGISTRY);

    invalid_effect = actions[0];
    invalid_effect.effect = REAPER_PALETTE_EFFECT_FILE_WRITE;
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.command.id = "Format-document";
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.command.id = "";
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.effect = REAPER_PALETTE_EFFECT_WORKSPACE;
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.required_capabilities = REAPER_PALETTE_CAP_FILE_READ;
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.required_capabilities = REAPER_PALETTE_CAP_NETWORK;
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.handler = NULL;
    assert(!reaper_palette_action_valid(&invalid_effect));
    invalid_effect = actions[0];
    invalid_effect.effect = (ReaperPaletteEffect)99;
    assert(!reaper_palette_action_valid(&invalid_effect));
    memset(long_id, 'a', sizeof(long_id) - 1u);
    long_id[sizeof(long_id) - 1u] = '\\0';
    invalid_effect = actions[0];
    invalid_effect.command.id = long_id;
    assert(!reaper_palette_action_valid(&invalid_effect));

    puts("Reaper command palette tests passed.");
    return 0;
}
