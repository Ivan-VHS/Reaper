#include "reaper/file_format.h"

#define T REAPER_FILE_FORMAT_TEXT
#define G (REAPER_FILE_FORMAT_TEXT | REAPER_FILE_FORMAT_GENERATED)
#define B REAPER_FILE_FORMAT_BINARY
#define S (REAPER_FILE_FORMAT_TEXT | REAPER_FILE_FORMAT_SECRET)
#define FF(ext, id, fam, target, category, bits) \
    { ext, id, fam, target, category, bits }

static const ReaperFileFormatInfo FORMATS[] = {
    FF("Dockerfile", "dockerfile", "container", "docker", REAPER_FILE_KIND_BUILD, T | REAPER_FILE_FORMAT_EXACT_NAME),
    FF("Containerfile", "containerfile", "container", "container", REAPER_FILE_KIND_BUILD, T | REAPER_FILE_FORMAT_EXACT_NAME),
    FF("Makefile", "makefile", "make", "make", REAPER_FILE_KIND_BUILD, T | REAPER_FILE_FORMAT_EXACT_NAME),
    FF("Justfile", "justfile", "task", "just", REAPER_FILE_KIND_BUILD, T | REAPER_FILE_FORMAT_EXACT_NAME),
    FF("Taskfile.yml", "taskfile.yaml", "task", "task", REAPER_FILE_KIND_BUILD, T | REAPER_FILE_FORMAT_EXACT_NAME),
    FF(".env.*", "dotenv.environment", "dotenv", "dotenv", REAPER_FILE_KIND_CONFIGURATION, T | REAPER_FILE_FORMAT_PREFIX_NAME),
    FF(".fixture.*", "test.fixture", "test", "fixture", REAPER_FILE_KIND_TEST_FIXTURE, T | REAPER_FILE_FORMAT_PREFIX_NAME),

    FF(".d.mts", "typescript.declaration-esm", "typescript", "typescript", REAPER_FILE_KIND_HEADER, T),
    FF(".d.cts", "typescript.declaration-cjs", "typescript", "typescript", REAPER_FILE_KIND_HEADER, T),
    FF(".d.ts", "typescript.declaration", "typescript", "typescript", REAPER_FILE_KIND_HEADER, T),
    FF(".sjd.json", "reaper.sjd-json", "sjd", "reaper-data", REAPER_FILE_KIND_DATA, T),
    FF(".sjd.bin", "reaper.sjd-binary", "sjd", "reaper-data", REAPER_FILE_KIND_DATA, B),
    FF(".openapi.yaml", "openapi.yaml", "openapi", "openapi", REAPER_FILE_KIND_SCHEMA, T),
    FF(".openapi.json", "openapi.json", "openapi", "openapi", REAPER_FILE_KIND_SCHEMA, T),
    FF(".swagger.json", "swagger.json", "openapi", "openapi", REAPER_FILE_KIND_SCHEMA, T),
    FF(".fixture.json", "test.fixture-json", "test", "json", REAPER_FILE_KIND_TEST_FIXTURE, T),
    FF(".pb.go", "protobuf.generated-go", "go", "go", REAPER_FILE_KIND_GENERATED_SOURCE, G),
    FF(".pb.c", "protobuf.generated-c", "c", "native-c17", REAPER_FILE_KIND_GENERATED_SOURCE, G),
    FF(".pb.h", "protobuf.generated-c-header", "c", "native-c17", REAPER_FILE_KIND_GENERATED_SOURCE, G),

    FF(".rpr", "reaper.source", "reaper", "reaper", REAPER_FILE_KIND_SOURCE, T),
    FF(".ka", "reaper.source-ukrainian", "reaper", "reaper", REAPER_FILE_KIND_SOURCE, T),
    FF(".most", "reaper.source-most-ru", "reaper", "reaper-profile", REAPER_FILE_KIND_SOURCE, T),
    FF(".most-uk", "reaper.source-most-uk", "reaper", "reaper-profile", REAPER_FILE_KIND_SOURCE, T),
    FF(".gdr", "god-ra.source", "god-ra", "reaper-godra", REAPER_FILE_KIND_SOURCE, T),
    FF(".gdx", "god-ra.exchange", "god-ra", "reaper-godra", REAPER_FILE_KIND_DATA, T),
    FF(".ptl", "pytyliki.source", "pytyliki", "pytyliki-ptl", REAPER_FILE_KIND_SOURCE, T),
    FF(".opl", "oplague.source", "oplague", "oplague-opl", REAPER_FILE_KIND_SOURCE, T),
    FF(".c++", "cpp.source", "cpp", "native-cxx", REAPER_FILE_KIND_SOURCE, T),
    FF(".h++", "cpp.header", "cpp", "native-cxx", REAPER_FILE_KIND_HEADER, T),
    FF(".cpp", "cpp.source", "cpp", "native-cxx", REAPER_FILE_KIND_SOURCE, T),
    FF(".cc", "cpp.source", "cpp", "native-cxx", REAPER_FILE_KIND_SOURCE, T),
    FF(".cxx", "cpp.source", "cpp", "native-cxx", REAPER_FILE_KIND_SOURCE, T),
    FF(".hpp", "cpp.header", "cpp", "native-cxx", REAPER_FILE_KIND_HEADER, T),
    FF(".hh", "cpp.header", "cpp", "native-cxx", REAPER_FILE_KIND_HEADER, T),
    FF(".hxx", "cpp.header", "cpp", "native-cxx", REAPER_FILE_KIND_HEADER, T),
    FF(".ixx", "cpp.module-interface", "cpp", "native-cxx", REAPER_FILE_KIND_MODULE_INTERFACE, T),
    FF(".cppm", "cpp.module-interface", "cpp", "native-cxx", REAPER_FILE_KIND_MODULE_INTERFACE, T),
    FF(".ccm", "cpp.module-interface", "cpp", "native-cxx", REAPER_FILE_KIND_MODULE_INTERFACE, T),
    FF(".mxx", "cpp.module-interface", "cpp", "native-cxx", REAPER_FILE_KIND_MODULE_INTERFACE, T),
    FF(".ipp", "cpp.inline-implementation", "cpp", "native-cxx", REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT, T),
    FF(".tpp", "cpp.template-implementation", "cpp", "native-cxx", REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT, T),
    FF(".inl", "cpp.inline-implementation", "cpp", "native-cxx", REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT, T),
    FF(".c", "c.source", "c", "native-c17", REAPER_FILE_KIND_SOURCE, T),
    FF(".h", "c.header", "c-family", "native-c17", REAPER_FILE_KIND_HEADER, T),
    FF(".rs", "rust.source", "rust", "rustc", REAPER_FILE_KIND_SOURCE, T),
    FF(".go", "go.source", "go", "go", REAPER_FILE_KIND_SOURCE, T),
    FF(".zig", "zig.source", "zig", "zig", REAPER_FILE_KIND_SOURCE, T),
    FF(".nim", "nim.source", "nim", "nim", REAPER_FILE_KIND_SOURCE, T),
    FF(".nims", "nim.script", "nim", "nim", REAPER_FILE_KIND_SCRIPT, T),
    FF(".di", "d.interface", "d", "d", REAPER_FILE_KIND_HEADER, T),
    FF(".d", "d.source", "d", "d", REAPER_FILE_KIND_SOURCE, T),
    FF(".f08", "fortran.source-2008", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".f03", "fortran.source-2003", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".f95", "fortran.source-95", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".f90", "fortran.source-90", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".for", "fortran.source", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".f", "fortran.source", "fortran", "fortran", REAPER_FILE_KIND_SOURCE, T),
    FF(".dpr", "pascal.project", "pascal", "pascal", REAPER_FILE_KIND_SOURCE, T),
    FF(".lpr", "pascal.project", "pascal", "pascal", REAPER_FILE_KIND_SOURCE, T),
    FF(".pas", "pascal.source", "pascal", "pascal", REAPER_FILE_KIND_SOURCE, T),
    FF(".pp", "pascal.source", "pascal", "pascal", REAPER_FILE_KIND_SOURCE, T),
    FF(".S", "assembly.cpp-preprocessed", "assembly", "assembler-cpp", REAPER_FILE_KIND_SOURCE, T | REAPER_FILE_FORMAT_CASE_SENSITIVE),
    FF(".nasm", "assembly.nasm", "assembly", "nasm", REAPER_FILE_KIND_SOURCE, T),
    FF(".masm", "assembly.masm", "assembly", "masm", REAPER_FILE_KIND_SOURCE, T),
    FF(".asm", "assembly.source", "assembly", "assembler", REAPER_FILE_KIND_SOURCE, T),
    FF(".s", "assembly.source", "assembly", "assembler", REAPER_FILE_KIND_SOURCE, T),
    FF(".inc", "assembly.include", "assembly", "assembler", REAPER_FILE_KIND_HEADER, T),

    FF(".java", "java.source", "java", "jvm", REAPER_FILE_KIND_SOURCE, T),
    FF(".kt", "kotlin.source", "kotlin", "kotlin", REAPER_FILE_KIND_SOURCE, T),
    FF(".kts", "kotlin.script", "kotlin", "kotlin", REAPER_FILE_KIND_SCRIPT, T),
    FF(".scala", "scala.source", "scala", "scala", REAPER_FILE_KIND_SOURCE, T),
    FF(".sc", "scala.script", "scala", "scala", REAPER_FILE_KIND_SCRIPT, T),
    FF(".groovy", "groovy.source", "groovy", "groovy", REAPER_FILE_KIND_SOURCE, T),
    FF(".gvy", "groovy.source", "groovy", "groovy", REAPER_FILE_KIND_SOURCE, T),
    FF(".gradle", "gradle.build-script", "groovy", "gradle", REAPER_FILE_KIND_BUILD, T),
    FF(".cs", "csharp.source", "dotnet", "dotnet", REAPER_FILE_KIND_SOURCE, T),
    FF(".fsi", "fsharp.signature", "fsharp", "dotnet", REAPER_FILE_KIND_HEADER, T),
    FF(".fsx", "fsharp.script", "fsharp", "dotnet", REAPER_FILE_KIND_SCRIPT, T),
    FF(".fs", "fsharp.source", "fsharp", "dotnet", REAPER_FILE_KIND_SOURCE, T),
    FF(".vb", "vbnet.source", "dotnet", "dotnet", REAPER_FILE_KIND_SOURCE, T),
    FF(".swift", "swift.source", "swift", "swift", REAPER_FILE_KIND_SOURCE, T),
    FF(".mm", "objective-cpp.source", "objective-cpp", "objc++", REAPER_FILE_KIND_SOURCE, T),
    FF(".m", "objective-c.source", "objective-c", "objc", REAPER_FILE_KIND_SOURCE, T),

    FF(".pyi", "python.type-stub", "python", "python", REAPER_FILE_KIND_HEADER, T),
    FF(".pyx", "cython.source", "cython", "cython", REAPER_FILE_KIND_SOURCE, T),
    FF(".pxd", "cython.declaration", "cython", "cython", REAPER_FILE_KIND_HEADER, T),
    FF(".pxi", "cython.include", "cython", "cython", REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT, T),
    FF(".ipynb", "jupyter.notebook", "jupyter", "jupyter", REAPER_FILE_KIND_DATA, T),
    FF(".py", "python.source", "python", "python", REAPER_FILE_KIND_SOURCE, T),
    FF(".rake", "ruby.task", "ruby", "ruby", REAPER_FILE_KIND_BUILD, T),
    FF(".gemspec", "ruby.gemspec", "ruby", "ruby", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".rb", "ruby.source", "ruby", "ruby", REAPER_FILE_KIND_SOURCE, T),
    FF(".phtml", "php.template", "php", "php", REAPER_FILE_KIND_MARKUP, T),
    FF(".php", "php.source", "php", "php", REAPER_FILE_KIND_SOURCE, T),
    FF(".lua", "lua.source", "lua", "lua", REAPER_FILE_KIND_SOURCE, T),
    FF(".pm", "perl.module", "perl", "perl", REAPER_FILE_KIND_SOURCE, T),
    FF(".pl", "perl.source", "perl", "perl", REAPER_FILE_KIND_SOURCE, T),
    FF(".t", "perl.test", "perl", "perl", REAPER_FILE_KIND_TEST_FIXTURE, T),
    FF(".bash", "shell.bash", "shell", "bash", REAPER_FILE_KIND_SCRIPT, T),
    FF(".zsh", "shell.zsh", "shell", "zsh", REAPER_FILE_KIND_SCRIPT, T),
    FF(".fish", "shell.fish", "shell", "fish", REAPER_FILE_KIND_SCRIPT, T),
    FF(".sh", "shell.posix", "shell", "posix-shell", REAPER_FILE_KIND_SCRIPT, T),
    FF(".psm1", "powershell.module", "powershell", "powershell", REAPER_FILE_KIND_SCRIPT, T),
    FF(".psd1", "powershell.manifest", "powershell", "powershell", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".ps1", "powershell.script", "powershell", "powershell", REAPER_FILE_KIND_SCRIPT, T),
    FF(".bat", "windows.batch", "windows-cmd", "cmd", REAPER_FILE_KIND_SCRIPT, T),
    FF(".cmd", "windows.command", "windows-cmd", "cmd", REAPER_FILE_KIND_SCRIPT, T),

    FF(".mts", "typescript.esm", "typescript", "typescript", REAPER_FILE_KIND_SOURCE, T),
    FF(".cts", "typescript.cjs", "typescript", "typescript", REAPER_FILE_KIND_SOURCE, T),
    FF(".tsx", "typescript.jsx", "typescript", "typescript", REAPER_FILE_KIND_SOURCE, T),
    FF(".ts", "typescript.source", "typescript", "typescript", REAPER_FILE_KIND_SOURCE, T),
    FF(".mjs", "javascript.esm", "javascript", "javascript", REAPER_FILE_KIND_SOURCE, T),
    FF(".cjs", "javascript.commonjs", "javascript", "javascript", REAPER_FILE_KIND_SOURCE, T),
    FF(".jsx", "javascript.jsx", "javascript", "javascript", REAPER_FILE_KIND_SOURCE, T),
    FF(".js", "javascript.source", "javascript", "javascript", REAPER_FILE_KIND_SOURCE, T),
    FF(".vue", "vue.component", "vue", "web", REAPER_FILE_KIND_UI_COMPONENT, T),
    FF(".svelte", "svelte.component", "svelte", "web", REAPER_FILE_KIND_UI_COMPONENT, T),
    FF(".astro", "astro.component", "astro", "web", REAPER_FILE_KIND_UI_COMPONENT, T),
    FF(".scss", "css.scss", "css", "css", REAPER_FILE_KIND_STYLE, T),
    FF(".sass", "css.sass", "css", "css", REAPER_FILE_KIND_STYLE, T),
    FF(".less", "css.less", "css", "css", REAPER_FILE_KIND_STYLE, T),
    FF(".styl", "css.stylus", "css", "css", REAPER_FILE_KIND_STYLE, T),
    FF(".css", "css.stylesheet", "css", "css", REAPER_FILE_KIND_STYLE, T),
    FF(".html", "html.document", "html", "html", REAPER_FILE_KIND_MARKUP, T),
    FF(".htm", "html.document", "html", "html", REAPER_FILE_KIND_MARKUP, T),

    FF(".sjd", "reaper.sjd", "sjd", "reaper-data", REAPER_FILE_KIND_DATA, T),
    FF(".jsonl", "json.lines", "json", "jsonl", REAPER_FILE_KIND_DATA_STREAM, T),
    FF(".ndjson", "json.newline-delimited", "json", "jsonl", REAPER_FILE_KIND_DATA_STREAM, T),
    FF(".jsonc", "json.comments", "json", "jsonc", REAPER_FILE_KIND_DATA, T),
    FF(".json5", "json5", "json", "json5", REAPER_FILE_KIND_DATA, T),
    FF(".json", "json", "json", "json", REAPER_FILE_KIND_DATA, T),
    FF(".yaml", "yaml", "yaml", "yaml", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".yml", "yaml", "yaml", "yaml", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".toml", "toml", "toml", "toml", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".xslt", "xml.xslt", "xml", "xml", REAPER_FILE_KIND_SCHEMA, T),
    FF(".xsd", "xml.xsd", "xml", "xml", REAPER_FILE_KIND_SCHEMA, T),
    FF(".xsl", "xml.xsl", "xml", "xml", REAPER_FILE_KIND_SCHEMA, T),
    FF(".xml", "xml", "xml", "xml", REAPER_FILE_KIND_DATA, T),
    FF(".tsv", "text.tab-separated", "tabular", "tsv", REAPER_FILE_KIND_DATA, T),
    FF(".csv", "text.comma-separated", "tabular", "csv", REAPER_FILE_KIND_DATA, T),
    FF(".proto", "protobuf.schema", "protobuf", "protobuf", REAPER_FILE_KIND_SCHEMA, T),
    FF(".graphql", "graphql.schema-or-query", "graphql", "graphql", REAPER_FILE_KIND_SCHEMA, T),
    FF(".gql", "graphql.schema-or-query", "graphql", "graphql", REAPER_FILE_KIND_SCHEMA, T),
    FF(".avsc", "avro.schema", "avro", "avro", REAPER_FILE_KIND_SCHEMA, T),
    FF(".thrift", "thrift.idl", "thrift", "thrift", REAPER_FILE_KIND_SCHEMA, T),
    FF(".prisma", "prisma.schema", "prisma", "prisma", REAPER_FILE_KIND_SCHEMA, T),
    FF(".sql", "sql.source", "sql", "sql", REAPER_FILE_KIND_SOURCE, T),
    FF(".env", "dotenv", "dotenv", "dotenv", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".ini", "ini", "ini", "ini", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".cfg", "generic.config", "config", "text", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".conf", "generic.config", "config", "text", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".properties", "java.properties", "properties", "properties", REAPER_FILE_KIND_CONFIGURATION, T),
    FF(".lock", "dependency.lock", "lock", "package-manager", REAPER_FILE_KIND_GENERATED_METADATA, G),
    FF(".tfvars", "terraform.variables", "terraform", "terraform", REAPER_FILE_KIND_INFRASTRUCTURE, T),
    FF(".tf", "terraform.configuration", "terraform", "terraform", REAPER_FILE_KIND_INFRASTRUCTURE, T),
    FF(".hcl", "hcl", "hcl", "hcl", REAPER_FILE_KIND_INFRASTRUCTURE, T),
    FF(".nix", "nix.expression", "nix", "nix", REAPER_FILE_KIND_INFRASTRUCTURE, T),
    FF(".mk", "make.include", "make", "make", REAPER_FILE_KIND_BUILD, T),
    FF(".mdx", "markdown.mdx", "markdown", "markdown", REAPER_FILE_KIND_DOCUMENTATION, T),
    FF(".md", "markdown", "markdown", "markdown", REAPER_FILE_KIND_DOCUMENTATION, T),
    FF(".rst", "restructuredtext", "documentation", "rst", REAPER_FILE_KIND_DOCUMENTATION, T),
    FF(".adoc", "asciidoc", "documentation", "asciidoc", REAPER_FILE_KIND_DOCUMENTATION, T),
    FF(".asciidoc", "asciidoc", "documentation", "asciidoc", REAPER_FILE_KIND_DOCUMENTATION, T),
    FF(".txt", "plain-text", "text", "text", REAPER_FILE_KIND_DATA, T),
    FF(".log", "runtime-log", "log", "text", REAPER_FILE_KIND_DATA, T),
    FF(".snap", "test.snapshot", "test", "snapshot", REAPER_FILE_KIND_TEST_FIXTURE, T),
    FF(".golden", "test.golden", "test", "golden", REAPER_FILE_KIND_TEST_FIXTURE, T),

    FF(".o", "object.elf", "native-artifact", "linker", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".obj", "object.pe", "native-artifact", "linker", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".a", "archive.static", "native-artifact", "linker", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".lib", "archive.static", "native-artifact", "linker", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".so", "library.shared", "native-artifact", "loader", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".dylib", "library.shared", "native-artifact", "loader", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".dll", "library.shared", "native-artifact", "loader", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".exe", "executable.pe", "native-artifact", "loader", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".class", "java.bytecode", "jvm-artifact", "jvm", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".jar", "java.archive", "jvm-artifact", "jvm", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".pyc", "python.bytecode", "python-artifact", "python", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".sqlite", "sqlite.database", "database-artifact", "sqlite", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".dump", "data.dump", "data-artifact", "archive", REAPER_FILE_KIND_BINARY_ARTIFACT, B),
    FF(".pem", "private-key-or-certificate", "secret", "deny-by-default", REAPER_FILE_KIND_SECRET_MATERIAL, S),
    FF(".key", "private-key", "secret", "deny-by-default", REAPER_FILE_KIND_SECRET_MATERIAL, S),
    FF(".p12", "pkcs12-container", "secret", "deny-by-default", REAPER_FILE_KIND_SECRET_MATERIAL, B | REAPER_FILE_FORMAT_SECRET),
    FF(".pfx", "pkcs12-container", "secret", "deny-by-default", REAPER_FILE_KIND_SECRET_MATERIAL, B | REAPER_FILE_FORMAT_SECRET)
};

#undef FF
#undef T
#undef G
#undef B
#undef S

static const ReaperFileFormatInfo *const FIXTURE_PREFIX = &FORMATS[6];
static const ReaperFileFormatInfo *const ENV_PREFIX = &FORMATS[5];

static unsigned char ascii_lower(unsigned char value) {
    if (value >= (unsigned char)'A' && value <= (unsigned char)'Z')
        return (unsigned char)(value + (unsigned char)('a' - 'A'));
    return value;
}

static int ascii_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    while (*left != '\0' && *right != '\0') {
        if (ascii_lower((unsigned char)*left) != ascii_lower((unsigned char)*right))
            return 0;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

static int ascii_starts_with(const char *value, const char *prefix) {
    if (value == NULL || prefix == NULL) return 0;
    while (*prefix != '\0') {
        if (*value == '\0' ||
            ascii_lower((unsigned char)*value) != ascii_lower((unsigned char)*prefix))
            return 0;
        ++value;
        ++prefix;
    }
    return 1;
}

static int ascii_contains(const char *value, const char *needle) {
    const char *cursor;
    if (value == NULL || needle == NULL || needle[0] == '\0') return 0;
    for (cursor = value; *cursor != '\0'; ++cursor) {
        if (ascii_starts_with(cursor, needle)) return 1;
    }
    return 0;
}

static int ascii_ends_with(const char *value, const char *suffix, int case_sensitive) {
    size_t value_length = 0U;
    size_t suffix_length = 0U;
    size_t offset;
    if (value == NULL || suffix == NULL) return 0;
    while (value[value_length] != '\0') ++value_length;
    while (suffix[suffix_length] != '\0') ++suffix_length;
    if (suffix_length > value_length) return 0;
    offset = value_length - suffix_length;
    return case_sensitive
        ? strcmp(value + offset, suffix) == 0
        : ascii_equal(value + offset, suffix);
}

size_t reaper_file_format_count(void) {
    return sizeof(FORMATS) / sizeof(FORMATS[0]);
}

const ReaperFileFormatInfo *reaper_file_format_at(size_t index) {
    return index < reaper_file_format_count() ? &FORMATS[index] : NULL;
}

int reaper_file_format_has_flag(
    const ReaperFileFormatInfo *format, ReaperFileFormatFlags flag
) {
    size_t index;
    if (format == NULL) return 0;
    for (index = 0U; index < reaper_file_format_count(); ++index) {
        if (format == &FORMATS[index])
            return (format->flags & (uint32_t)flag) != 0U;
    }
    return 0;
}

const ReaperFileFormatInfo *reaper_file_format_find_suffix(const char *suffix) {
    size_t index;
    if (suffix == NULL || suffix[0] == '\0') return NULL;
    for (index = 0U; index < reaper_file_format_count(); ++index) {
        const ReaperFileFormatInfo *format = &FORMATS[index];
        if ((format->flags & (REAPER_FILE_FORMAT_EXACT_NAME |
                              REAPER_FILE_FORMAT_PREFIX_NAME)) != 0U)
            continue;
        if (ascii_equal(suffix, format->extension_or_name) &&
            (format->flags & REAPER_FILE_FORMAT_CASE_SENSITIVE) == 0U)
            return format;
        if ((format->flags & REAPER_FILE_FORMAT_CASE_SENSITIVE) != 0U &&
            strcmp(suffix, format->extension_or_name) == 0)
            return format;
    }
    return NULL;
}

const ReaperFileFormatInfo *reaper_file_format_for_path(const char *path) {
    const char *basename;
    size_t path_length = 0U;
    size_t best_length = 0U;
    size_t index;
    const ReaperFileFormatInfo *best = NULL;
    if (path == NULL || path[0] == '\0') return NULL;
    while (path[path_length] != '\0' &&
           path_length <= REAPER_FILE_FORMAT_MAX_PATH_BYTES)
        ++path_length;
    if (path_length == 0U || path_length > REAPER_FILE_FORMAT_MAX_PATH_BYTES)
        return NULL;

    basename = path;
    for (index = 0U; index < path_length; ++index) {
        if (path[index] == '/' || path[index] == '\\')
            basename = path + index + 1U;
    }
    if (basename[0] == '\0') return NULL;

    for (index = 0U; index < reaper_file_format_count(); ++index) {
        const ReaperFileFormatInfo *format = &FORMATS[index];
        if ((format->flags & REAPER_FILE_FORMAT_EXACT_NAME) != 0U &&
            ascii_equal(basename, format->extension_or_name))
            return format;
    }
    if (ascii_starts_with(basename, ".env.")) return ENV_PREFIX;
    if (ascii_contains(basename, ".fixture.")) return FIXTURE_PREFIX;

    for (index = 0U; index < reaper_file_format_count(); ++index) {
        const ReaperFileFormatInfo *format = &FORMATS[index];
        size_t suffix_length = 0U;
        int case_sensitive =
            (format->flags & REAPER_FILE_FORMAT_CASE_SENSITIVE) != 0U;
        if ((format->flags & (REAPER_FILE_FORMAT_EXACT_NAME |
                              REAPER_FILE_FORMAT_PREFIX_NAME)) != 0U)
            continue;
        while (format->extension_or_name[suffix_length] != '\0')
            ++suffix_length;
        if (suffix_length > best_length &&
            ascii_ends_with(basename, format->extension_or_name, case_sensitive)) {
            best = format;
            best_length = suffix_length;
        }
    }
    return best;
}

static int ascii_equal_n(const char *value, size_t length, const char *expected) {
    size_t expected_length = 0U;
    size_t index;
    if (value == NULL || expected == NULL) return 0;
    while (expected[expected_length] != '\0') ++expected_length;
    if (length != expected_length) return 0;
    for (index = 0U; index < length; ++index) {
        if (ascii_lower((unsigned char)value[index]) !=
            ascii_lower((unsigned char)expected[index])) return 0;
    }
    return 1;
}

int reaper_file_path_is_test(const char *path) {
    size_t path_length = 0U;
    size_t start = 0U;
    size_t index;
    const char *basename;
    const ReaperFileFormatInfo *format;
    if (path == NULL || path[0] == '\0') return 0;
    while (path[path_length] != '\0' &&
           path_length <= REAPER_FILE_FORMAT_MAX_PATH_BYTES) ++path_length;
    if (path_length == 0U || path_length > REAPER_FILE_FORMAT_MAX_PATH_BYTES) return 0;
    format = reaper_file_format_for_path(path);
    if (format != NULL && format->kind == REAPER_FILE_KIND_TEST_FIXTURE) return 1;
    basename = path;
    for (index = 0U; index < path_length; ++index) {
        if (path[index] == '/' || path[index] == '\\\\') basename = path + index + 1U;
        if (path[index] == '/' || path[index] == '\\\\') {
            if (ascii_equal_n(path + start, index - start, "test") ||
                ascii_equal_n(path + start, index - start, "tests") ||
                ascii_equal_n(path + start, index - start, "spec") ||
                ascii_equal_n(path + start, index - start, "specs") ||
                ascii_equal_n(path + start, index - start, "fixtures") ||
                ascii_equal_n(path + start, index - start, "conformance") ||
                ascii_equal_n(path + start, index - start, "integration") ||
                ascii_equal_n(path + start, index - start, "__tests__")) return 1;
            start = index + 1U;
        }
    }
    if (ascii_starts_with(basename, "test_")) return 1;
    if (ascii_contains(basename, ".test.") ||
        ascii_contains(basename, ".spec.") ||
        ascii_contains(basename, ".fixture.")) return 1;
    return ascii_ends_with(basename, "_test.py", 0) ||
           ascii_ends_with(basename, "_test.go", 0);
}

const char *reaper_file_kind_name(ReaperFileKind kind) {
    switch (kind) {
        case REAPER_FILE_KIND_SOURCE: return "source";
        case REAPER_FILE_KIND_HEADER: return "header";
        case REAPER_FILE_KIND_MODULE_INTERFACE: return "module-interface";
        case REAPER_FILE_KIND_IMPLEMENTATION_FRAGMENT: return "implementation-fragment";
        case REAPER_FILE_KIND_SCRIPT: return "script";
        case REAPER_FILE_KIND_UI_COMPONENT: return "ui-component";
        case REAPER_FILE_KIND_MARKUP: return "markup";
        case REAPER_FILE_KIND_STYLE: return "style";
        case REAPER_FILE_KIND_DATA: return "data";
        case REAPER_FILE_KIND_DATA_STREAM: return "data-stream";
        case REAPER_FILE_KIND_SCHEMA: return "schema";
        case REAPER_FILE_KIND_CONFIGURATION: return "configuration";
        case REAPER_FILE_KIND_BUILD: return "build";
        case REAPER_FILE_KIND_INFRASTRUCTURE: return "infrastructure";
        case REAPER_FILE_KIND_DOCUMENTATION: return "documentation";
        case REAPER_FILE_KIND_TEST_FIXTURE: return "test-fixture";
        case REAPER_FILE_KIND_GENERATED_SOURCE: return "generated-source";
        case REAPER_FILE_KIND_GENERATED_METADATA: return "generated-metadata";
        case REAPER_FILE_KIND_BINARY_ARTIFACT: return "binary-artifact";
        case REAPER_FILE_KIND_SECRET_MATERIAL: return "secret-material";
        case REAPER_FILE_KIND_UNKNOWN:
        default: return "unknown";
    }
}
