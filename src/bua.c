#include "reaper/bua.h"

static const ReaperBUADomain DOMAINS[] = {
    {
        "language", "Language Core", "reaper.bua.language.v1",
        "Canonical syntax, names, types, effects, AST, IR, optimization and code generation."
    },
    {
        "runtime", "Execution Runtime", "reaper.bua.runtime.v1",
        "Values, calls, closures, execution state, errors, lifecycle and service composition."
    },
    {
        "memory", "Memory and Resources", "reaper.bua.memory.v1",
        "Ownership, allocation regions, quotas, resource budgets and deterministic release."
    },
    {
        "data", "Data and Collections", "reaper.bua.data.v1",
        "Collections, schemas, records, serialization, transactions and deterministic transforms."
    },
    {
        "modules", "Modules and Packages", "reaper.bua.modules.v1",
        "Imports, namespaces, package resolution, dependency graphs, versions and provenance."
    },
    {
        "concurrency", "Concurrency and Streams", "reaper.bua.concurrency.v1",
        "Structured tasks, cancellation, synchronization, channels, back-pressure and streams."
    },
    {
        "io", "Host I/O", "reaper.bua.io.v1",
        "Filesystem, network, process, clock and device access through explicit host adapters."
    },
    {
        "security", "Capabilities and Security", "reaper.bua.security.v1",
        "Least-authority grants, policy checks, trust boundaries and secret-reference handling."
    },
    {
        "interop", "Interoperability and ABI", "reaper.bua.interop.v1",
        "C ABI, DABI64, FFI, typed marshalling, target layouts and foreign-host contracts."
    },
    {
        "diagnostics", "Diagnostics and Observability", "reaper.bua.diagnostics.v1",
        "Source maps, spans, structured diagnostics, tracing, telemetry and provenance."
    },
    {
        "text", "Text and Localization", "reaper.bua.text.v1",
        "Text primitives, locale negotiation, message formatting and language resources."
    },
    {
        "delivery", "Build and Delivery", "reaper.bua.delivery.v1",
        "Toolchain profiles, quality gates, test evidence, reproducible builds and release manifests."
    }
};

#define LEGACY(id_, name_, domain_, registry_) \
    { (id_), (name_), (domain_), (registry_), REAPER_BUA_LEGACY_INVENTORY_ONLY }

static const ReaperBUALegacyBinding LEGACY_BINDINGS[] = {
    LEGACY("codex-no", "CodexNo", "language", "framework-federation"),
    LEGACY("joint-baby", "Joint Baby", "interop", "framework-federation"),
    LEGACY("correpse", "Correpse", "modules", "framework-federation"),
    LEGACY("allocate-purpose", "Allocate Purpose", "memory", "framework-federation"),
    LEGACY("collillioi", "Collillioi", "data", "framework-federation"),
    LEGACY("aspdoi", "Aspdoi", "concurrency", "framework-federation"),
    LEGACY("asjiop", "ASJIOP", "interop", "framework-federation"),
    LEGACY("alllll", "ALLLLL", "language", "framework-federation"),
    LEGACY("zabor", "Zabor", "security", "framework-federation"),
    LEGACY("vjinz", "Vjinz", "diagnostics", "framework-federation"),
    LEGACY("supreme-boy", "SupremeBoy", "delivery", "framework-federation"),
    LEGACY("chee-now", "CheeNow", "concurrency", "framework-federation"),
    LEGACY("humble-bumble", "HumbleBumble", "runtime", "framework-federation"),
    LEGACY("hub2", "Hub2", "runtime", "framework-federation"),
    LEGACY("kloz", "Kloz", "modules", "framework-federation"),
    LEGACY("co", "CO", "runtime", "framework-federation"),
    LEGACY("cripplebo", "CrippleBO", "runtime", "framework-federation"),
    LEGACY("ripplecripple", "RippleCripple", "concurrency", "framework-federation"),
    LEGACY("secator", "Secator", "security", "framework-federation"),
    LEGACY("pollatia", "PollATIA", "diagnostics", "framework-federation"),

    LEGACY("lokaliza", "Lokaliza", "text", "framework-family"),
    LEGACY("sealise", "Sealise", "modules", "framework-family"),
    LEGACY("blebby", "Blebby", "modules", "framework-family"),
    LEGACY("centen", "Centen", "memory", "framework-family"),
    LEGACY("kaso", "Kaso", "data", "framework-family"),
    LEGACY("shinnn", "Shinnn", "language", "framework-family"),
    LEGACY("porteo", "Porteo", "runtime", "framework-family"),
    LEGACY("portable-bortable", "Portable Bortable", "interop", "framework-family"),
    LEGACY("swo", "SWO", "delivery", "framework-family"),
    LEGACY("scohope", "ScoHOPE", "runtime", "framework-family")
};

#undef LEGACY

static int ascii_equal_case_insensitive(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;

    while (*left != '\0' && *right != '\0') {
        char a = *left;
        char b = *right;

        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;

        ++left;
        ++right;
    }

    return *left == '\0' && *right == '\0';
}

static int text_present(const char *value) {
    return value != NULL && value[0] != '\0';
}

static const ReaperBUADomain *domain_find_exact(const char *id) {
    for (size_t i = 0U; i < reaper_bua_domain_count(); ++i) {
        const ReaperBUADomain *domain = &DOMAINS[i];
        if (ascii_equal_case_insensitive(domain->id, id)) return domain;
    }
    return NULL;
}

uint32_t reaper_bua_abi_version(void) {
    return REAPER_BUA_ABI_VERSION;
}

size_t reaper_bua_domain_count(void) {
    return sizeof(DOMAINS) / sizeof(DOMAINS[0]);
}

const ReaperBUADomain *reaper_bua_domain_at(size_t index) {
    if (index >= reaper_bua_domain_count()) return NULL;
    return &DOMAINS[index];
}

const ReaperBUADomain *reaper_bua_domain_find(const char *id_or_name) {
    if (!text_present(id_or_name)) return NULL;

    for (size_t i = 0U; i < reaper_bua_domain_count(); ++i) {
        const ReaperBUADomain *domain = &DOMAINS[i];
        if (ascii_equal_case_insensitive(domain->id, id_or_name) ||
            ascii_equal_case_insensitive(domain->name, id_or_name)) {
            return domain;
        }
    }
    return NULL;
}

size_t reaper_bua_legacy_binding_count(void) {
    return sizeof(LEGACY_BINDINGS) / sizeof(LEGACY_BINDINGS[0]);
}

const ReaperBUALegacyBinding *reaper_bua_legacy_binding_at(size_t index) {
    if (index >= reaper_bua_legacy_binding_count()) return NULL;
    return &LEGACY_BINDINGS[index];
}

const ReaperBUALegacyBinding *reaper_bua_legacy_binding_find(
    const char *id_or_name
) {
    if (!text_present(id_or_name)) return NULL;

    for (size_t i = 0U; i < reaper_bua_legacy_binding_count(); ++i) {
        const ReaperBUALegacyBinding *binding = &LEGACY_BINDINGS[i];
        if (ascii_equal_case_insensitive(binding->id, id_or_name) ||
            ascii_equal_case_insensitive(binding->name, id_or_name)) {
            return binding;
        }
    }
    return NULL;
}

int reaper_bua_catalog_validate(void) {
    for (size_t i = 0U; i < reaper_bua_domain_count(); ++i) {
        const ReaperBUADomain *left = &DOMAINS[i];
        if (!text_present(left->id) || !text_present(left->name) ||
            !text_present(left->contract) || !text_present(left->responsibility)) {
            return 0;
        }

        for (size_t j = i + 1U; j < reaper_bua_domain_count(); ++j) {
            const ReaperBUADomain *right = &DOMAINS[j];
            if (ascii_equal_case_insensitive(left->id, right->id) ||
                ascii_equal_case_insensitive(left->name, right->name)) {
                return 0;
            }
        }
    }

    for (size_t i = 0U; i < reaper_bua_legacy_binding_count(); ++i) {
        const ReaperBUALegacyBinding *left = &LEGACY_BINDINGS[i];
        if (!text_present(left->id) || !text_present(left->name) ||
            !text_present(left->source_registry) ||
            left->state != REAPER_BUA_LEGACY_INVENTORY_ONLY ||
            domain_find_exact(left->domain_id) == NULL) {
            return 0;
        }

        for (size_t j = i + 1U; j < reaper_bua_legacy_binding_count(); ++j) {
            const ReaperBUALegacyBinding *right = &LEGACY_BINDINGS[j];
            if (ascii_equal_case_insensitive(left->id, right->id) ||
                ascii_equal_case_insensitive(left->name, right->name)) {
                return 0;
            }
        }
    }

    return 1;
}

const char *reaper_bua_legacy_state_name(ReaperBUALegacyState state) {
    switch (state) {
        case REAPER_BUA_LEGACY_INVENTORY_ONLY:
            return "inventory-only";
        default:
            return "unknown";
    }
}
