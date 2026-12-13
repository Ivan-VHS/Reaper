#include "reaper/migration_surface.h"

#include <string.h>

static const char *const python_extensions[] = { ".py" };
static const char *const c_extensions[] = { ".c", ".h" };
static const char *const cpp_extensions[] = { ".cc", ".cpp", ".cxx", ".hh", ".hpp", ".hxx", ".h" };
static const char *const csharp_extensions[] = { ".cs" };
static const char *const javascript_extensions[] = { ".js", ".mjs", ".cjs" };
static const char *const typescript_extensions[] = { ".ts", ".tsx" };
static const char *const rust_extensions[] = { ".rs" };
static const char *const go_extensions[] = { ".go" };
static const char *const java_extensions[] = { ".java" };
static const char *const kotlin_extensions[] = { ".kt", ".kts" };
static const char *const swift_extensions[] = { ".swift" };
static const char *const php_extensions[] = { ".php" };
static const char *const ruby_extensions[] = { ".rb" };
static const char *const lua_extensions[] = { ".lua" };
static const char *const zig_extensions[] = { ".zig" };
static const char *const haskell_extensions[] = { ".hs", ".lhs" };
static const char *const erlang_extensions[] = { ".erl", ".hrl" };
static const char *const elixir_extensions[] = { ".ex", ".exs" };
static const char *const sql_extensions[] = { ".sql" };
static const char *const bash_extensions[] = { ".sh", ".bash" };
static const char *const powershell_extensions[] = { ".ps1", ".psm1", ".psd1" };
static const char *const assembly_extensions[] = { ".s", ".S", ".asm" };
static const char *const html_extensions[] = { ".html", ".htm" };
static const char *const css_extensions[] = { ".css" };
static const char *const json_extensions[] = { ".json" };
static const char *const yaml_extensions[] = { ".yaml", ".yml" };
static const char *const markdown_extensions[] = { ".md", ".markdown" };
static const char *const dockerfile_names[] = { "Dockerfile" };
static const char *const malbolge_extensions[] = { ".mb" };

#define SURFACE(identifier, label, surface_kind, extension_list, filename_list) \
    { identifier, label, surface_kind, extension_list, \
      sizeof(extension_list) / sizeof((extension_list)[0]), \
      filename_list, \
      (filename_list) == NULL ? 0u : sizeof(filename_list) / sizeof((filename_list)[0]), \
      0 }

#define SURFACE_NO_FILENAME(identifier, label, surface_kind, extension_list) \
    { identifier, label, surface_kind, extension_list, \
      sizeof(extension_list) / sizeof((extension_list)[0]), NULL, 0u, 0 }

static const ReaperMigrationSurface surfaces[] = {
    SURFACE_NO_FILENAME("python", "Python", REAPER_MIGRATION_EXECUTABLE_SOURCE, python_extensions),
    SURFACE_NO_FILENAME("c", "C", REAPER_MIGRATION_EXECUTABLE_SOURCE, c_extensions),
    SURFACE_NO_FILENAME("cpp", "C++", REAPER_MIGRATION_EXECUTABLE_SOURCE, cpp_extensions),
    SURFACE_NO_FILENAME("csharp", "C#", REAPER_MIGRATION_EXECUTABLE_SOURCE, csharp_extensions),
    SURFACE_NO_FILENAME("javascript", "JavaScript", REAPER_MIGRATION_EXECUTABLE_SOURCE, javascript_extensions),
    SURFACE_NO_FILENAME("typescript", "TypeScript", REAPER_MIGRATION_EXECUTABLE_SOURCE, typescript_extensions),
    SURFACE_NO_FILENAME("rust", "Rust", REAPER_MIGRATION_EXECUTABLE_SOURCE, rust_extensions),
    SURFACE_NO_FILENAME("go", "Go", REAPER_MIGRATION_EXECUTABLE_SOURCE, go_extensions),
    SURFACE_NO_FILENAME("java", "Java", REAPER_MIGRATION_EXECUTABLE_SOURCE, java_extensions),
    SURFACE_NO_FILENAME("kotlin", "Kotlin", REAPER_MIGRATION_EXECUTABLE_SOURCE, kotlin_extensions),
    SURFACE_NO_FILENAME("swift", "Swift", REAPER_MIGRATION_EXECUTABLE_SOURCE, swift_extensions),
    SURFACE_NO_FILENAME("php", "PHP", REAPER_MIGRATION_EXECUTABLE_SOURCE, php_extensions),
    SURFACE_NO_FILENAME("ruby", "Ruby", REAPER_MIGRATION_EXECUTABLE_SOURCE, ruby_extensions),
    SURFACE_NO_FILENAME("lua", "Lua", REAPER_MIGRATION_EXECUTABLE_SOURCE, lua_extensions),
    SURFACE_NO_FILENAME("zig", "Zig", REAPER_MIGRATION_EXECUTABLE_SOURCE, zig_extensions),
    SURFACE_NO_FILENAME("haskell", "Haskell", REAPER_MIGRATION_EXECUTABLE_SOURCE, haskell_extensions),
    SURFACE_NO_FILENAME("erlang", "Erlang", REAPER_MIGRATION_EXECUTABLE_SOURCE, erlang_extensions),
    SURFACE_NO_FILENAME("elixir", "Elixir", REAPER_MIGRATION_EXECUTABLE_SOURCE, elixir_extensions),
    SURFACE_NO_FILENAME("sql", "SQL", REAPER_MIGRATION_QUERY_SOURCE, sql_extensions),
    SURFACE_NO_FILENAME("bash", "Bash", REAPER_MIGRATION_EXECUTABLE_SOURCE, bash_extensions),
    SURFACE_NO_FILENAME("powershell", "PowerShell", REAPER_MIGRATION_EXECUTABLE_SOURCE, powershell_extensions),
    SURFACE_NO_FILENAME("assembly", "Assembly", REAPER_MIGRATION_TARGET_ARTIFACT, assembly_extensions),
    SURFACE_NO_FILENAME("html", "HTML", REAPER_MIGRATION_DOCUMENT_FORMAT, html_extensions),
    SURFACE_NO_FILENAME("css", "CSS", REAPER_MIGRATION_STYLE_FORMAT, css_extensions),
    SURFACE_NO_FILENAME("json", "JSON", REAPER_MIGRATION_DATA_FORMAT, json_extensions),
    SURFACE_NO_FILENAME("yaml", "YAML", REAPER_MIGRATION_DATA_FORMAT, yaml_extensions),
    SURFACE_NO_FILENAME("markdown", "Markdown", REAPER_MIGRATION_DOCUMENT_FORMAT, markdown_extensions),
    { "dockerfile", "Dockerfile", REAPER_MIGRATION_BUILD_DESCRIPTOR,
      NULL, 0u, dockerfile_names,
      sizeof(dockerfile_names) / sizeof(dockerfile_names[0]), 0 },
    SURFACE_NO_FILENAME("malbolge", "Malbolge", REAPER_MIGRATION_ESOTERIC_SOURCE, malbolge_extensions)
};

#undef SURFACE
#undef SURFACE_NO_FILENAME

static int ascii_equal_fold(const char left, const char right)
{
    unsigned char a = (unsigned char)left;
    unsigned char b = (unsigned char)right;

    if (a >= (unsigned char)'A' && a <= (unsigned char)'Z') {
        a = (unsigned char)(a - (unsigned char)'A' + (unsigned char)'a');
    }
    if (b >= (unsigned char)'A' && b <= (unsigned char)'Z') {
        b = (unsigned char)(b - (unsigned char)'A' + (unsigned char)'a');
    }
    return a == b;
}

static int text_equal_fold(const char *left, const char *right)
{
    size_t index = 0u;

    if (left == NULL || right == NULL) {
        return 0;
    }
    while (left[index] != '\0' && right[index] != '\0') {
        if (!ascii_equal_fold(left[index], right[index])) {
            return 0;
        }
        ++index;
    }
    return left[index] == '\0' && right[index] == '\0';
}

static const char *path_basename(const char *path)
{
    const char *base = path;
    const char *cursor = path;

    while (*cursor != '\0') {
        if (*cursor == '/' || *cursor == '\\') {
            base = cursor + 1;
        }
        ++cursor;
    }
    return base;
}

static int has_suffix_fold(const char *path, const char *suffix)
{
    size_t path_length;
    size_t suffix_length;

    if (path == NULL || suffix == NULL) {
        return 0;
    }
    path_length = strlen(path);
    suffix_length = strlen(suffix);
    if (suffix_length > path_length) {
        return 0;
    }
    return text_equal_fold(path + (path_length - suffix_length), suffix);
}

size_t reaper_migration_surface_count(void)
{
    return sizeof(surfaces) / sizeof(surfaces[0]);
}

const ReaperMigrationSurface *reaper_migration_surface_at(size_t index)
{
    if (index >= reaper_migration_surface_count()) {
        return NULL;
    }
    return &surfaces[index];
}

size_t reaper_migration_surface_lookup_path(
    const char *path,
    const ReaperMigrationSurface **matches,
    size_t capacity)
{
    const char *base;
    size_t match_count = 0u;
    size_t index;

    if (path == NULL || path[0] == '\0') {
        return 0u;
    }

    base = path_basename(path);
    for (index = 0u; index < reaper_migration_surface_count(); ++index) {
        const ReaperMigrationSurface *surface = &surfaces[index];
        size_t extension_index;
        int matched = 0;

        for (extension_index = 0u;
             extension_index < surface->extension_count;
             ++extension_index) {
            if (has_suffix_fold(base, surface->extensions[extension_index])) {
                matched = 1;
                break;
            }
        }
        if (!matched) {
            for (extension_index = 0u;
                 extension_index < surface->filename_count;
                 ++extension_index) {
                if (text_equal_fold(base, surface->filenames[extension_index])) {
                    matched = 1;
                    break;
                }
            }
        }
        if (matched) {
            if (matches != NULL && match_count < capacity) {
                matches[match_count] = surface;
            }
            ++match_count;
        }
    }
    return match_count;
}
