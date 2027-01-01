/*
 * Repository Realization Gate v1.0
 * Portable C11; no third-party dependencies and no hidden network activity.
 * This tool validates a repository-owned feature inventory; it never treats a
 * declaration, catalog entry or README statement as implementation evidence.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RG_MAX_LINE 8192U
#define RG_MAX_ROWS 4096U
#define RG_FIELD_COUNT 6U

typedef struct rg_feature {
    char *id, *state, *implementation, *verification, *evidence, *next_action;
} rg_feature;
typedef struct rg_counts {
    size_t total, declared, queued, partial, implemented, verified;
    size_t blocked, deferred, rejected, deprecated;
} rg_counts;

static int rg_is_one_of(const char *value, const char *const *items, size_t count)
{
    size_t i;
    for (i = 0U; i < count; ++i) if (strcmp(value, items[i]) == 0) return 1;
    return 0;
}
static int rg_valid_state(const char *state)
{
    static const char *const states[] = {
        "DECLARED", "QUEUED", "PARTIAL", "IMPLEMENTED", "VERIFIED",
        "BLOCKED", "DEFERRED", "REJECTED", "DEPRECATED"
    };
    return rg_is_one_of(state, states, sizeof(states) / sizeof(states[0]));
}
static int rg_valid_id(const char *id)
{
    size_t i;
    if (id == NULL || id[0] == '\0' || strlen(id) >= 128U ||
        (!(id[0] >= 'a' && id[0] <= 'z') && !(id[0] >= '0' && id[0] <= '9'))) return 0;
    for (i = 0U; id[i] != '\0'; ++i) {
        const unsigned char ch = (unsigned char)id[i];
        if (!(islower(ch) || isdigit(ch) || ch == '-' || ch == '_' || ch == '.')) return 0;
    }
    return 1;
}
static int rg_safe_relative_path(const char *path)
{
    const char *segment, *cursor;
    if (path == NULL || path[0] == '\0' || strcmp(path, "-") == 0) return 1;
    if (path[0] == '/' || strchr(path, '\\') != NULL || strchr(path, ':') != NULL) return 0;
    segment = path;
    for (cursor = path; ; ++cursor) {
        if (*cursor == '/' || *cursor == '\0' || *cursor == '#') {
            const size_t length = (size_t)(cursor - segment);
            if (length == 0U || (length == 1U && segment[0] == '.') ||
                (length == 2U && segment[0] == '.' && segment[1] == '.')) return 0;
            if (*cursor == '\0' || *cursor == '#') break;
            segment = cursor + 1;
        }
    }
    return 1;
}
static int rg_file_exists(const char *path)
{
    char local[RG_MAX_LINE];
    const char *hash;
    FILE *file;
    size_t length;
    if (path == NULL || path[0] == '\0' || strcmp(path, "-") == 0) return 0;
    hash = strchr(path, '#');
    length = hash == NULL ? strlen(path) : (size_t)(hash - path);
    if (length == 0U || length >= sizeof(local)) return 0;
    memcpy(local, path, length);
    local[length] = '\0';
    file = fopen(local, "rb");
    if (file == NULL) return 0;
    (void)fclose(file);
    return 1;
}
static int rg_field_is_empty(const char *value)
{
    return value == NULL || value[0] == '\0' || strcmp(value, "-") == 0;
}
static int rg_validate_feature(const rg_feature *feature, char *reason, size_t reason_size)
{
#define RG_FAIL(message) do { (void)snprintf(reason, reason_size, "%s", (message)); return 0; } while (0)
    if (feature == NULL || !rg_valid_id(feature->id)) RG_FAIL("invalid feature id");
    if (!rg_valid_state(feature->state)) RG_FAIL("unknown lifecycle state");
    if (!rg_safe_relative_path(feature->implementation) ||
        !rg_safe_relative_path(feature->verification) ||
        !rg_safe_relative_path(feature->evidence)) RG_FAIL("unsafe or malformed repository-relative path");
    if (rg_field_is_empty(feature->evidence) || !rg_file_exists(feature->evidence))
        RG_FAIL("evidence reference is missing from this checkout");
    if (strcmp(feature->state, "IMPLEMENTED") == 0 || strcmp(feature->state, "VERIFIED") == 0) {
        if (rg_field_is_empty(feature->implementation) || !rg_file_exists(feature->implementation))
            RG_FAIL("implementation path is absent");
        if (rg_field_is_empty(feature->verification) || !rg_file_exists(feature->verification))
            RG_FAIL("verification path is absent");
    }
    if (strcmp(feature->state, "VERIFIED") == 0) {
        if (strncmp(feature->next_action, "ci:", 3U) != 0 || feature->next_action[3] == '\0')
            RG_FAIL("VERIFIED requires a ci:<workflow> receipt label");
    } else if (strcmp(feature->state, "DECLARED") == 0 || strcmp(feature->state, "QUEUED") == 0 ||
               strcmp(feature->state, "PARTIAL") == 0 || strcmp(feature->state, "BLOCKED") == 0 ||
               strcmp(feature->state, "DEFERRED") == 0 || strcmp(feature->state, "REJECTED") == 0 ||
               strcmp(feature->state, "DEPRECATED") == 0) {
        if (rg_field_is_empty(feature->next_action)) RG_FAIL("unfinished/cancelled feature requires a reason or next action");
    }
    reason[0] = '\0';
    return 1;
#undef RG_FAIL
}
static int rg_split_tsv(char *line, char *fields[RG_FIELD_COUNT])
{
    size_t count = 0U;
    char *cursor = line;
    if (line == NULL || fields == NULL) return 0;
    while (count < RG_FIELD_COUNT) {
        char *separator;
        fields[count++] = cursor;
        separator = strchr(cursor, '\t');
        if (separator == NULL) {
            cursor = NULL;
            break;
        }
        if (count == RG_FIELD_COUNT) return 0;
        *separator = '\0';
        cursor = separator + 1;
    }
    return count == RG_FIELD_COUNT && cursor == NULL;
}
static void rg_count_state(rg_counts *counts, const char *state)
{
    ++counts->total;
    if (strcmp(state, "DECLARED") == 0) ++counts->declared;
    else if (strcmp(state, "QUEUED") == 0) ++counts->queued;
    else if (strcmp(state, "PARTIAL") == 0) ++counts->partial;
    else if (strcmp(state, "IMPLEMENTED") == 0) ++counts->implemented;
    else if (strcmp(state, "VERIFIED") == 0) ++counts->verified;
    else if (strcmp(state, "BLOCKED") == 0) ++counts->blocked;
    else if (strcmp(state, "DEFERRED") == 0) ++counts->deferred;
    else if (strcmp(state, "REJECTED") == 0) ++counts->rejected;
    else if (strcmp(state, "DEPRECATED") == 0) ++counts->deprecated;
}
static int rg_self_test(void)
{
    rg_counts counts = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
    rg_feature feature;
    char reason[256];
    char row[] = "demo-feature\tPARTIAL\t-\t-\ttools/realization_gate.c\timplement the missing runtime";
    char *fields[RG_FIELD_COUNT];
    int failures = 0;
#define RG_EXPECT(condition, label) do { if (!(condition)) { \
        (void)fprintf(stderr, "realization-gate self-test: FAIL: %s\n", label); ++failures; \
    } } while (0)
    RG_EXPECT(rg_split_tsv(row, fields), "six-column TSV parser");
    RG_EXPECT(strcmp(fields[0], "demo-feature") == 0, "TSV first field");
    {
        char extra_column[] = "a\tb\tc\td\te\tf\tg";
        RG_EXPECT(!rg_split_tsv(extra_column, fields), "extra TSV columns rejected");
    }
    rg_count_state(&counts, "PARTIAL");
    RG_EXPECT(counts.total == 1U && counts.partial == 1U, "lifecycle counters");
    RG_EXPECT(rg_valid_id("kernel-memory-manager"), "valid feature id");
    RG_EXPECT(!rg_valid_id("Kernel Memory Manager"), "invalid feature id");
    RG_EXPECT(rg_valid_state("VERIFIED"), "known lifecycle state");
    RG_EXPECT(!rg_valid_state("DONE"), "unknown lifecycle state");
    RG_EXPECT(rg_safe_relative_path("src/core/module.c"), "relative path");
    RG_EXPECT(!rg_safe_relative_path("../../outside.c"), "parent traversal rejected");
    RG_EXPECT(!rg_safe_relative_path("/etc/passwd"), "absolute path rejected");
    RG_EXPECT(!rg_safe_relative_path("C:\\temp\\file"), "drive path rejected");
    feature.id = "claim-only-feature";
    feature.state = "VERIFIED";
    feature.implementation = "-";
    feature.verification = "-";
    feature.evidence = "tools/realization_gate.c";
    feature.next_action = "ci:realization-audit";
    RG_EXPECT(!rg_validate_feature(&feature, reason, sizeof(reason)),
              "VERIFIED without implementation and tests rejected");
    feature.state = "BLOCKED";
    feature.next_action = "waiting for a concrete platform backend";
    RG_EXPECT(rg_validate_feature(&feature, reason, sizeof(reason)),
              "explicit blocker remains auditable");
#undef RG_EXPECT
    if (failures != 0) {
        (void)fprintf(stderr, "realization-gate self-test: %d failure(s)\n", failures);
        return 1;
    }
    (void)puts("realization-gate self-test: PASS");
    return 0;
}
static int rg_audit(const char *manifest_path, int release_mode, const char *queue_path)
{
    FILE *file = fopen(manifest_path, "rb");
    FILE *queue = NULL;
    char line[RG_MAX_LINE];
    char ids[RG_MAX_ROWS][128];
    size_t id_count = 0U, line_number = 0U;
    int header_seen = 0, errors = 0, pending = 0;
    rg_counts counts = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
    if (file == NULL) {
        (void)fprintf(stderr, "realization-gate: cannot open manifest: %s\n", manifest_path);
        return 2;
    }
    if (queue_path != NULL) {
        queue = fopen(queue_path, "wb");
        if (queue == NULL) {
            (void)fprintf(stderr, "realization-gate: cannot create queue: %s\n", queue_path);
            (void)fclose(file);
            return 2;
        }
        (void)fprintf(queue, "id\tstate\tevidence\tnext_action_or_blocker\n");
    }
    while (fgets(line, (int)sizeof(line), file) != NULL) {
        char *fields[RG_FIELD_COUNT];
        rg_feature feature;
        char reason[256];
        size_t i, length;
        ++line_number;
        length = strlen(line);
        if (length == sizeof(line) - 1U && line[length - 1U] != '\n') {
            (void)fprintf(stderr, "line %lu: row exceeds %u bytes\n", (unsigned long)line_number, (unsigned int)RG_MAX_LINE);
            ++errors;
            continue;
        }
        while (length > 0U && (line[length - 1U] == '\n' || line[length - 1U] == '\r'))
            line[--length] = '\0';
        if (length == 0U || line[0] == '#') continue;
        if (!header_seen) {
            static const char expected[] = "id\tstate\timplementation\tverification\tevidence\tnext_action_or_blocker";
            if (strcmp(line, expected) != 0) {
                (void)fprintf(stderr, "line %lu: invalid header; expected: %s\n", (unsigned long)line_number, expected);
                ++errors;
            }
            header_seen = 1;
            continue;
        }
        if (!rg_split_tsv(line, fields)) {
            (void)fprintf(stderr, "line %lu: expected exactly six tab-separated fields\n", (unsigned long)line_number);
            ++errors;
            continue;
        }
        feature.id = fields[0];
        feature.state = fields[1];
        feature.implementation = fields[2];
        feature.verification = fields[3];
        feature.evidence = fields[4];
        feature.next_action = fields[5];
        if (!rg_validate_feature(&feature, reason, sizeof(reason))) {
            (void)fprintf(stderr, "line %lu [%s]: %s\n", (unsigned long)line_number, feature.id, reason);
            ++errors;
            continue;
        }
        for (i = 0U; i < id_count; ++i) {
            if (strcmp(ids[i], feature.id) == 0) {
                (void)fprintf(stderr, "line %lu: duplicate feature id: %s\n", (unsigned long)line_number, feature.id);
                ++errors;
                break;
            }
        }
        if (i < id_count) continue;
        if (id_count >= RG_MAX_ROWS) {
            (void)fprintf(stderr, "manifest exceeds %u feature rows\n", (unsigned int)RG_MAX_ROWS);
            ++errors;
            break;
        }
        (void)snprintf(ids[id_count], sizeof(ids[id_count]), "%s", feature.id);
        ++id_count;
        rg_count_state(&counts, feature.state);
        if (strcmp(feature.state, "VERIFIED") != 0 &&
            strcmp(feature.state, "DEPRECATED") != 0 &&
            strcmp(feature.state, "REJECTED") != 0) {
            ++pending;
            (void)printf("[%s] %s — %s\n", feature.state, feature.id, feature.next_action);
            if (queue != NULL) (void)fprintf(queue, "%s\t%s\t%s\t%s\n",
                feature.id, feature.state, feature.evidence, feature.next_action);
        }
    }
    if (ferror(file)) {
        (void)fprintf(stderr, "realization-gate: read error in %s\n", manifest_path);
        ++errors;
    }
    (void)fclose(file);
    if (queue != NULL && fclose(queue) != 0) {
        (void)fprintf(stderr, "realization-gate: failed to flush queue: %s\n", queue_path);
        ++errors;
    }
    if (!header_seen) {
        (void)fprintf(stderr, "realization-gate: manifest has no header\n");
        ++errors;
    }
    if (counts.total == 0U) {
        (void)fprintf(stderr, "realization-gate: empty feature inventory is not allowed\n");
        ++errors;
    }
    (void)printf("\nRealization audit: %lu feature(s) | declared=%lu queued=%lu partial=%lu implemented=%lu verified=%lu blocked=%lu deferred=%lu rejected=%lu deprecated=%lu\n",
        (unsigned long)counts.total, (unsigned long)counts.declared,
        (unsigned long)counts.queued, (unsigned long)counts.partial,
        (unsigned long)counts.implemented, (unsigned long)counts.verified,
        (unsigned long)counts.blocked, (unsigned long)counts.deferred,
        (unsigned long)counts.rejected, (unsigned long)counts.deprecated);
    if (errors != 0) {
        (void)fprintf(stderr, "realization-gate: audit failed with %d metadata error(s)\n", errors);
        return 2;
    }
    if (release_mode && pending != 0) {
        (void)fprintf(stderr, "realization-gate: release blocked; %d active feature(s) lack VERIFIED evidence\n", pending);
        return 3;
    }
    if (pending != 0) (void)printf("realization-gate: inventory is valid; %d feature(s) remain active and unverified\n", pending);
    else (void)printf("realization-gate: every active feature has VERIFIED evidence\n");
    return 0;
}
int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) return rg_self_test();
    if (argc == 3 && strcmp(argv[1], "--audit") == 0) return rg_audit(argv[2], 0, NULL);
    if (argc == 3 && strcmp(argv[1], "--release") == 0) return rg_audit(argv[2], 1, NULL);
    if (argc == 4 && strcmp(argv[1], "--queue") == 0) return rg_audit(argv[2], 0, argv[3]);
    (void)fprintf(stderr,
        "Usage: %s --self-test\n       %s --audit <manifest.tsv>\n       %s --release <manifest.tsv>\n       %s --queue <manifest.tsv> <queue.tsv>\n",
        argv[0], argv[0], argv[0], argv[0]);
    return 64;
}
