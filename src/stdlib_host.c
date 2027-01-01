#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "reaper/stdlib_host.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define RPR_POPEN _popen
#define RPR_PCLOSE _pclose
#else
#define RPR_POPEN popen
#define RPR_PCLOSE pclose
#endif

#define RPR_JSON_MAX_DEPTH 64U

/* =========================================================================
 * Bounded File I/O
 * ========================================================================= */

int rpr_io_exists(const char *path) {
    FILE *fp;
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    (void)fclose(fp);
    return 1;
}

int rpr_io_file_size(const char *path, uint64_t *out_size) {
    FILE *fp;
    long pos;
    if (path == NULL || path[0] == '\0' || out_size == NULL) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    if (fseek(fp, 0L, SEEK_END) != 0) {
        (void)fclose(fp);
        return 0;
    }
    pos = ftell(fp);
    (void)fclose(fp);
    if (pos < 0L) {
        return 0;
    }
    *out_size = (uint64_t)pos;
    return 1;
}

int rpr_io_read_file(const char *path, char *buffer, size_t capacity, size_t *out_len) {
    FILE *fp;
    size_t total = 0U;
    if (path == NULL || path[0] == '\0' || buffer == NULL || capacity == 0U) {
        return 0;
    }
    fp = fopen(path, "rb");
    if (fp == NULL) {
        return 0;
    }
    while (total < capacity - 1U) {
        size_t want = (capacity - 1U) - total;
        size_t got = fread(buffer + total, 1U, want, fp);
        total += got;
        if (got < want) {
            if (ferror(fp) != 0) {
                (void)fclose(fp);
                return 0;
            }
            break;
        }
    }
    if (!feof(fp)) {
        int ch = fgetc(fp);
        if (ch != EOF) {
            (void)fclose(fp);
            return 0; /* file exceeded buffer capacity */
        }
    }
    (void)fclose(fp);
    buffer[total] = '\0';
    if (out_len != NULL) {
        *out_len = total;
    }
    return 1;
}

static int rpr_io_write_mode(const char *path, const char *data, size_t length, const char *mode) {
    FILE *fp;
    size_t written;
    if (path == NULL || path[0] == '\0' || (data == NULL && length > 0U)) {
        return 0;
    }
    fp = fopen(path, mode);
    if (fp == NULL) {
        return 0;
    }
    if (length > 0U) {
        written = fwrite(data, 1U, length, fp);
        if (written != length) {
            (void)fclose(fp);
            return 0;
        }
    }
    if (fclose(fp) != 0) {
        return 0;
    }
    return 1;
}

int rpr_io_write_file(const char *path, const char *data, size_t length) {
    return rpr_io_write_mode(path, data, length, "wb");
}

int rpr_io_append_file(const char *path, const char *data, size_t length) {
    return rpr_io_write_mode(path, data, length, "ab");
}

int rpr_io_remove_file(const char *path) {
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    return remove(path) == 0 ? 1 : 0;
}

/* =========================================================================
 * Bounded JSON Utilities
 * ========================================================================= */

typedef struct rpr_json_cursor {
    const char *src;
    size_t len;
    size_t pos;
    unsigned depth;
} rpr_json_cursor;

static void json_skip_ws(rpr_json_cursor *c) {
    while (c->pos < c->len) {
        unsigned char ch = (unsigned char)c->src[c->pos];
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            c->pos++;
        } else {
            break;
        }
    }
}

static int json_is_hex(char ch) {
    return (ch >= '0' && ch <= '9') ||
           (ch >= 'a' && ch <= 'f') ||
           (ch >= 'A' && ch <= 'F');
}

static int json_parse_string(rpr_json_cursor *c) {
    if (c->pos >= c->len || c->src[c->pos] != '"') {
        return 0;
    }
    c->pos++;
    while (c->pos < c->len) {
        unsigned char ch = (unsigned char)c->src[c->pos++];
        if (ch == '"') {
            return 1;
        }
        if (ch < 0x20U) {
            return 0;
        }
        if (ch == '\\') {
            unsigned char esc;
            if (c->pos >= c->len) {
                return 0;
            }
            esc = (unsigned char)c->src[c->pos++];
            switch (esc) {
                case '"':
                case '\\':
                case '/':
                case 'b':
                case 'f':
                case 'n':
                case 'r':
                case 't':
                    break;
                case 'u': {
                    size_t i;
                    if (c->len - c->pos < 4U) {
                        return 0;
                    }
                    for (i = 0U; i < 4U; i++) {
                        if (!json_is_hex(c->src[c->pos + i])) {
                            return 0;
                        }
                    }
                    c->pos += 4U;
                    break;
                }
                default:
                    return 0;
            }
        }
    }
    return 0;
}

static int json_parse_number(rpr_json_cursor *c) {
    size_t start = c->pos;
    if (c->pos < c->len && c->src[c->pos] == '-') {
        c->pos++;
    }
    if (c->pos >= c->len || !isdigit((unsigned char)c->src[c->pos])) {
        return 0;
    }
    if (c->src[c->pos] == '0') {
        c->pos++;
    } else {
        while (c->pos < c->len && isdigit((unsigned char)c->src[c->pos])) {
            c->pos++;
        }
    }
    if (c->pos < c->len && c->src[c->pos] == '.') {
        c->pos++;
        if (c->pos >= c->len || !isdigit((unsigned char)c->src[c->pos])) {
            return 0;
        }
        while (c->pos < c->len && isdigit((unsigned char)c->src[c->pos])) {
            c->pos++;
        }
    }
    if (c->pos < c->len && (c->src[c->pos] == 'e' || c->src[c->pos] == 'E')) {
        c->pos++;
        if (c->pos < c->len && (c->src[c->pos] == '+' || c->src[c->pos] == '-')) {
            c->pos++;
        }
        if (c->pos >= c->len || !isdigit((unsigned char)c->src[c->pos])) {
            return 0;
        }
        while (c->pos < c->len && isdigit((unsigned char)c->src[c->pos])) {
            c->pos++;
        }
    }
    return c->pos > start ? 1 : 0;
}

static int json_match_lit(rpr_json_cursor *c, const char *lit, size_t lit_len) {
    if (c->len - c->pos < lit_len) {
        return 0;
    }
    if (memcmp(c->src + c->pos, lit, lit_len) != 0) {
        return 0;
    }
    c->pos += lit_len;
    return 1;
}

static int json_parse_value(rpr_json_cursor *c);

static int json_parse_array(rpr_json_cursor *c) {
    if (c->depth >= RPR_JSON_MAX_DEPTH) {
        return 0;
    }
    c->pos++; /* '[' */
    c->depth++;
    json_skip_ws(c);
    if (c->pos < c->len && c->src[c->pos] == ']') {
        c->pos++;
        c->depth--;
        return 1;
    }
    for (;;) {
        if (!json_parse_value(c)) {
            c->depth--;
            return 0;
        }
        json_skip_ws(c);
        if (c->pos >= c->len) {
            c->depth--;
            return 0;
        }
        if (c->src[c->pos] == ']') {
            c->pos++;
            c->depth--;
            return 1;
        }
        if (c->src[c->pos] != ',') {
            c->depth--;
            return 0;
        }
        c->pos++;
    }
}

static int json_parse_object(rpr_json_cursor *c) {
    if (c->depth >= RPR_JSON_MAX_DEPTH) {
        return 0;
    }
    c->pos++; /* '{' */
    c->depth++;
    json_skip_ws(c);
    if (c->pos < c->len && c->src[c->pos] == '}') {
        c->pos++;
        c->depth--;
        return 1;
    }
    for (;;) {
        json_skip_ws(c);
        if (!json_parse_string(c)) {
            c->depth--;
            return 0;
        }
        json_skip_ws(c);
        if (c->pos >= c->len || c->src[c->pos] != ':') {
            c->depth--;
            return 0;
        }
        c->pos++;
        if (!json_parse_value(c)) {
            c->depth--;
            return 0;
        }
        json_skip_ws(c);
        if (c->pos >= c->len) {
            c->depth--;
            return 0;
        }
        if (c->src[c->pos] == '}') {
            c->pos++;
            c->depth--;
            return 1;
        }
        if (c->src[c->pos] != ',') {
            c->depth--;
            return 0;
        }
        c->pos++;
    }
}

static int json_parse_value(rpr_json_cursor *c) {
    json_skip_ws(c);
    if (c->pos >= c->len) {
        return 0;
    }
    switch (c->src[c->pos]) {
        case '"': return json_parse_string(c);
        case '{': return json_parse_object(c);
        case '[': return json_parse_array(c);
        case 't': return json_match_lit(c, "true", 4U);
        case 'f': return json_match_lit(c, "false", 5U);
        case 'n': return json_match_lit(c, "null", 4U);
        default: return json_parse_number(c);
    }
}

int rpr_json_validate(const char *json, size_t length) {
    rpr_json_cursor c;
    if (json == NULL || length == 0U) {
        return 0;
    }
    c.src = json;
    c.len = length;
    c.pos = 0U;
    c.depth = 0U;
    if (!json_parse_value(&c)) {
        return 0;
    }
    json_skip_ws(&c);
    return c.pos == c.len ? 1 : 0;
}

int rpr_json_escape_string(const char *input, size_t input_len, char *output, size_t capacity, size_t *out_len) {
    size_t i;
    size_t pos = 0U;
    if ((input == NULL && input_len > 0U) || output == NULL || capacity < 3U) {
        return 0;
    }
    output[pos++] = '"';
    for (i = 0U; i < input_len; i++) {
        unsigned char ch = (unsigned char)input[i];
        const char *esc = NULL;
        size_t esc_len = 0U;
        if (ch == '"') { esc = "\\\""; esc_len = 2U; }
        else if (ch == '\\') { esc = "\\\\"; esc_len = 2U; }
        else if (ch == '\b') { esc = "\\b"; esc_len = 2U; }
        else if (ch == '\f') { esc = "\\f"; esc_len = 2U; }
        else if (ch == '\n') { esc = "\\n"; esc_len = 2U; }
        else if (ch == '\r') { esc = "\\r"; esc_len = 2U; }
        else if (ch == '\t') { esc = "\\t"; esc_len = 2U; }

        if (esc != NULL) {
            if (pos + esc_len >= capacity - 1U) {
                return 0;
            }
            memcpy(output + pos, esc, esc_len);
            pos += esc_len;
        } else {
            if (pos + 1U >= capacity - 1U) {
                return 0;
            }
            output[pos++] = (char)ch;
        }
    }
    if (pos + 1U >= capacity) {
        return 0;
    }
    output[pos++] = '"';
    output[pos] = '\0';
    if (out_len != NULL) {
        *out_len = pos;
    }
    return 1;
}

/* Locate a top-level object key and leave cursor positioned at start of its value. */
static int json_find_top_key(const char *json, size_t length, const char *key, rpr_json_cursor *out_val) {
    rpr_json_cursor c;
    size_t key_len;
    if (json == NULL || key == NULL || out_val == NULL || length == 0U) {
        return 0;
    }
    key_len = strlen(key);
    c.src = json;
    c.len = length;
    c.pos = 0U;
    c.depth = 0U;
    json_skip_ws(&c);
    if (c.pos >= c.len || c.src[c.pos] != '{') {
        return 0;
    }
    c.pos++;
    json_skip_ws(&c);
    if (c.pos < c.len && c.src[c.pos] == '}') {
        return 0;
    }
    for (;;) {
        size_t kstart;
        size_t kend;
        json_skip_ws(&c);
        if (c.pos >= c.len || c.src[c.pos] != '"') {
            return 0;
        }
        kstart = c.pos + 1U;
        if (!json_parse_string(&c)) {
            return 0;
        }
        kend = c.pos - 1U;
        json_skip_ws(&c);
        if (c.pos >= c.len || c.src[c.pos] != ':') {
            return 0;
        }
        c.pos++;
        json_skip_ws(&c);
        if ((kend - kstart) == key_len && memcmp(c.src + kstart, key, key_len) == 0) {
            *out_val = c;
            return 1;
        }
        if (!json_parse_value(&c)) {
            return 0;
        }
        json_skip_ws(&c);
        if (c.pos >= c.len) {
            return 0;
        }
        if (c.src[c.pos] == '}') {
            return 0;
        }
        if (c.src[c.pos] != ',') {
            return 0;
        }
        c.pos++;
    }
}

int rpr_json_get_string_field(const char *json, size_t length, const char *key, char *out_buf, size_t out_cap, size_t *out_len) {
    rpr_json_cursor c;
    size_t pos = 0U;
    if (out_buf == NULL || out_cap == 0U) {
        return 0;
    }
    if (!json_find_top_key(json, length, key, &c)) {
        return 0;
    }
    if (c.pos >= c.len || c.src[c.pos] != '"') {
        return 0;
    }
    c.pos++;
    while (c.pos < c.len) {
        char ch = c.src[c.pos++];
        if (ch == '"') {
            out_buf[pos] = '\0';
            if (out_len != NULL) {
                *out_len = pos;
            }
            return 1;
        }
        if (ch == '\\') {
            char esc;
            if (c.pos >= c.len) {
                return 0;
            }
            esc = c.src[c.pos++];
            switch (esc) {
                case '"': ch = '"'; break;
                case '\\': ch = '\\'; break;
                case '/': ch = '/'; break;
                case 'b': ch = '\b'; break;
                case 'f': ch = '\f'; break;
                case 'n': ch = '\n'; break;
                case 'r': ch = '\r'; break;
                case 't': ch = '\t'; break;
                default: return 0;
            }
        }
        if (pos + 1U >= out_cap) {
            return 0;
        }
        out_buf[pos++] = ch;
    }
    return 0;
}

int rpr_json_get_i64_field(const char *json, size_t length, const char *key, int64_t *out_value) {
    rpr_json_cursor c;
    char tmp[64];
    size_t n = 0U;
    char *endp = NULL;
    long long val;
    if (out_value == NULL) {
        return 0;
    }
    if (!json_find_top_key(json, length, key, &c)) {
        return 0;
    }
    while (c.pos < c.len && n < sizeof(tmp) - 1U) {
        char ch = c.src[c.pos];
        if (ch == '-' || isdigit((unsigned char)ch)) {
            tmp[n++] = ch;
            c.pos++;
        } else {
            break;
        }
    }
    if (n == 0U) {
        return 0;
    }
    tmp[n] = '\0';
    errno = 0;
    val = strtoll(tmp, &endp, 10);
    if (errno != 0 || endp != tmp + n) {
        return 0;
    }
    *out_value = (int64_t)val;
    return 1;
}

int rpr_json_get_bool_field(const char *json, size_t length, const char *key, int *out_value) {
    rpr_json_cursor c;
    if (out_value == NULL) {
        return 0;
    }
    if (!json_find_top_key(json, length, key, &c)) {
        return 0;
    }
    if (json_match_lit(&c, "true", 4U)) {
        *out_value = 1;
        return 1;
    }
    if (json_match_lit(&c, "false", 5U)) {
        *out_value = 0;
        return 1;
    }
    return 0;
}

/* =========================================================================
 * Bounded Subprocess Execution
 * ========================================================================= */

int rpr_proc_run_capture(const char *command, char *out_buf, size_t out_cap, size_t *out_len, int *out_exit_code) {
    FILE *pipe;
    size_t total = 0U;
    int rc;
    if (command == NULL || command[0] == '\0') {
        return 0;
    }
    if (out_buf != NULL && out_cap > 0U) {
        out_buf[0] = '\0';
    }
    pipe = RPR_POPEN(command, "r");
    if (pipe == NULL) {
        return 0;
    }
    if (out_buf != NULL && out_cap > 1U) {
        while (total < out_cap - 1U) {
            size_t want = (out_cap - 1U) - total;
            size_t got = fread(out_buf + total, 1U, want, pipe);
            total += got;
            if (got < want) {
                break;
            }
        }
        out_buf[total] = '\0';
    } else {
        char discard[256];
        while (fread(discard, 1U, sizeof(discard), pipe) > 0U) {
            /* drain */
        }
    }
    rc = RPR_PCLOSE(pipe);
    if (rc == -1) {
        return 0;
    }
    if (out_len != NULL) {
        *out_len = total;
    }
    if (out_exit_code != NULL) {
#ifdef _WIN32
        *out_exit_code = rc;
#else
        if ((rc & 0x7F) == 0) {
            *out_exit_code = (rc >> 8) & 0xFF;
        } else {
            *out_exit_code = 128 + (rc & 0x7F);
        }
#endif
    }
    return 1;
}

/* =========================================================================
 * Native C17 / Reaper Test Runner
 * ========================================================================= */

void rpr_test_init(rpr_test_suite *suite, const char *name) {
    if (suite == NULL) {
        return;
    }
    suite->name = name != NULL ? name : "unnamed";
    suite->passed = 0U;
    suite->failed = 0U;
}

int rpr_test_assert_true(rpr_test_suite *suite, int condition, const char *label) {
    if (suite == NULL) {
        return 0;
    }
    if (condition) {
        suite->passed++;
        return 1;
    }
    suite->failed++;
    fprintf(stderr, "[FAIL] %s: %s\n", suite->name, label != NULL ? label : "(unnamed)");
    return 0;
}

int rpr_test_assert_eq_i64(rpr_test_suite *suite, int64_t actual, int64_t expected, const char *label) {
    if (suite == NULL) {
        return 0;
    }
    if (actual == expected) {
        suite->passed++;
        return 1;
    }
    suite->failed++;
    fprintf(
        stderr,
        "[FAIL] %s: %s (expected=%lld actual=%lld)\n",
        suite->name,
        label != NULL ? label : "(unnamed)",
        (long long)expected,
        (long long)actual
    );
    return 0;
}

int rpr_test_assert_eq_str(rpr_test_suite *suite, const char *actual, const char *expected, const char *label) {
    if (suite == NULL) {
        return 0;
    }
    if (actual != NULL && expected != NULL && strcmp(actual, expected) == 0) {
        suite->passed++;
        return 1;
    }
    suite->failed++;
    fprintf(
        stderr,
        "[FAIL] %s: %s (expected=\"%s\" actual=\"%s\")\n",
        suite->name,
        label != NULL ? label : "(unnamed)",
        expected != NULL ? expected : "(null)",
        actual != NULL ? actual : "(null)"
    );
    return 0;
}

int rpr_test_passed(const rpr_test_suite *suite) {
    if (suite == NULL) {
        return 0;
    }
    return suite->failed == 0U ? 1 : 0;
}

void rpr_test_summary(const rpr_test_suite *suite) {
    if (suite == NULL) {
        return;
    }
    printf(
        "[TEST] %s: passed=%zu failed=%zu\n",
        suite->name,
        suite->passed,
        suite->failed
    );
}
