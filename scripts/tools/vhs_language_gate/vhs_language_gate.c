#include "vhs_language_gate.h"

#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_LIMIT 4096U
#define DEPTH_LIMIT 48U
#define TEXT_LIMIT 256U
#define LANGUAGE_LIMIT 64U
#define PATH_LIMIT 4096U

typedef enum token_kind { TOK_OBJECT, TOK_ARRAY, TOK_STRING, TOK_PRIMITIVE } token_kind;
typedef struct token {
    token_kind kind;
    size_t start;
    size_t end;
    size_t parent;
    size_t subtree_end;
} token;
typedef struct document {
    token items[TOKEN_LIMIT];
    size_t count;
    size_t root;
} document;
typedef struct parser {
    const char *text;
    size_t position;
    document *doc;
} parser;
typedef struct language_set {
    char values[LANGUAGE_LIMIT][TEXT_LIMIT];
    size_t count;
} language_set;

static void emit(FILE *stream, const char *message)
{
    if (stream != NULL) (void)fprintf(stream, "%s\n", message);
}

static void whitespace(parser *p)
{
    while (p->text[p->position] != '\0' && isspace((unsigned char)p->text[p->position])) ++p->position;
}

static size_t add_token(parser *p, token_kind kind, size_t start, size_t end, size_t parent)
{
    size_t index;
    if (p->doc->count >= TOKEN_LIMIT) return SIZE_MAX;
    index = p->doc->count++;
    p->doc->items[index].kind = kind;
    p->doc->items[index].start = start;
    p->doc->items[index].end = end;
    p->doc->items[index].parent = parent;
    p->doc->items[index].subtree_end = index;
    return index;
}

static int parse_value(parser *p, size_t parent, size_t depth, size_t *result);

static int parse_string(parser *p, size_t parent, size_t *result)
{
    size_t start;
    if (p->text[p->position] != '"') return -1;
    ++p->position;
    start = p->position;
    while (p->text[p->position] != '\0') {
        unsigned char ch = (unsigned char)p->text[p->position];
        if (ch == '"') {
            size_t end = p->position;
            ++p->position;
            *result = add_token(p, TOK_STRING, start, end, parent);
            return *result == SIZE_MAX ? -1 : 0;
        }
        if (ch < 0x20U) return -1;
        if (ch == '\\') {
            char escape;
            ++p->position;
            escape = p->text[p->position];
            if (escape == '\0') return -1;
            if (escape == 'u') {
                size_t i;
                for (i = 1U; i <= 4U; ++i) {
                    if (p->text[p->position + i] == '\0' ||
                        !isxdigit((unsigned char)p->text[p->position + i])) return -1;
                }
                p->position += 5U;
                continue;
            }
            if (escape != '"' && escape != '\\' && escape != '/' && escape != 'b' &&
                escape != 'f' && escape != 'n' && escape != 'r' && escape != 't') return -1;
        }
        ++p->position;
    }
    return -1;
}

static int valid_number(const char *text, size_t start, size_t end)
{
    size_t p = start;
    if (p < end && text[p] == '-') ++p;
    if (p >= end) return 0;
    if (text[p] == '0') {
        ++p;
        if (p < end && isdigit((unsigned char)text[p])) return 0;
    } else {
        if (text[p] < '1' || text[p] > '9') return 0;
        while (p < end && isdigit((unsigned char)text[p])) ++p;
    }
    if (p < end && text[p] == '.') {
        ++p;
        if (p >= end || !isdigit((unsigned char)text[p])) return 0;
        while (p < end && isdigit((unsigned char)text[p])) ++p;
    }
    if (p < end && (text[p] == 'e' || text[p] == 'E')) {
        ++p;
        if (p < end && (text[p] == '+' || text[p] == '-')) ++p;
        if (p >= end || !isdigit((unsigned char)text[p])) return 0;
        while (p < end && isdigit((unsigned char)text[p])) ++p;
    }
    return p == end;
}

static int parse_primitive(parser *p, size_t parent, size_t *result)
{
    size_t start = p->position;
    size_t end;
    while (p->text[p->position] != '\0' && p->text[p->position] != ',' &&
           p->text[p->position] != ']' && p->text[p->position] != '}' &&
           !isspace((unsigned char)p->text[p->position])) ++p->position;
    end = p->position;
    if (end == start ||
        (strncmp(p->text + start, "true", end - start) != 0 &&
         strncmp(p->text + start, "false", end - start) != 0 &&
         strncmp(p->text + start, "null", end - start) != 0 &&
         !valid_number(p->text, start, end))) return -1;
    if ((end - start == 4U && strncmp(p->text + start, "true", 4U) == 0) ||
        (end - start == 5U && strncmp(p->text + start, "false", 5U) == 0) ||
        (end - start == 4U && strncmp(p->text + start, "null", 4U) == 0) ||
        valid_number(p->text, start, end)) {
        *result = add_token(p, TOK_PRIMITIVE, start, end, parent);
        return *result == SIZE_MAX ? -1 : 0;
    }
    return -1;
}

static int parse_value(parser *p, size_t parent, size_t depth, size_t *result)
{
    size_t index;
    if (depth > DEPTH_LIMIT) return -1;
    whitespace(p);
    if (p->text[p->position] == '"') return parse_string(p, parent, result);
    if (p->text[p->position] == '{') {
        ++p->position;
        index = add_token(p, TOK_OBJECT, p->position - 1U, 0U, parent);
        if (index == SIZE_MAX) return -1;
        whitespace(p);
        if (p->text[p->position] != '}') {
            for (;;) {
                size_t key;
                size_t value;
                if (parse_string(p, index, &key) != 0) return -1;
                whitespace(p);
                if (p->text[p->position] != ':') return -1;
                ++p->position;
                if (parse_value(p, index, depth + 1U, &value) != 0) return -1;
                whitespace(p);
                if (p->text[p->position] == '}') break;
                if (p->text[p->position] != ',') return -1;
                ++p->position;
                whitespace(p);
            }
        }
        ++p->position;
        p->doc->items[index].end = p->position;
        p->doc->items[index].subtree_end = p->doc->count - 1U;
        *result = index;
        return 0;
    }
    if (p->text[p->position] == '[') {
        ++p->position;
        index = add_token(p, TOK_ARRAY, p->position - 1U, 0U, parent);
        if (index == SIZE_MAX) return -1;
        whitespace(p);
        if (p->text[p->position] != ']') {
            for (;;) {
                size_t value;
                if (parse_value(p, index, depth + 1U, &value) != 0) return -1;
                whitespace(p);
                if (p->text[p->position] == ']') break;
                if (p->text[p->position] != ',') return -1;
                ++p->position;
                whitespace(p);
            }
        }
        ++p->position;
        p->doc->items[index].end = p->position;
        p->doc->items[index].subtree_end = p->doc->count - 1U;
        *result = index;
        return 0;
    }
    return parse_primitive(p, parent, result);
}

static int parse_document(const char *text, document *doc)
{
    parser p;
    size_t root;
    if (text == NULL || doc == NULL || strlen(text) > 1024U * 1024U) return -1;
    doc->count = 0U;
    p.text = text;
    p.position = 0U;
    p.doc = doc;
    whitespace(&p);
    if (parse_value(&p, SIZE_MAX, 0U, &root) != 0) return -1;
    whitespace(&p);
    if (p.text[p.position] != '\0') return -1;
    doc->root = root;
    return 0;
}

static int copy_string(const char *text, const document *doc, size_t index,
                       char *out, size_t capacity)
{
    const token *t;
    size_t i;
    size_t used = 0U;
    if (doc == NULL || text == NULL || out == NULL || capacity == 0U || index >= doc->count) return -1;
    t = &doc->items[index];
    if (t->kind != TOK_STRING) return -1;
    for (i = t->start; i < t->end; ++i) {
        unsigned char ch = (unsigned char)text[i];
        if (ch == '\\') {
            char escape;
            ++i;
            if (i >= t->end) return -1;
            escape = text[i];
            if (escape == 'u') {
                unsigned int code = 0U;
                size_t j;
                for (j = 1U; j <= 4U; ++j) {
                    unsigned char digit = (unsigned char)text[i + j];
                    code <<= 4U;
                    if (digit >= '0' && digit <= '9') code += (unsigned int)(digit - '0');
                    else if (digit >= 'a' && digit <= 'f') code += (unsigned int)(digit - 'a' + 10);
                    else if (digit >= 'A' && digit <= 'F') code += (unsigned int)(digit - 'A' + 10);
                    else return -1;
                }
                i += 4U;
                if (code > 0x7fU) return -1;
                ch = (unsigned char)code;
            } else if (escape == 'n') ch = '\n';
            else if (escape == 'r') ch = '\r';
            else if (escape == 't') ch = '\t';
            else if (escape == 'b') ch = '\b';
            else if (escape == 'f') ch = '\f';
            else ch = (unsigned char)escape;
        }
        if (used + 1U >= capacity) return -1;
        out[used++] = (char)ch;
    }
    out[used] = '\0';
    return 0;
}

static size_t object_field(const document *doc, size_t object, const char *text,
                           const char *name)
{
    size_t i;
    if (object >= doc->count || doc->items[object].kind != TOK_OBJECT) return SIZE_MAX;
    i = object + 1U;
    while (i <= doc->items[object].subtree_end && i < doc->count) {
        size_t value = i + 1U;
        char key[TEXT_LIMIT];
        if (copy_string(text, doc, i, key, sizeof(key)) != 0) return SIZE_MAX;
        if (strcmp(key, name) == 0) return value;
        if (value >= doc->count) return SIZE_MAX;
        i = doc->items[value].subtree_end + 1U;
    }
    return SIZE_MAX;
}

static int string_field(const document *doc, size_t object, const char *text,
                        const char *name, char *out, size_t capacity)
{
    size_t value = object_field(doc, object, text, name);
    return value == SIZE_MAX ? -1 : copy_string(text, doc, value, out, capacity);
}

static int contains_language(const language_set *set, const char *language)
{
    size_t i;
    for (i = 0U; i < set->count; ++i) if (strcmp(set->values[i], language) == 0) return 1;
    return 0;
}

static int add_language(language_set *set, const char *language)
{
    size_t length;
    if (set->count >= LANGUAGE_LIMIT || contains_language(set, language)) return -1;
    length = strlen(language);
    if (length == 0U || length >= TEXT_LIMIT) return -1;
    (void)memcpy(set->values[set->count], language, length + 1U);
    ++set->count;
    return 0;
}

static int language_id_valid(const char *language)
{
    size_t i;
    size_t length = strlen(language);
    if (length == 0U || length > 64U) return 0;
    for (i = 0U; i < length; ++i) {
        unsigned char ch = (unsigned char)language[i];
        if (!(islower(ch) || isdigit(ch) || ch == '-')) return 0;
    }
    return 1;
}

static int task_id_valid(const char *task_id)
{
    size_t i;
    size_t length = strlen(task_id);
    if (length < 3U || length > 80U) return 0;
    for (i = 0U; i < length; ++i) {
        unsigned char ch = (unsigned char)task_id[i];
        if (!(islower(ch) || isdigit(ch) || ch == '-')) return 0;
    }
    return 1;
}

static const char *source_language_for_path(const char *path)
{
    const char *dot = strrchr(path, '.');
    if (dot == NULL) return NULL;

    /* Canonical VHS Language Fabric profiles. */
    if (strcmp(dot, ".c") == 0) return "c";
    if (strcmp(dot, ".h") == 0) return "c-header";
    if (strcmp(dot, ".cc") == 0 || strcmp(dot, ".cpp") == 0 || strcmp(dot, ".cxx") == 0 ||
        strcmp(dot, ".hpp") == 0 || strcmp(dot, ".hh") == 0 || strcmp(dot, ".hxx") == 0) return "cpp20";
    if (strcmp(dot, ".ptl") == 0) return "pytyliki";
    if (strcmp(dot, ".rpr") == 0 || strcmp(dot, ".ka") == 0 ||
        strcmp(dot, ".most") == 0 || strcmp(dot, ".most-uk") == 0 ||
        strcmp(dot, ".rclass") == 0 || strcmp(dot, ".rflow") == 0) return "reaper";
    if (strcmp(dot, ".rs") == 0) return "rust";
    if (strcmp(dot, ".py") == 0 || strcmp(dot, ".pyi") == 0) return "python";
    if (strcmp(dot, ".js") == 0 || strcmp(dot, ".mjs") == 0 || strcmp(dot, ".cjs") == 0 ||
        strcmp(dot, ".jsx") == 0) return "javascript";
    if (strcmp(dot, ".ts") == 0 || strcmp(dot, ".tsx") == 0) return "typescript";
    if (strcmp(dot, ".go") == 0) return "go";
    if (strcmp(dot, ".java") == 0) return "java";
    if (strcmp(dot, ".cs") == 0) return "csharp";
    if (strcmp(dot, ".swift") == 0) return "swift";
    if (strcmp(dot, ".kt") == 0 || strcmp(dot, ".kts") == 0) return "kotlin";
    if (strcmp(dot, ".zig") == 0) return "zig";
    if (strcmp(dot, ".lua") == 0) return "lua";
    if (strcmp(dot, ".rb") == 0) return "ruby";
    if (strcmp(dot, ".php") == 0) return "php";
    if (strcmp(dot, ".f") == 0 || strcmp(dot, ".for") == 0 ||
        strcmp(dot, ".f90") == 0 || strcmp(dot, ".f95") == 0 ||
        strcmp(dot, ".f03") == 0 || strcmp(dot, ".f08") == 0) return "fortran";
    if (strcmp(dot, ".jl") == 0) return "julia";
    if (strcmp(dot, ".hs") == 0) return "haskell";
    if (strcmp(dot, ".ml") == 0 || strcmp(dot, ".mli") == 0) return "ocaml";
    if (strcmp(dot, ".erl") == 0 || strcmp(dot, ".hrl") == 0) return "erlang";
    if (strcmp(dot, ".ex") == 0 || strcmp(dot, ".exs") == 0) return "elixir";
    if (strcmp(dot, ".dart") == 0) return "dart";
    if (strcmp(dot, ".scala") == 0 || strcmp(dot, ".sc") == 0) return "scala";
    if (strcmp(dot, ".sh") == 0 || strcmp(dot, ".bash") == 0) return "bash";
    if (strcmp(dot, ".ps1") == 0 || strcmp(dot, ".psm1") == 0 ||
        strcmp(dot, ".psd1") == 0) return "powershell";
    if (strcmp(dot, ".sql") == 0) return "sql";
    if (strcmp(dot, ".wasm") == 0) return "wasm";

    /* Repository-owned and domain DSLs remain distinct from general-purpose languages. */
    if (strcmp(dot, ".opl") == 0) return "opl";
    if (strcmp(dot, ".oplag") == 0) return "oplag";
    if (strcmp(dot, ".vnt") == 0) return "ventu";
    if (strcmp(dot, ".vas") == 0) return "ventu-audio-script";
    if (strcmp(dot, ".yni") == 0) return "yni";

    /* Additional source families already observed by OmniCore. */
    if (strcmp(dot, ".pl") == 0) return "perl";
    if (strcmp(dot, ".nim") == 0) return "nim";
    if (strcmp(dot, ".clj") == 0) return "clojure";
    if (strcmp(dot, ".elm") == 0) return "elm";
    if (strcmp(dot, ".sol") == 0) return "solidity";
    if (strcmp(dot, ".move") == 0) return "move";
    if (strcmp(dot, ".wat") == 0) return "webassembly-text";
    if (strcmp(dot, ".r") == 0) return "r";
    if (strcmp(dot, ".html") == 0 || strcmp(dot, ".htm") == 0) return "html";
    if (strcmp(dot, ".css") == 0) return "css";
    if (strcmp(dot, ".s") == 0 || strcmp(dot, ".S") == 0 || strcmp(dot, ".asm") == 0) return "assembly";
    if (strcmp(dot, ".bat") == 0 || strcmp(dot, ".cmd") == 0) return "batch";
    return NULL;
}

static int path_has_component(const char *path, const char *component)
{
    const char *cursor;
    size_t component_length;
    if (path == NULL || component == NULL || component[0] == '\0') return 0;
    component_length = strlen(component);
    cursor = path;
    while (*cursor != '\0') {
        const char *segment = cursor;
        size_t segment_length;
        while (*cursor != '\0' && *cursor != '/') ++cursor;
        segment_length = (size_t)(cursor - segment);
        if (segment_length == component_length &&
            memcmp(segment, component, component_length) == 0) return 1;
        if (*cursor == '/') ++cursor;
    }
    return 0;
}

static int is_implementation_excluded_path(const char *path)
{
    const char *base = strrchr(path, '/');
    size_t length;
    if (path_has_component(path, "tests") || path_has_component(path, "test") ||
        path_has_component(path, "__tests__") || path_has_component(path, "examples") ||
        path_has_component(path, "example") || path_has_component(path, "fixtures") ||
        path_has_component(path, "fixture") || path_has_component(path, "generated") ||
        path_has_component(path, "vendor") || path_has_component(path, "third_party") ||
        path_has_component(path, "docs") || path_has_component(path, ".github")) return 1;
    base = base == NULL ? path : base + 1;
    if (strncmp(base, "test_", 5U) == 0) return 1;
    length = strlen(base);
    if ((length >= 7U && strcmp(base + length - 7U, "_test.c") == 0) ||
        (length >= 8U && strcmp(base + length - 8U, "_tests.c") == 0)) return 1;
    return 0;
}

static int safe_relative_path(const char *path)
{
    const char *cursor;
    if (path[0] == '/' || path[0] == '\\' ||
        (isalpha((unsigned char)path[0]) && path[1] == ':')) return 0;
    if (strchr(path, '\\') != NULL) return 0;
    cursor = path;
    while (*cursor != '\0') {
        const char *segment = cursor;
        size_t length;
        while (*cursor != '\0' && *cursor != '/') ++cursor;
        length = (size_t)(cursor - segment);
        if (length == 2U && segment[0] == '.' && segment[1] == '.') return 0;
        if (*cursor == '/') ++cursor;
    }
    return 1;
}

static int github_languages_valid(const char *text, FILE *output)
{
    document doc;
    size_t i;
    if (parse_document(text, &doc) != 0 || doc.items[doc.root].kind != TOK_OBJECT) return -1;
    i = doc.root + 1U;
    while (i <= doc.items[doc.root].subtree_end && i < doc.count) {
        size_t value = i + 1U;
        char name[TEXT_LIMIT];
        char number[TEXT_LIMIT];
        char *end = NULL;
        unsigned long long bytes;
        if (copy_string(text, &doc, i, name, sizeof(name)) != 0 ||
            value >= doc.count || doc.items[value].kind != TOK_PRIMITIVE ||
            doc.items[value].end - doc.items[value].start >= sizeof(number)) return -1;
        (void)memcpy(number, text + doc.items[value].start,
                     doc.items[value].end - doc.items[value].start);
        number[doc.items[value].end - doc.items[value].start] = '\0';
        if (number[0] == '-' || number[0] == '\0') return -1;
        bytes = strtoull(number, &end, 10);
        if (end == number || *end != '\0') return -1;
        if (output != NULL) (void)fprintf(output, "GitHub Linguist: %s = %llu bytes\n", name, bytes);
        i = doc.items[value].subtree_end + 1U;
    }
    return 0;
}

int vhs_language_gate_validate(const char *plan_json,
                               const char *github_languages_json,
                               const char *changed_files,
                               const char *expected_repository,
                               FILE *output,
                               FILE *errors)
{
    document plan;
    language_set selected = {{{0}}, 0U};
    char value[TEXT_LIMIT];
    char repository[TEXT_LIMIT];
    char task_kind[TEXT_LIMIT];
    char primary_language[TEXT_LIMIT];
    char task_id[TEXT_LIMIT];
    size_t array;
    size_t index;
    size_t source_count = 0U;
    size_t c_count = 0U;
    size_t line_count = 0U;
    const char *line;
    if (plan_json == NULL || github_languages_json == NULL || changed_files == NULL ||
        expected_repository == NULL) {
        emit(errors, "VHS language gate: missing required input.");
        return 2;
    }
    if (parse_document(plan_json, &plan) != 0 || plan.items[plan.root].kind != TOK_OBJECT) {
        emit(errors, "VHS language gate: task plan is not valid bounded JSON.");
        return 3;
    }
    if (github_languages_valid(github_languages_json, output) != 0) {
        emit(errors, "VHS language gate: GitHub Languages response is invalid.");
        return 4;
    }
    if (string_field(&plan, plan.root, plan_json, "schema", value, sizeof(value)) != 0 ||
        strcmp(value, "vhs.task-language-plan.v1") != 0 ||
        string_field(&plan, plan.root, plan_json, "task_id", task_id, sizeof(task_id)) != 0 ||
        !task_id_valid(task_id) ||
        string_field(&plan, plan.root, plan_json, "repository", repository, sizeof(repository)) != 0 ||
        strcmp(repository, expected_repository) != 0 ||
        string_field(&plan, plan.root, plan_json, "task_kind", task_kind, sizeof(task_kind)) != 0 ||
        (strcmp(task_kind, "code") != 0 && strcmp(task_kind, "non-code") != 0) ||
        string_field(&plan, plan.root, plan_json, "primary_language", primary_language, sizeof(primary_language)) != 0 ||
        !language_id_valid(primary_language) ||
        string_field(&plan, plan.root, plan_json, "rationale", value, sizeof(value)) != 0 ||
        strlen(value) < 20U) {
        emit(errors, "VHS language gate: task manifest fields or repository identity are invalid.");
        return 5;
    }
    if (string_field(&plan, plan.root, plan_json, "primary_workstream", value, sizeof(value)) != 0 ||
        (strcmp(value, "language-engineering") != 0 &&
         strcmp(value, "hardware-native-engineering") != 0 &&
         strcmp(value, "domain-integration-engineering") != 0)) {
        emit(errors, "VHS language gate: primary workstream is invalid.");
        return 6;
    }
    array = object_field(&plan, plan.root, plan_json, "selected_languages");
    if (array == SIZE_MAX || plan.items[array].kind != TOK_ARRAY) {
        emit(errors, "VHS language gate: selected_languages must be an array.");
        return 7;
    }
    index = array + 1U;
    while (index <= plan.items[array].subtree_end && index < plan.count) {
        char language[TEXT_LIMIT];
        if (copy_string(plan_json, &plan, index, language, sizeof(language)) != 0 ||
            !language_id_valid(language) || selected.count >= LANGUAGE_LIMIT ||
            add_language(&selected, language) != 0) {
            emit(errors, "VHS language gate: selected_languages contains invalid or duplicate entries.");
            return 8;
        }
        index = plan.items[index].subtree_end + 1U;
    }
    if (!contains_language(&selected, primary_language)) {
        emit(errors, "VHS language gate: primary_language must be in selected_languages.");
        return 9;
    }

    line = changed_files;
    while (*line != '\0') {
        char path[PATH_LIMIT];
        size_t length = 0U;
        const char *language;
        while (line[length] != '\0' && line[length] != '\n' && line[length] != '\r') ++length;
        if (length >= sizeof(path)) {
            emit(errors, "VHS language gate: changed path exceeds the bounded path limit.");
            return 10;
        }
        (void)memcpy(path, line, length);
        path[length] = '\0';
        line += length;
        while (*line == '\n' || *line == '\r') ++line;
        if (path[0] == '\0') continue;
        if (!safe_relative_path(path)) {
            emit(errors, "VHS language gate: absolute paths and parent traversal are forbidden.");
            return 11;
        }
        ++line_count;
        language = source_language_for_path(path);
        if (language == NULL) continue;
        ++source_count;
        if (strcmp(language, "c") == 0 && !is_implementation_excluded_path(path)) ++c_count;
        if (strcmp(language, "c-header") == 0) {
            if (!contains_language(&selected, "c") && !contains_language(&selected, "cpp20")) {
                emit(errors, "VHS language gate: .h files require c or cpp in selected_languages.");
                return 12;
            }
        } else if (!contains_language(&selected, language)) {
            emit(errors, "VHS language gate: changed source language is absent from selected_languages.");
            return 13;
        }
    }
    if (strcmp(task_kind, "code") == 0) {
        if (!contains_language(&selected, "c")) {
            emit(errors, "VHS language gate: every code task must select c.");
            return 14;
        }
        if (source_count == 0U || c_count == 0U) {
            emit(errors, "VHS language gate: code tasks require changed source and a meaningful .c implementation file.");
            return 15;
        }
    } else if (source_count != 0U) {
        emit(errors, "VHS language gate: non-code plans cannot change executable source files.");
        return 16;
    }
    if (output != NULL) {
        (void)fprintf(output, "Task %s: %s; primary=%s; selected=", task_id, task_kind, primary_language);
        for (index = 0U; index < selected.count; ++index) {
            (void)fprintf(output, "%s%s", index == 0U ? "" : ",", selected.values[index]);
        }
        (void)fprintf(output, "\nChanged paths: %zu; recognized source files: %zu; C implementation files: %zu\n",
                      line_count, source_count, c_count);
        emit(output, "VHS_LANGUAGE_GATE:PASS");
    }
    return 0;
}
