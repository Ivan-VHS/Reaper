#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SCHEMA "ivan-vhs.original-call-audit.v1"
#define MAX_LINE 65536

static const char *const skipped_dirs[] = {
    ".git", ".venv", "venv", "node_modules", "vendor", "build", "dist",
    "target", "out", "coverage", "__pycache__", ".pytest_cache", ".mypy_cache",
    ".security-audit", ".federation", NULL
};
static const char *const source_extensions[] = {
    ".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".rs", ".py", ".pyi",
    ".js", ".mjs", ".cjs", ".ts", ".tsx", ".jsx", ".go", ".cs", ".java", ".kt",
    ".kts", ".swift", ".php", ".sql", ".sh", ".bash", ".ps1", ".lua", ".zig",
    ".hs", ".lhs", ".erl", ".hrl", ".rpr", ".ka", ".s", ".asm", ".ld", NULL
};
static const char *const manifest_names[] = {
    "CMakeLists.txt", "Makefile", "GNUmakefile", "pyproject.toml", "setup.py",
    "setup.cfg", "requirements.txt", "Cargo.toml", "go.mod", "package.json",
    "composer.json", "Gemfile", "Podfile", "Package.swift", "vcpkg.json",
    "conanfile.py", "conanfile.txt", "meson.build", "pom.xml", "build.gradle",
    "build.gradle.kts", "Directory.Build.props", "global.json", "NuGet.Config",
    "Pipfile", "Pipfile.lock", "Cargo.lock", "package-lock.json", "pnpm-lock.yaml",
    ".gitmodules", "yarn.lock", "poetry.lock", "uv.lock", "requirements-dev.txt", NULL
};

typedef struct {
    FILE *out;
    const char *repo;
    unsigned long files_seen, inspectable_files, source_files, manifest_files;
    unsigned long records, skipped_inputs;
    int io_errors;
} Audit;

static bool in_list(const char *value, const char *const *list) {
    for (size_t i = 0; list[i] != NULL; ++i) if (strcmp(value, list[i]) == 0) return true;
    return false;
}
static bool ends_with(const char *s, const char *suffix) {
    size_t a = strlen(s), b = strlen(suffix);
    return a >= b && strcmp(s + a - b, suffix) == 0;
}
static bool is_source(const char *name) {
    for (size_t i = 0; source_extensions[i] != NULL; ++i)
        if (ends_with(name, source_extensions[i])) return true;
    return false;
}
static bool is_manifest(const char *path) {
    const char *name = strrchr(path, '/');
    return in_list(name ? name + 1 : path, manifest_names);
}
static bool is_config(const char *name) {
    return ends_with(name, ".json") || ends_with(name, ".toml") ||
           ends_with(name, ".yml") || ends_with(name, ".yaml") ||
           ends_with(name, ".cmake") || ends_with(name, ".html") ||
           ends_with(name, ".css") || ends_with(name, ".qss");
}
static bool join_path(char *out, size_t capacity, const char *left, const char *right) {
    size_t a = strlen(left), b = strlen(right);
    if (a + 1U + b + 1U > capacity) return false;
    memcpy(out, left, a); out[a] = '/';
    memcpy(out + a + 1U, right, b); out[a + 1U + b] = '\0';
    return true;
}
static bool is_test_path(const char *p) {
    return strstr(p, "/test/") || strstr(p, "/tests/") ||
           strstr(p, "/fixture/") || strstr(p, "/fixtures/") ||
           strncmp(p, "test/", 5U) == 0 || strncmp(p, "tests/", 6U) == 0 ||
           strncmp(p, "fixture/", 8U) == 0 || strncmp(p, "fixtures/", 9U) == 0 ||
           strstr(p, "_test.") || strstr(p, ".test.");
}
static void json_string(FILE *out, const char *s) {
    fputc('"', out);
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        switch (*p) {
            case '"': fputs("\\\"", out); break;
            case '\\': fputs("\\\\", out); break;
            case '\b': fputs("\\b", out); break;
            case '\f': fputs("\\f", out); break;
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            default:
                if (*p < 0x20) fprintf(out, "\\u%04x", (unsigned)*p);
                else fputc(*p, out);
        }
    }
    fputc('"', out);
}
static bool contains(const char *s, const char *needle) { return strstr(s, needle) != NULL; }
static void emit_record(Audit *a, const char *path, unsigned long no,
                        const char *kind, const char *symbol, const char *classification,
                        const char *excerpt) {
    if (a->records) fputc('\n', a->out);
    fputs("{\"schema\":", a->out); json_string(a->out, SCHEMA);
    fputs(",\"repo\":", a->out); json_string(a->out, a->repo);
    fputs(",\"path\":", a->out); json_string(a->out, path);
    fprintf(a->out, ",\"line\":%lu,\"kind\":", no); json_string(a->out, kind);
    fputs(",\"symbol\":", a->out); json_string(a->out, symbol);
    fputs(",\"scope\":", a->out);
    json_string(a->out, is_test_path(path) ? "test_or_fixture" : "production_or_shared");
    fputs(",\"classification\":", a->out); json_string(a->out, classification);
    fputs(",\"excerpt\":", a->out);
    char text[512]; size_t n = strlen(excerpt);
    while (n && (excerpt[n-1] == '\n' || excerpt[n-1] == '\r')) --n;
    if (n >= sizeof text) n = sizeof text - 1U;
    memcpy(text, excerpt, n); text[n] = '\0'; json_string(a->out, text);
    fputc('}', a->out); ++a->records;
}
static void emit_file(Audit *a, const char *path, const char *kind) {
    emit_record(a, path, 0U, kind, "", "inventory_only", "");
}
static bool is_standard_include(const char *line) {
    static const char *const std[] = {
        "assert.h", "ctype.h", "errno.h", "float.h", "inttypes.h", "limits.h",
        "math.h", "setjmp.h", "signal.h", "stdarg.h", "stdbool.h", "stddef.h",
        "stdint.h", "stdio.h", "stdlib.h", "string.h", "time.h", "wchar.h",
        "wctype.h", "dirent.h", "fcntl.h", "pthread.h", "sys/", "windows.h", "unistd.h", NULL
    };
    for (size_t i = 0; std[i] != NULL; ++i) if (contains(line, std[i])) return true;
    return false;
}
static void scan_line(Audit *a, const char *path, unsigned long no, const char *line) {
    if (contains(line, "#include <") || contains(line, "#include \""))
        emit_record(a, path, no, "include", "C/C++ header",
                    is_standard_include(line) ? "standard_or_platform_contract" : "source_or_external_header_candidate", line);
    if (contains(line, "import ") || contains(line, "from ") || contains(line, "require(") ||
        contains(line, "require ") || contains(line, "extern crate ") || contains(line, "use ") ||
        contains(line, "import\t")) {
        const char *cls = "language_import_candidate";
        if (contains(line, "from .") || contains(line, "from crate::") || contains(line, "use crate::") ||
            contains(line, "use super::") || contains(line, "require('./") || contains(line, "require(\"./") ||
            contains(line, "from './") || contains(line, "from \"./") || contains(line, "from \"../") ||
            contains(line, "from '../")) cls = "first_party_relative_import";
        emit_record(a, path, no, "import", "language import/use/require", cls, line);
    }
    if (contains(line, "ctypes.CDLL") || contains(line, "ctypes.WinDLL") || contains(line, "ctypes.PyDLL") ||
        contains(line, "dlopen(") || contains(line, "LoadLibrary") || contains(line, "GetProcAddress"))
        emit_record(a, path, no, "dynamic_library_load", "ctypes/dlopen/LoadLibrary", "trusted_native_code_boundary", line);
    if (contains(line, "subprocess.") || contains(line, "os.system(") || contains(line, "os.popen(") ||
        contains(line, "popen(") || contains(line, "execve(") || contains(line, "execvp(") ||
        contains(line, "system(") || contains(line, "Command::new("))
        emit_record(a, path, no, "process_spawn", "subprocess/system/exec/Command", "host_process_boundary", line);
    if (contains(line, "requests.get(") || contains(line, "requests.post(") || contains(line, "urllib.request") ||
        contains(line, "http.client") || contains(line, "reqwest::") || contains(line, "ureq::") ||
        contains(line, "fetch(") || contains(line, "curl ") || contains(line, "wget ") || contains(line, "socket.socket"))
        emit_record(a, path, no, "network_access", "HTTP/socket/client", "network_provider_or_protocol_boundary", line);
    if (contains(line, "sqlite3") || contains(line, "rusqlite") || contains(line, "QSqlDatabase") ||
        contains(line, "psycopg") || contains(line, "postgres") || contains(line, "libpq"))
        emit_record(a, path, no, "database_access", "SQLite/PostgreSQL adapter", "storage_provider_boundary", line);
    if (contains(line, "tkinter") || contains(line, "QApplication") || contains(line, "QWidget") ||
        contains(line, "Qt6::") || contains(line, "find_package(Qt") || contains(line, "slint::") ||
        contains(line, "slint-build") || contains(line, "egui::") || contains(line, "gtk::"))
        emit_record(a, path, no, "ui_framework", "Tk/Qt/Slint/GTK/egui", "framework_replacement_candidate", line);
    if (contains(line, "z3::") || contains(line, "import z3") || contains(line, "z3-solver") ||
        contains(line, "Solver()") || contains(line, "Optimize()"))
        emit_record(a, path, no, "formal_solver", "Z3/SMT solver", "formal_backend_boundary", line);
    if (contains(line, "find_package(") || contains(line, "FetchContent_Declare(") ||
        contains(line, "ExternalProject_Add(") || contains(line, "pkg_check_modules(") ||
        contains(line, "target_link_libraries(") || contains(line, "add_subdirectory("))
        emit_record(a, path, no, "build_dependency", "CMake package/link declaration", "build_time_dependency", line);
    if (contains(line, "pip install ") || contains(line, "python -m pip") || contains(line, "PyInstaller") ||
        contains(line, "npm install") || contains(line, "cargo add") || contains(line, "git+https://") ||
        contains(line, "git clone ") || contains(line, "https://github.com/") || contains(line, "uses: "))
        emit_record(a, path, no, "package_or_remote_source", "package manager/remote source", "supply_chain_candidate", line);
    if (contains(line, "REAPER_SOURCE_DIR") || contains(line, "reaper_ffi") ||
        contains(line, "git+https://github.com/Ivan-VHS/Reaper"))
        emit_record(a, path, no, "first_party_bridge", "Reaper cross-repository integration", "first_party_versioned_contract", line);
    if (contains(line, "pytyliki-dsp") || contains(line, "ventusample_pytyliki_dsp"))
        emit_record(a, path, no, "compatibility_source", "Pytyliki DSP compatibility source", "first_party_code_reuse_candidate", line);
    if (contains(line, "#pragma comment(lib") || contains(line, "-lssl") || contains(line, "-lcrypto") ||
        contains(line, "-lpthread") || contains(line, "-lsqlite3"))
        emit_record(a, path, no, "linker_dependency", "native linker library", "platform_or_external_link_boundary", line);
    if (contains(line, "gh api ") || contains(line, "gh pr ") || contains(line, "gh repo ") ||
        contains(line, "jq ") || contains(line, "psql ") || contains(line, "sqlite3 ") ||
        contains(line, "cargo build") || contains(line, "cargo test") || contains(line, "npm install") ||
        contains(line, "gradle ") || contains(line, "swiftc ") || contains(line, "dotnet "))
        emit_record(a, path, no, "external_tool_invocation", "host CLI/toolchain", "tooling_or_provider_boundary", line);
    if (contains(line, "ioctl(") || contains(line, "mmap(") || contains(line, "DeviceIoControl(") ||
        contains(line, "SetupDi") || contains(line, "CreateFileW(") || contains(line, "syscall(") ||
        contains(line, "EFI_") || contains(line, "ACPI_"))
        emit_record(a, path, no, "platform_api", "OS/kernel/firmware API", "platform_contract_not_a_drop_in_dependency", line);
}
static void scan_manifest(Audit *a, const char *path, unsigned long no, const char *line,
                          bool *toml_deps, bool *json_deps, int *json_depth) {
    char copy[2048]; size_t n = strlen(line);
    if (n >= sizeof copy) n = sizeof copy - 1U;
    memcpy(copy, line, n); copy[n] = '\0';
    char *p = copy; while (*p == ' ' || *p == '\t') ++p;
    if (!*p || *p == '#' || *p == '/' || *p == '*') return;
    if (ends_with(path, ".toml")) {
        if (*p == '[') *toml_deps = contains(p, "[dependencies]") ||
            contains(p, "[dev-dependencies]") || contains(p, "[build-dependencies]") ||
            (contains(p, "[target.") && contains(p, ".dependencies]"));
        else if (*toml_deps) {
            char *eq = strchr(p, '=');
            if (eq) { *eq = '\0'; while (eq > p && (eq[-1] == ' ' || eq[-1] == '\t')) *--eq = '\0';
                if (*p) emit_record(a, path, no, "package_declaration", p, "manifest_declared_dependency", line); }
        }
    }
    if (ends_with(path, ".json")) {
        if (contains(p, "\"dependencies\"") || contains(p, "\"devDependencies\"") ||
            contains(p, "\"optionalDependencies\"")) {
            *json_deps = strchr(p, '{') != NULL; *json_depth = 1; return;
        }
        if (*json_deps && *json_depth > 0) {
            char *q = strchr(p, '"');
            if (q && *json_depth == 1) { char *end = strchr(q + 1, '"'); char *colon = end ? strchr(end + 1, ':') : NULL;
                if (end && colon) { *end = '\0'; emit_record(a, path, no, "package_declaration", q + 1, "manifest_declared_dependency", line); } }
            for (const char *c = p; *c; ++c) { if (*c == '{') ++*json_depth; else if (*c == '}') --*json_depth; }
            if (*json_depth <= 0) { *json_deps = false; *json_depth = 0; }
        }
    }
    const char *name = strrchr(path, '/'); name = name ? name + 1 : path;
    if (strncmp(name, "requirements", 11U) == 0 && ends_with(name, ".txt") && *p != '-') {
        char *end = p; while (*end && *end != '=' && *end != '<' && *end != '>' && *end != '[' && *end != ';' && *end != ' ' && *end != '\t') ++end;
        if (end > p) { char saved = *end; *end = '\0'; emit_record(a, path, no, "package_declaration", p, "manifest_declared_dependency", line); *end = saved; }
    }
    if (contains(p, ".package(url:") || contains(p, "PackageReference Include=") ||
        contains(p, "require ") || contains(p, "require(") || contains(p, "go get "))
        emit_record(a, path, no, "package_declaration", "language package manifest", "manifest_declared_dependency", line);
}
static void scan_file(Audit *a, const char *full, const char *relative) {
    FILE *fp = fopen(full, "rb"); if (!fp) { ++a->io_errors; return; }
    ++a->files_seen;
    bool source = is_source(full), manifest = is_manifest(full) || is_config(full);
    if (source) ++a->source_files; if (manifest) ++a->manifest_files;
    if (!source && !manifest) { fclose(fp); return; }
    ++a->inspectable_files; emit_file(a, relative, source ? "source_file" : "manifest_or_config");
    char line[MAX_LINE + 2U];
    unsigned long no = 0;
    bool toml_deps = false, json_deps = false;
    int json_depth = 0;
    struct stat file_info;
    if (fstat(fileno(fp), &file_info) == 0 &&
        file_info.st_size > (off_t)(64U * 1024U * 1024U)) {
        ++a->skipped_inputs;
        fclose(fp);
        return;
    }
    while (fgets(line, (int)sizeof line, fp) != NULL) {
        ++no;
        size_t length = strlen(line);
        if (length == sizeof line - 1U && length > 0U && line[length - 1U] != '\n') {
            int ch;
            while ((ch = fgetc(fp)) != EOF && ch != '\n') { }
            continue;
        }
        if (length == 0U) {
            ++a->skipped_inputs;
            break;
        }
        scan_line(a, relative, no, line);
        if (manifest) scan_manifest(a, relative, no, line, &toml_deps, &json_deps, &json_depth);
    }
    fclose(fp);
}
static void walk(Audit *a, const char *base, const char *relative) {
    char dirpath[PATH_MAX * 2U];
    if (relative[0]) { if (!join_path(dirpath, sizeof dirpath, base, relative)) { ++a->io_errors; return; } }
    else { size_t n = strlen(base); if (n + 1U > sizeof dirpath) { ++a->io_errors; return; } memcpy(dirpath, base, n + 1U); }
    DIR *dir = opendir(dirpath); if (!dir) { ++a->io_errors; return; }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        if (in_list(entry->d_name, skipped_dirs)) continue;
        char rel[PATH_MAX], full[PATH_MAX * 2U];
        if (relative[0]) { if (!join_path(rel, sizeof rel, relative, entry->d_name)) { ++a->io_errors; continue; } }
        else { size_t n = strlen(entry->d_name); if (n + 1U > sizeof rel) { ++a->io_errors; continue; } memcpy(rel, entry->d_name, n + 1U); }
        if (!join_path(full, sizeof full, base, rel)) { ++a->io_errors; continue; }
        struct stat st; if (lstat(full, &st) != 0) { ++a->io_errors; continue; }
        if (S_ISDIR(st.st_mode)) walk(a, base, rel);
        else if (S_ISREG(st.st_mode)) {
            ++a->files_seen;
            if (is_source(entry->d_name) || is_manifest(entry->d_name) || is_config(entry->d_name)) {
                --a->files_seen; scan_file(a, full, rel);
            }
        }
    }
    closedir(dir);
}
static const char *arg_value(int argc, char **argv, const char *key) {
    for (int i = 1; i + 1 < argc; ++i) if (!strcmp(argv[i], key)) return argv[i + 1];
    return NULL;
}
int main(int argc, char **argv) {
    const char *root = arg_value(argc, argv, "--root"), *repo = arg_value(argc, argv, "--repo");
    const char *output = arg_value(argc, argv, "--output");
    if (!root) root = "."; if (!repo) repo = "unknown";
    char resolved[PATH_MAX]; if (!realpath(root, resolved)) { fprintf(stderr, "cannot resolve root: %s\n", strerror(errno)); return 2; }
    FILE *out = stdout; if (output) { out = fopen(output, "wb"); if (!out) { fprintf(stderr, "cannot open output: %s\n", strerror(errno)); return 2; } }
    Audit a = {0}; a.out = out; a.repo = repo; walk(&a, resolved, "");
    if (out != stdout) fclose(out);
    fprintf(stderr, "repo=%s tracked_files=%lu inspected_files=%lu source_files=%lu manifests=%lu findings=%lu skipped_inputs=%lu io_errors=%d\n",
            repo, a.files_seen, a.inspectable_files, a.source_files, a.manifest_files, a.records, a.skipped_inputs, a.io_errors);
    return a.io_errors ? 1 : 0;
}
