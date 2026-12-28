#include "reaper/file_composition.h"
#include "reaper/neko.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const supported_atoms[] = {"ne", "ka", "cp"};

static void set_error(ReaperComposeError *error, ReaperComposeStatus status,
                      size_t item_index, const char *message) {
    if (error == NULL) return;
    error->status = status;
    error->item_index = item_index;
    (void)snprintf(error->message, sizeof error->message, "%s", message);
}

const char *reaper_compose_status_name(ReaperComposeStatus status) {
    switch (status) {
    case REAPER_COMPOSE_OK: return "ok";
    case REAPER_COMPOSE_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_COMPOSE_UNSUPPORTED_ATOM: return "unsupported-atom";
    case REAPER_COMPOSE_DUPLICATE_ATOM: return "duplicate-atom";
    case REAPER_COMPOSE_CAPACITY_EXCEEDED: return "capacity-exceeded";
    case REAPER_COMPOSE_INVALID_FILENAME: return "invalid-filename";
    case REAPER_COMPOSE_INVALID_MODULE_ID: return "invalid-module-id";
    case REAPER_COMPOSE_DUPLICATE_MODULE: return "duplicate-module";
    case REAPER_COMPOSE_CONFLICTING_MODULE: return "conflicting-module";
    case REAPER_COMPOSE_MISSING_DEPENDENCY: return "missing-dependency";
    case REAPER_COMPOSE_DEPENDENCY_CYCLE: return "dependency-cycle";
    case REAPER_COMPOSE_NON_NEURAL_SOURCE: return "non-neural-source";
    case REAPER_COMPOSE_MALFORMED_SOURCE: return "malformed-source";
    }
    return "unknown";
}

static int atom_index(const char *atom) {
    size_t i;
    if (atom == NULL) return -1;
    if (atom[0] == '.') ++atom;
    if (strlen(atom) != 2u) return -1;
    for (i = 0u; i < sizeof supported_atoms / sizeof supported_atoms[0]; ++i) {
        if (strcmp(atom, supported_atoms[i]) == 0) return (int)i;
    }
    return -1;
}

ReaperComposeStatus reaper_file_extension_compose(
    const char *const *atoms, size_t atom_count, char *output,
    size_t output_capacity, ReaperComposeError *error) {
    char combined[REAPER_NEKO_MAX_CODE_LENGTH + 1u] = "";
    char next[REAPER_NEKO_MAX_CODE_LENGTH + 1u];
    size_t i, combined_length = 0u;
    ReaperNekoStatus neko_status;

    if (error != NULL) memset(error, 0, sizeof *error);
    if (atoms == NULL || atom_count == 0u || output == NULL) {
        set_error(error, REAPER_COMPOSE_INVALID_ARGUMENT, 0u,
                  "two-letter codes and output storage are required");
        return REAPER_COMPOSE_INVALID_ARGUMENT;
    }
    if (atom_count > REAPER_FILE_EXTENSION_MAX_ATOMS) {
        set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, 0u,
                  "too many extension-code pairs");
        return REAPER_COMPOSE_CAPACITY_EXCEEDED;
    }

    for (i = 0u; i < atom_count; ++i) {
        char pair[3];
        const char *value = atoms[i];
        if (value != NULL && value[0] == '.') ++value;
        neko_status = reaper_neko_pair_normalize(value, pair, sizeof pair);
        if (neko_status != REAPER_NEKO_OK) {
            set_error(error, REAPER_COMPOSE_UNSUPPORTED_ATOM, i,
                      "each extension component must contain exactly two ASCII letters");
            if (output_capacity > 0u) output[0] = '\0';
            return REAPER_COMPOSE_UNSUPPORTED_ATOM;
        }
        if (i == 0u) {
            memcpy(combined, pair, sizeof pair);
            combined_length = 2u;
        } else {
            size_t next_length = 0u;
            neko_status = reaper_neko_compose_codes(
                combined, pair, next, sizeof next, &next_length);
            if (neko_status != REAPER_NEKO_OK) {
                set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, i,
                          "composed extension code exceeds the NEKO limit");
                if (output_capacity > 0u) output[0] = '\0';
                return REAPER_COMPOSE_CAPACITY_EXCEEDED;
            }
            memcpy(combined, next, next_length + 1u);
            combined_length = next_length;
        }
    }

    if (output_capacity <= combined_length) {
        set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, 0u,
                  "output buffer is too small for the composed extension");
        if (output_capacity > 0u) output[0] = '\0';
        return REAPER_COMPOSE_CAPACITY_EXCEEDED;
    }
    memcpy(output, combined, combined_length + 1u);
    return REAPER_COMPOSE_OK;
}

static int is_valid_compound(const char *text, size_t length) {
    size_t validated_length = 0u;
    if (length > REAPER_NEKO_MAX_CODE_LENGTH) return 0;
    if (reaper_neko_code_chain_validate(text, &validated_length) != REAPER_NEKO_OK) return 0;
    return validated_length == length;
}

ReaperComposeStatus reaper_file_extension_parse(
    const char *path, char *compound, size_t compound_capacity,
    char *language, size_t language_capacity, ReaperComposeError *error) {
    const char *filename_start;
    const char *last_dot;
    size_t language_length;
    if (error != NULL) memset(error, 0, sizeof *error);
    if (path == NULL || compound == NULL || language == NULL ||
        compound_capacity == 0u || language_capacity == 0u) {
        set_error(error, REAPER_COMPOSE_INVALID_ARGUMENT, 0u,
                  "path and non-empty compound/language output buffers are required");
        return REAPER_COMPOSE_INVALID_ARGUMENT;
    }
    filename_start = path;
    {
        const char *slash = strrchr(path, '/');
        const char *backslash = strrchr(path, '\\');
        if (slash != NULL && slash + 1u > filename_start) filename_start = slash + 1u;
        if (backslash != NULL && backslash + 1u > filename_start) filename_start = backslash + 1u;
    }
    last_dot = strrchr(filename_start, '.');
    if (last_dot == NULL || last_dot[1] == '\0') {
        set_error(error, REAPER_COMPOSE_INVALID_FILENAME, 0u,
                  "filename must end with a language extension such as .rpr");
        return REAPER_COMPOSE_INVALID_FILENAME;
    }
    language_length = strlen(last_dot + 1u);
    if (language_length + 1u > language_capacity) {
        set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, 0u,
                  "language extension output buffer is too small");
        return REAPER_COMPOSE_CAPACITY_EXCEEDED;
    }
    memcpy(language, last_dot + 1u, language_length + 1u);
    compound[0] = '\0';

    /* The component immediately before .rpr is a compound tag only when all
     * of its two-letter atoms are registered. This keeps ordinary dotted
     * basenames such as model.v2.rpr valid and untagged. */
    if (last_dot > filename_start) {
        const char *compound_end = last_dot;
        const char *compound_start = compound_end;
        size_t compound_length;
        while (compound_start > filename_start && compound_start[-1] != '.')
            --compound_start;
        if (compound_start > filename_start && compound_start[-1] == '.') {
            compound_length = (size_t)(compound_end - compound_start);
            if (is_valid_compound(compound_start, compound_length)) {
                if (compound_length + 1u > compound_capacity) {
                    set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, 0u,
                              "compound extension output buffer is too small");
                    return REAPER_COMPOSE_CAPACITY_EXCEEDED;
                }
                memcpy(compound, compound_start, compound_length);
                compound[compound_length] = '\0';
            }
        }
    }
    return REAPER_COMPOSE_OK;
}

static int contains_ascii_casefold(const char *line, size_t length,
                                   const char *needle) {
    size_t i, j;
    const size_t needle_length = strlen(needle);
    if (needle_length == 0u || needle_length > length) return 0;
    for (i = 0u; i + needle_length <= length; ++i) {
        for (j = 0u; j < needle_length; ++j) {
            const unsigned char left = (unsigned char)line[i + j];
            const unsigned char right = (unsigned char)needle[j];
            if (tolower(left) != tolower(right)) break;
        }
        if (j == needle_length) return 1;
    }
    return 0;
}

static int line_has_any(const char *line, size_t length,
                        const char *const *words, size_t word_count) {
    size_t i;
    for (i = 0u; i < word_count; ++i) {
        if (contains_ascii_casefold(line, length, words[i])) return 1;
    }
    return 0;
}

static size_t count_word_signals(const char *line, size_t length,
                                 const char *const *words, size_t word_count) {
    size_t i, count = 0u;
    for (i = 0u; i < word_count; ++i) {
        if (contains_ascii_casefold(line, length, words[i])) ++count;
    }
    return count;
}

static int explicit_kind(const char *source, size_t source_bytes) {
    static const struct { const char *tag; int kind; } tags[] = {
        {"# reaper-extension: ne", REAPER_SOURCE_NEURAL},
        {"// reaper-extension: ne", REAPER_SOURCE_NEURAL},
        {"# reaper-extension: ka", REAPER_SOURCE_KNOWLEDGE_ADAPTER},
        {"// reaper-extension: ka", REAPER_SOURCE_KNOWLEDGE_ADAPTER},
        {"# reaper-extension: cp", REAPER_SOURCE_COMPOSITION_PROFILE},
        {"// reaper-extension: cp", REAPER_SOURCE_COMPOSITION_PROFILE}
    };
    size_t i, line_start = 0u;
    while (line_start < source_bytes) {
        size_t line_end = line_start;
        size_t first = line_start;
        while (line_end < source_bytes && source[line_end] != '\n') ++line_end;
        while (first < line_end && (source[first] == ' ' || source[first] == '\t' || source[first] == '\r')) ++first;
        for (i = 0u; i < sizeof tags / sizeof tags[0]; ++i) {
            const size_t tag_length = strlen(tags[i].tag);
            if (line_end - first >= tag_length &&
                memcmp(source + first, tags[i].tag, tag_length) == 0 &&
                (line_end - first == tag_length || source[first + tag_length] == ' ' ||
                 source[first + tag_length] == '\t' || source[first + tag_length] == '\r'))
                return tags[i].kind;
        }
        if (line_end - line_start > 0u && source[line_start] != '#' && source[line_start] != '/') break;
        line_start = line_end + (line_end < source_bytes ? 1u : 0u);
    }
    return REAPER_SOURCE_OTHER;
}

ReaperSourceKind reaper_source_classify(const char *source,
                                        size_t source_bytes,
                                        unsigned *confidence) {
    static const char *const neural_words[] = {
        "neural", "neuron", "tensor", "activation", "inference", "gradient",
        "backprop", "embedding", "attention", "weights", "optimizer", "model",
        "нейрон", "нейросет", "тензор", "активац", "инферен", "градиент",
        "эмбеддинг", "нейромод", "нейрофункц"
    };
    static const char *const knowledge_words[] = {
        "knowledge adapter", "knowledge_base", "knowledge graph", "vocabulary",
        "ontology", "embedding map", "словар", "онтолог", "база знаний"
    };
    static const char *const composition_words[] = {
        "composition profile", "compose module", "module manifest", "depends_on",
        "composition_order", "профиль композиции", "манифест модул"
    };
    static const char *const code_words[] = {
        "craft", "make", "vary", "yield", "emit", "when", "each", "loop", "::", ":="
    };
    ReaperSourceKind kind;
    size_t line_start = 0u, meaningful_lines = 0u, neural_lines = 0u;
    size_t neural_hits = 0u, code_lines = 0u, knowledge_hits = 0u, composition_hits = 0u;
    unsigned score = 0u;
    if (confidence != NULL) *confidence = 0u;
    if (source == NULL || source_bytes == 0u || memchr(source, '\0', source_bytes) != NULL)
        return REAPER_SOURCE_OTHER;

    kind = (ReaperSourceKind)explicit_kind(source, source_bytes);
    if (kind != REAPER_SOURCE_OTHER) {
        if (confidence != NULL) *confidence = 100u;
        return kind;
    }

    while (line_start < source_bytes) {
        size_t line_end = line_start;
        size_t i;
        const char *line;
        size_t length;
        int neural_line, code_line;
        while (line_end < source_bytes && source[line_end] != '\n') ++line_end;
        line = source + line_start;
        length = line_end - line_start;
        while (length > 0u && (line[length - 1u] == '\r' || line[length - 1u] == ' ' || line[length - 1u] == '\t')) --length;
        i = 0u;
        while (i < length && (line[i] == ' ' || line[i] == '\t')) ++i;
        if (i < length && line[i] != '#') {
            ++meaningful_lines;
            neural_line = line_has_any(line + i, length - i, neural_words,
                                       sizeof neural_words / sizeof neural_words[0]);
            code_line = line_has_any(line + i, length - i, code_words,
                                     sizeof code_words / sizeof code_words[0]);
            if (neural_line) ++neural_lines;
            neural_hits += count_word_signals(line + i, length - i, neural_words,
                                               sizeof neural_words / sizeof neural_words[0]);
            if (code_line) ++code_lines;
            knowledge_hits += count_word_signals(line + i, length - i, knowledge_words,
                                                   sizeof knowledge_words / sizeof knowledge_words[0]);
            composition_hits += count_word_signals(line + i, length - i, composition_words,
                                                     sizeof composition_words / sizeof composition_words[0]);
        }
        line_start = line_end + (line_end < source_bytes ? 1u : 0u);
    }
    if (neural_hits > 10u) neural_hits = 10u;
    if (code_lines > 10u) code_lines = 10u;
    score = (unsigned)(neural_hits * 15u + code_lines * 5u);
    if (score > 100u) score = 100u;
    if (confidence != NULL) *confidence = score;
    if (knowledge_hits >= 2u && knowledge_hits >= neural_hits) return REAPER_SOURCE_KNOWLEDGE_ADAPTER;
    if (composition_hits >= 2u && composition_hits >= neural_hits) return REAPER_SOURCE_COMPOSITION_PROFILE;
    if (neural_hits >= 3u || (neural_hits >= 2u && code_lines >= 2u && meaningful_lines > 0u &&
        neural_lines * 2u >= meaningful_lines)) return REAPER_SOURCE_NEURAL;
    return REAPER_SOURCE_OTHER;
}

const char *reaper_source_kind_atom(ReaperSourceKind kind) {
    switch (kind) {
    case REAPER_SOURCE_NEURAL: return "ne";
    case REAPER_SOURCE_KNOWLEDGE_ADAPTER: return "ka";
    case REAPER_SOURCE_COMPOSITION_PROFILE: return "cp";
    case REAPER_SOURCE_OTHER: break;
    }
    return NULL;
}

static int valid_module_id(const char *id) {
    size_t i, length;
    if (id == NULL || id[0] == '\0') return 0;
    length = strlen(id);
    if (length >= REAPER_NEURAL_MODULE_ID_MAX) return 0;
    for (i = 0u; i < length; ++i) {
        const unsigned char ch = (unsigned char)id[i];
        if (!((ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
              (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
              (ch >= (unsigned char)'0' && ch <= (unsigned char)'9') ||
              ch == (unsigned char)'_' || ch == (unsigned char)'-' ||
              ch == (unsigned char)'.')) return 0;
    }
    return 1;
}

static int find_module(const ReaperNeuralSource *sources, size_t count,
                       const char *module_id) {
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (strcmp(sources[i].module_id, module_id) == 0) return (int)i;
    }
    return -1;
}

static int append_bytes(char *output, size_t capacity, size_t *used,
                        const char *bytes, size_t length) {
    if (length > capacity - *used - (*used < capacity ? 1u : 0u)) return 0;
    if (length > 0u) memcpy(output + *used, bytes, length);
    *used += length;
    output[*used] = '\0';
    return 1;
}

ReaperComposeStatus reaper_neural_compose(
    const ReaperNeuralSource *sources, size_t source_count,
    char *output, size_t output_capacity, size_t *output_bytes,
    char *compound_extension, size_t extension_capacity,
    ReaperComposeError *error) {
    size_t i, emitted = 0u, used = 0u;
    size_t order[REAPER_NEURAL_MODULE_MAX_COUNT];
    unsigned char selected[REAPER_NEURAL_MODULE_MAX_COUNT] = {0u};
    unsigned char atom_seen[3] = {0u};
    const char *atoms[3];
    size_t atom_count = 0u;
    ReaperComposeStatus status;
    static const char header[] = "# Generated by Reaper neural source fusion v1.\n# Source fragments are concatenated in dependency order.\n\n";
    if (error != NULL) memset(error, 0, sizeof *error);
    if (output_bytes != NULL) *output_bytes = 0u;
    if (compound_extension != NULL && extension_capacity > 0u) compound_extension[0] = '\0';
    if (sources == NULL || source_count == 0u || source_count > REAPER_NEURAL_MODULE_MAX_COUNT ||
        output == NULL || output_capacity == 0u || output_bytes == NULL ||
        compound_extension == NULL || extension_capacity == 0u) {
        set_error(error, REAPER_COMPOSE_INVALID_ARGUMENT, 0u,
                  "a bounded source list and output buffers are required");
        return REAPER_COMPOSE_INVALID_ARGUMENT;
    }
    output[0] = '\0';
    for (i = 0u; i < source_count; ++i) {
        size_t j;
        int atom;
        ReaperSourceKind detected_kind;
        ReaperSourceKind expected_kind;
        if (!valid_module_id(sources[i].module_id) || sources[i].source == NULL ||
            sources[i].source_bytes == 0u || memchr(sources[i].source, '\0', sources[i].source_bytes) != NULL) {
            set_error(error, REAPER_COMPOSE_INVALID_MODULE_ID, i,
                      "each module requires a safe id and non-empty NUL-free source");
            return REAPER_COMPOSE_INVALID_MODULE_ID;
        }
        atom = atom_index(sources[i].extension_atom);
        if (atom < 0) {
            set_error(error, REAPER_COMPOSE_UNSUPPORTED_ATOM, i,
                      "module extension atom must be ne, ka or cp");
            return REAPER_COMPOSE_UNSUPPORTED_ATOM;
        }
        detected_kind = reaper_source_classify(sources[i].source, sources[i].source_bytes, NULL);
        expected_kind = atom == 0 ? REAPER_SOURCE_NEURAL :
                        atom == 1 ? REAPER_SOURCE_KNOWLEDGE_ADAPTER :
                                    REAPER_SOURCE_COMPOSITION_PROFILE;
        if (detected_kind != expected_kind) {
            set_error(error, REAPER_COMPOSE_NON_NEURAL_SOURCE, i,
                      "source content classification does not match its declared extension atom");
            return REAPER_COMPOSE_NON_NEURAL_SOURCE;
        }
        atom_seen[(size_t)atom] = 1u;
        for (j = 0u; j < i; ++j) {
            if (strcmp(sources[i].module_id, sources[j].module_id) == 0) {
                if (sources[i].source_bytes == sources[j].source_bytes &&
                    memcmp(sources[i].source, sources[j].source, sources[i].source_bytes) == 0 &&
                    strcmp(sources[i].extension_atom, sources[j].extension_atom) == 0) {
                    selected[i] = 2u; /* idempotent duplicate: preserve one copy */
                    break;
                }
                set_error(error, REAPER_COMPOSE_CONFLICTING_MODULE, i,
                          "the same module id was supplied with different content or extension");
                return REAPER_COMPOSE_CONFLICTING_MODULE;
            }
        }
    }
    for (i = 0u; i < 3u; ++i) {
        if (atom_seen[i] != 0u) atoms[atom_count++] = supported_atoms[i];
    }
    status = reaper_file_extension_compose(atoms, atom_count, compound_extension,
                                           extension_capacity, error);
    if (status != REAPER_COMPOSE_OK) return status;

    for (i = 0u; i < source_count; ++i) {
        if (selected[i] == 2u) continue;
        order[emitted++] = i;
    }
    /* Stable Kahn ordering: choose the lexicographically first ready module. */
    for (i = 0u; i < emitted; ++i) {
        size_t j, chosen = REAPER_NEURAL_MODULE_MAX_COUNT;
        for (j = 0u; j < emitted; ++j) {
            const size_t candidate = order[j];
            size_t dep;
            int ready = 1;
            if (selected[candidate] == 1u) continue;
            for (dep = 0u; dep < sources[candidate].dependency_count; ++dep) {
                const char *required = sources[candidate].depends_on != NULL ? sources[candidate].depends_on[dep] : NULL;
                const int dependency_index = required != NULL ? find_module(sources, source_count, required) : -1;
                if (dependency_index < 0 || selected[(size_t)dependency_index] == 2u) {
                    set_error(error, REAPER_COMPOSE_MISSING_DEPENDENCY, candidate,
                              "module dependency is not present in the composition set");
                    output[0] = '\0';
                    return REAPER_COMPOSE_MISSING_DEPENDENCY;
                }
                if (selected[(size_t)dependency_index] != 1u) ready = 0;
            }
            if (ready && (chosen == REAPER_NEURAL_MODULE_MAX_COUNT ||
                strcmp(sources[candidate].module_id, sources[order[chosen]].module_id) < 0))
                chosen = j;
        }
        if (chosen == REAPER_NEURAL_MODULE_MAX_COUNT) {
            set_error(error, REAPER_COMPOSE_DEPENDENCY_CYCLE, i,
                      "module dependencies contain a cycle");
            output[0] = '\0';
            return REAPER_COMPOSE_DEPENDENCY_CYCLE;
        }
        selected[order[chosen]] = 1u;
        {
            const size_t swap = order[i];
            order[i] = order[chosen];
            order[chosen] = swap;
        }
    }
    if (!append_bytes(output, output_capacity, &used, header, sizeof header - 1u)) {
        set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, 0u,
                  "composition output buffer is too small");
        output[0] = '\0';
        return REAPER_COMPOSE_CAPACITY_EXCEEDED;
    }
    for (i = 0u; i < emitted; ++i) {
        const ReaperNeuralSource *module = &sources[order[i]];
        char marker[REAPER_NEURAL_MODULE_ID_MAX + 48u];
        int marker_length = snprintf(marker, sizeof marker,
                                     "# -- begin module: %s (%s) --\n", module->module_id, module->extension_atom);
        if (marker_length < 0 || (size_t)marker_length >= sizeof marker ||
            !append_bytes(output, output_capacity, &used, marker, (size_t)marker_length) ||
            !append_bytes(output, output_capacity, &used, module->source, module->source_bytes) ||
            (module->source_bytes > 0u && module->source[module->source_bytes - 1u] != '\n' &&
             !append_bytes(output, output_capacity, &used, "\n", 1u)) ||
            !append_bytes(output, output_capacity, &used, "# -- end module --\n\n", sizeof("# -- end module --\n\n") - 1u)) {
            set_error(error, REAPER_COMPOSE_CAPACITY_EXCEEDED, order[i],
                      "composition output buffer is too small");
            output[0] = '\0';
            return REAPER_COMPOSE_CAPACITY_EXCEEDED;
        }
    }
    *output_bytes = used;
    return REAPER_COMPOSE_OK;
}
