#include "reaper/migration_surface.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

static const ReaperMigrationSurface *find_one(const char *path)
{
    const ReaperMigrationSurface *match = NULL;
    const size_t count = reaper_migration_surface_lookup_path(path, &match, 1u);

    assert(count == 1u);
    assert(match != NULL);
    return match;
}

static void expect_language(
    const char *path,
    const char *language_id,
    ReaperMigrationSurfaceKind kind)
{
    const ReaperMigrationSurface *surface = find_one(path);
    assert(strcmp(surface->language_id, language_id) == 0);
    assert(surface->kind == kind);
    assert(surface->execution_enabled == 0);
}

int main(void)
{
    const ReaperMigrationSurface *matches[2] = { NULL, NULL };
    const ReaperMigrationSurface *surface;
    size_t index;

    assert(reaper_migration_surface_count() == 29u);
    assert(reaper_migration_surface_at(0u) != NULL);
    assert(reaper_migration_surface_at(28u) != NULL);
    assert(reaper_migration_surface_at(29u) == NULL);

    for (index = 0u; index < reaper_migration_surface_count(); ++index) {
        surface = reaper_migration_surface_at(index);
        assert(surface != NULL);
        assert(surface->language_id != NULL);
        assert(surface->display_name != NULL);
        assert(surface->execution_enabled == 0);
    }

    surface = find_one("src/compiler/main.py");
    assert(strcmp(surface->language_id, "python") == 0);

    expect_language("src/native/module.c", "c", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/native/module.cpp", "cpp", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/managed/App.cs", "csharp", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("web/client.mjs", "javascript", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("web/client.tsx", "typescript", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/core/lib.rs", "rust", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/service/main.go", "go", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/Main.java", "java", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/App.kts", "kotlin", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("Sources/App.swift", "swift", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("public/index.php", "php", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("scripts/task.rb", "ruby", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("scripts/build.lua", "lua", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/main.zig", "zig", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/Logic.lhs", "haskell", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("src/server.hrl", "erlang", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("lib/task.exs", "elixir", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("db/schema.sql", "sql", REAPER_MIGRATION_QUERY_SOURCE);
    expect_language("scripts/deploy.bash", "bash", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("scripts/policy.psd1", "powershell", REAPER_MIGRATION_EXECUTABLE_SOURCE);
    expect_language("asm/entry.asm", "assembly", REAPER_MIGRATION_TARGET_ARTIFACT);
    expect_language("web/index.htm", "html", REAPER_MIGRATION_DOCUMENT_FORMAT);
    expect_language("web/theme.css", "css", REAPER_MIGRATION_STYLE_FORMAT);
    expect_language("config/settings.json", "json", REAPER_MIGRATION_DATA_FORMAT);
    expect_language("config/settings.yml", "yaml", REAPER_MIGRATION_DATA_FORMAT);
    expect_language("docs/guide.markdown", "markdown", REAPER_MIGRATION_DOCUMENT_FORMAT);
    surface = find_one("src/audio/Engine.CPP");
    assert(strcmp(surface->language_id, "cpp") == 0);

    surface = find_one("scripts/build.PSM1");
    assert(strcmp(surface->language_id, "powershell") == 0);

    surface = find_one("target/boot.S");
    assert(strcmp(surface->language_id, "assembly") == 0);
    assert(surface->kind == REAPER_MIGRATION_TARGET_ARTIFACT);

    surface = find_one("data/policy.YAML");
    assert(strcmp(surface->language_id, "yaml") == 0);
    assert(surface->kind == REAPER_MIGRATION_DATA_FORMAT);

    surface = find_one("Dockerfile");
    assert(strcmp(surface->language_id, "dockerfile") == 0);
    assert(surface->kind == REAPER_MIGRATION_BUILD_DESCRIPTOR);

    surface = find_one("examples/program.mb");
    assert(strcmp(surface->language_id, "malbolge") == 0);
    assert(surface->kind == REAPER_MIGRATION_ESOTERIC_SOURCE);

    assert(reaper_migration_surface_lookup_path("include/shared.h", matches, 2u) == 2u);
    assert(matches[0] != NULL);
    assert(matches[1] != NULL);
    assert(strcmp(matches[0]->language_id, "c") == 0);
    assert(strcmp(matches[1]->language_id, "cpp") == 0);

    assert(reaper_migration_surface_lookup_path("unknown/file.bin", matches, 2u) == 0u);
    assert(reaper_migration_surface_lookup_path("Dockerfile.dev", matches, 2u) == 0u);
    assert(reaper_migration_surface_lookup_path(NULL, matches, 2u) == 0u);
    assert(reaper_migration_surface_lookup_path("", matches, 2u) == 0u);

    /* A caller can query the number of candidates without receiving pointers. */
    assert(reaper_migration_surface_lookup_path("src/common.h", NULL, 0u) == 2u);
    /* The total count is returned even when the caller's buffer is too small. */
    assert(reaper_migration_surface_lookup_path("src/common.h", matches, 1u) == 2u);

    return 0;
}
