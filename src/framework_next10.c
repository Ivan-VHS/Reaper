#include "reaper/framework_next10.h"

#include <ctype.h>
#include <string.h>

#define NEXT10_FRAMEWORK(id_, name_, domain_, file_, responsibility_) \
    { id_, name_, domain_, file_, responsibility_ }

static const ReaperNext10FrameworkSpec NEXT10_FRAMEWORKS[] = {
    NEXT10_FRAMEWORK("flow123", "Flow123", "workflow",
        "frameworks/next10/flow123.rpr",
        "Ordered workflow stages and dependency-ready work"),
    NEXT10_FRAMEWORK("reprep", "RepRep", "replication",
        "frameworks/next10/reprep.rpr",
        "Bounded repetition plans and stable de-duplication"),
    NEXT10_FRAMEWORK("beppo-grillo", "Beppo Grillo", "events",
        "frameworks/next10/beppo_grillo.rpr",
        "Ordered event streams and bounded subscription delivery"),
    NEXT10_FRAMEWORK("silican", "Silican", "typed-data",
        "frameworks/next10/silican.rpr",
        "Typed schema validation and record projection"),
    NEXT10_FRAMEWORK("so-sweetie", "So Sweetie", "results",
        "frameworks/next10/so_sweetie.rpr",
        "Explicit success/failure values and error accumulation"),
    NEXT10_FRAMEWORK("pacific-planet", "Pacific Planet", "distributed-policy",
        "frameworks/next10/pacific_planet.rpr",
        "Topology checks, region-diverse replicas and quorums"),
    NEXT10_FRAMEWORK("jui-fennemen", "JUI-fennemen", "ui-state",
        "frameworks/next10/jui-fennemen.rpr",
        "Declarative UI state and event transition contracts"),
    NEXT10_FRAMEWORK("hlopchinso", "HlopCHINSO", "bulk-data",
        "frameworks/next10/hlopchinso.rpr",
        "Contiguous chunk manifests and backpressure policy"),
    NEXT10_FRAMEWORK("barre", "BARRE", "api-boundaries",
        "frameworks/next10/barre.rpr",
        "Route-table validation and quota admission"),
    NEXT10_FRAMEWORK("treath", "Treath", "cooperative-concurrency",
        "frameworks/next10/treath.rpr",
        "Task DAGs and bounded cooperative ready batches")
};

static int ascii_case_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) {
        return 0;
    }

    while (*left != '\0' && *right != '\0') {
        const unsigned char left_char = (unsigned char)*left;
        const unsigned char right_char = (unsigned char)*right;
        if (tolower(left_char) != tolower(right_char)) {
            return 0;
        }
        ++left;
        ++right;
    }

    return *left == '\0' && *right == '\0';
}

static int nonempty_text(const char *value) {
    return value != NULL && value[0] != '\0';
}

static int valid_id(const char *id) {
    size_t index;

    if (!nonempty_text(id) || id[0] == '-' || id[strlen(id) - 1U] == '-') {
        return 0;
    }

    for (index = 0U; id[index] != '\0'; ++index) {
        const unsigned char character = (unsigned char)id[index];
        if (!((character >= 'a' && character <= 'z') ||
              (character >= '0' && character <= '9') ||
              character == '-')) {
            return 0;
        }
        if (character == '-' && id[index + 1U] == '-') {
            return 0;
        }
    }

    return 1;
}

size_t reaper_next10_framework_count(void) {
    return sizeof(NEXT10_FRAMEWORKS) / sizeof(NEXT10_FRAMEWORKS[0]);
}

const ReaperNext10FrameworkSpec *reaper_next10_framework_at(size_t index) {
    if (index >= reaper_next10_framework_count()) {
        return NULL;
    }
    return &NEXT10_FRAMEWORKS[index];
}

const ReaperNext10FrameworkSpec *reaper_next10_framework_find(const char *name_or_id) {
    size_t index;

    if (!nonempty_text(name_or_id)) {
        return NULL;
    }

    for (index = 0U; index < reaper_next10_framework_count(); ++index) {
        const ReaperNext10FrameworkSpec *spec = &NEXT10_FRAMEWORKS[index];
        if (ascii_case_equal(name_or_id, spec->id) ||
            ascii_case_equal(name_or_id, spec->name)) {
            return spec;
        }
    }

    return NULL;
}

int reaper_next10_framework_catalog_validate(void) {
    size_t left_index;

    for (left_index = 0U; left_index < reaper_next10_framework_count(); ++left_index) {
        const ReaperNext10FrameworkSpec *left = &NEXT10_FRAMEWORKS[left_index];
        size_t right_index;

        if (!valid_id(left->id) || !nonempty_text(left->name) ||
            !nonempty_text(left->domain) || !nonempty_text(left->source_path) ||
            !nonempty_text(left->responsibility)) {
            return 0;
        }

        if (strncmp(left->source_path, "frameworks/next10/", 18U) != 0) {
            return 0;
        }

        for (right_index = left_index + 1U;
             right_index < reaper_next10_framework_count();
             ++right_index) {
            const ReaperNext10FrameworkSpec *right = &NEXT10_FRAMEWORKS[right_index];
            if (ascii_case_equal(left->id, right->id) ||
                ascii_case_equal(left->name, right->name) ||
                ascii_case_equal(left->domain, right->domain)) {
                return 0;
            }
        }
    }

    return reaper_next10_framework_count() == 10U;
}
