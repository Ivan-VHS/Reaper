#include "reaper/linguistic_system.h"

#include <string.h>

static const char *const aliases_00[] = {
    "tongue",
    "language",
    "lingo",
    "linguistic system",
    "language system",
};

static const char *const aliases_01[] = {
    "human language",
    "human speech",
    "verbal communication",
};

static const char *const aliases_02[] = {
    "natural language",
    "natural tongue",
};

static const char *const aliases_03[] = {
    "artificial language",
};

static const char *const aliases_04[] = {
    "constructed language",
};

static const char *const aliases_05[] = {
    "formal language",
};

static const char *const aliases_06[] = {
    "linguistics",
};

static const char *const aliases_07[] = {
    "communication medium",
    "linguistic medium",
    "speech medium",
    "means of communication",
    "mode of communication",
    "communication",
};

static const char *const aliases_08[] = {
    "speech",
    "spoken tongue",
    "spoken language",
    "speech system",
    "human speech",
    "verbal communication",
};

static const char *const aliases_09[] = {
    "written communication",
    "written language",
};

static const char *const aliases_10[] = {
    "signed language",
    "sign language",
};

static const char *const aliases_11[] = {
    "symbolic system",
};

static const char *const aliases_12[] = {
    "communication code",
    "verbal code",
};

static const char *const aliases_13[] = {
    "communication protocol",
};

static const char *const aliases_14[] = {
    "expression system",
    "means of expression",
    "linguistic expression",
};

static const char *const aliases_15[] = {
    "linguistic structure",
    "linguistic framework",
};

static const char *const aliases_16[] = {
    "speech form",
    "manner of speech",
    "parlance",
};

static const char *const aliases_17[] = {
    "language variety",
};

static const char *const aliases_18[] = {
    "dialect",
};

static const char *const aliases_19[] = {
    "vernacular",
    "vernacular speech",
};

static const char *const aliases_20[] = {
    "patois",
};

static const char *const aliases_21[] = {
    "idiom",
};

static const char *const aliases_22[] = {
    "idiom",
    "idiomatic expression",
};

static const char *const aliases_23[] = {
    "jargon",
};

static const char *const aliases_24[] = {
    "argot",
};

static const char *const aliases_25[] = {
    "discourse",
};

static const char *const aliases_26[] = {
    "expression",
};

static const char *const aliases_27[] = {
    "locution",
};

static const char *const aliases_28[] = {
    "diction",
};

static const char *const aliases_29[] = {
    "lexicon",
};

static const char *const aliases_30[] = {
    "vocabulary",
};

static const char *const aliases_31[] = {
    "terminology",
};

static const char *const aliases_32[] = {
    "native language",
    "native tongue",
    "mother tongue",
};

static const char *const aliases_33[] = {
    "foreign language",
    "foreign tongue",
};

static const ReaperLinguisticConcept CATALOG[] = {
    { "linguistic_system", "Linguistic system", "system",
      "A convention-governed system of signs and rules used to create and interpret meaning. It is the umbrella concept, not a particular speaking or writing modality.", NULL,
      aliases_00,
      sizeof aliases_00 / sizeof aliases_00[0] },
    { "human_language", "Human language", "language_kind",
      "A human system of communication expressed through spoken, written, signed or other socially shared modalities.", "linguistic_system",
      aliases_01,
      sizeof aliases_01 / sizeof aliases_01[0] },
    { "natural_language", "Natural language", "language_kind",
      "A human language that develops through ordinary social use rather than being fully specified by deliberate design.", "human_language",
      aliases_02,
      sizeof aliases_02 / sizeof aliases_02[0] },
    { "artificial_language", "Artificial language", "language_kind",
      "A language deliberately designed or specified rather than naturally evolving as a community language.", "linguistic_system",
      aliases_03,
      sizeof aliases_03 / sizeof aliases_03[0] },
    { "constructed_language", "Constructed language", "language_kind",
      "An artificial language intentionally designed with an explicit vocabulary or grammar for artistic, auxiliary, experimental or other purposes.", "artificial_language",
      aliases_04,
      sizeof aliases_04 / sizeof aliases_04[0] },
    { "formal_language", "Formal language", "language_kind",
      "A set of strings or expressions defined by explicit formation rules over an alphabet. This is distinct from a polite or formal social register.", "linguistic_system",
      aliases_05,
      sizeof aliases_05 / sizeof aliases_05[0] },
    { "linguistics", "Linguistics", "discipline",
      "The scientific study of language, its structure, use, acquisition and change. Linguistics is a discipline, not a language or speech variety.", NULL,
      aliases_06,
      sizeof aliases_06 / sizeof aliases_06[0] },
    { "communication_medium", "Communication medium", "communication_medium",
      "The channel or modality through which meaning is communicated; a medium is not itself the complete language system.", "linguistic_system",
      aliases_07,
      sizeof aliases_07 / sizeof aliases_07[0] },
    { "spoken_language", "Spoken language", "communication_medium",
      "Language realized through vocal speech. A speech event is one use of spoken language, not the whole language system.", "communication_medium",
      aliases_08,
      sizeof aliases_08 / sizeof aliases_08[0] },
    { "written_language", "Written language", "communication_medium",
      "Language represented through a writing system and written conventions.", "communication_medium",
      aliases_09,
      sizeof aliases_09 / sizeof aliases_09[0] },
    { "signed_language", "Signed language", "communication_medium",
      "A natural human language expressed through visual-manual and spatial articulation rather than voice.", "communication_medium",
      aliases_10,
      sizeof aliases_10 / sizeof aliases_10[0] },
    { "symbolic_system", "Symbolic system", "symbolic_system",
      "A structured set of symbols and conventions used to represent or communicate meaning.", "linguistic_system",
      aliases_11,
      sizeof aliases_11 / sizeof aliases_11[0] },
    { "communication_code", "Communication code", "symbolic_system",
      "A conventional mapping between signs or signals and meanings or messages.", "symbolic_system",
      aliases_12,
      sizeof aliases_12 / sizeof aliases_12[0] },
    { "communication_protocol", "Communication protocol", "communication_protocol",
      "A defined set of rules governing message structure, sequencing, interpretation or exchange between participants or systems.", "communication_code",
      aliases_13,
      sizeof aliases_13 / sizeof aliases_13[0] },
    { "expression_system", "Expression system", "expression_system",
      "The resources and conventions through which a speaker or writer forms and conveys meaning.", "linguistic_system",
      aliases_14,
      sizeof aliases_14 / sizeof aliases_14[0] },
    { "linguistic_structure", "Linguistic structure", "linguistic_structure",
      "The organized relationships among sounds or signs, words, phrases and larger constructions in a language.", "linguistic_system",
      aliases_15,
      sizeof aliases_15 / sizeof aliases_15[0] },
    { "speech_form", "Speech form", "speech_form",
      "A recognizable manner or pattern of spoken expression, including habitual phrasing and usage.", "spoken_language",
      aliases_16,
      sizeof aliases_16 / sizeof aliases_16[0] },
    { "language_variety", "Language variety", "language_variety",
      "A form of a language associated with a region, community, social group, situation or speaker.", "human_language",
      aliases_17,
      sizeof aliases_17 / sizeof aliases_17[0] },
    { "dialect", "Dialect", "language_variety",
      "A language variety with systematic differences in grammar, vocabulary or pronunciation; the term does not imply inferiority.", "language_variety",
      aliases_18,
      sizeof aliases_18 / sizeof aliases_18[0] },
    { "vernacular", "Vernacular", "language_variety",
      "The everyday language or variety used by a community, often contrasted with institutional, literary or highly formal usage.", "language_variety",
      aliases_19,
      sizeof aliases_19 / sizeof aliases_19[0] },
    { "patois", "Patois", "language_variety",
      "A community or regional speech variety, often labelled non-standard by outsiders; the label is context-sensitive and should not imply lesser linguistic complexity.", "language_variety",
      aliases_20,
      sizeof aliases_20 / sizeof aliases_20[0] },
    { "idiom_variety", "Idiom (variety sense)", "language_variety",
      "A characteristic mode or variety of expression associated with a person or community. This is one sense of the polysemous term idiom.", "language_variety",
      aliases_21,
      sizeof aliases_21 / sizeof aliases_21[0] },
    { "idiom_expression", "Idiom (fixed-expression sense)", "linguistic_expression",
      "A conventional expression whose meaning or usage is not always predictable from the meanings of its individual words. This is distinct from the variety sense of idiom.", "expression_system",
      aliases_22,
      sizeof aliases_22 / sizeof aliases_22[0] },
    { "jargon", "Jargon", "lexical_resource",
      "Specialized vocabulary used by a profession, discipline or community; it may aid precision but can hinder communication with outsiders.", "vocabulary",
      aliases_23,
      sizeof aliases_23 / sizeof aliases_23[0] },
    { "argot", "Argot", "lexical_resource",
      "Group-specific vocabulary used to signal membership or maintain in-group communication, sometimes with an intentionally opaque quality.", "vocabulary",
      aliases_24,
      sizeof aliases_24 / sizeof aliases_24[0] },
    { "discourse", "Discourse", "linguistic_expression",
      "Connected language use extending beyond an isolated word or sentence, in spoken or written contexts.", "expression_system",
      aliases_25,
      sizeof aliases_25 / sizeof aliases_25[0] },
    { "expression", "Expression", "linguistic_expression",
      "A word, phrase or larger form used to convey a meaning, attitude or intention.", "expression_system",
      aliases_26,
      sizeof aliases_26 / sizeof aliases_26[0] },
    { "locution", "Locution", "linguistic_expression",
      "A particular word, phrase or manner of expressing something.", "expression",
      aliases_27,
      sizeof aliases_27 / sizeof aliases_27[0] },
    { "diction", "Diction", "speech_form",
      "A person's or text's choice and use of words, including clarity, register and stylistic effect.", "speech_form",
      aliases_28,
      sizeof aliases_28 / sizeof aliases_28[0] },
    { "lexicon", "Lexicon", "lexical_resource",
      "The inventory of lexical items associated with a language, speaker, domain or other defined resource.", "linguistic_system",
      aliases_29,
      sizeof aliases_29 / sizeof aliases_29[0] },
    { "vocabulary", "Vocabulary", "lexical_resource",
      "The words or lexical items known, used or collected by a speaker, text, language or domain.", "lexicon",
      aliases_30,
      sizeof aliases_30 / sizeof aliases_30[0] },
    { "terminology", "Terminology", "lexical_resource",
      "The defined terms used in a particular subject area, profession, standard or technical system.", "vocabulary",
      aliases_31,
      sizeof aliases_31 / sizeof aliases_31[0] },
    { "native_language", "Native language", "language_identity",
      "A language acquired as a first or early home language. Mother tongue and native tongue are common labels, though individual histories can differ.", "human_language",
      aliases_32,
      sizeof aliases_32 / sizeof aliases_32[0] },
    { "foreign_language", "Foreign language", "language_identity",
      "A language treated as external to a speaker's primary linguistic environment or community; the label is relative to the speaker and context.", "human_language",
      aliases_33,
      sizeof aliases_33 / sizeof aliases_33[0] },
};

#define CATALOG_COUNT (sizeof CATALOG / sizeof CATALOG[0])

static int non_empty(const char *value) { return value != NULL && value[0] != '\0'; }

static unsigned char ascii_lower(unsigned char value) {
    return value >= (unsigned char)'A' && value <= (unsigned char)'Z'
        ? (unsigned char)(value + ((unsigned char)'a' - (unsigned char)'A'))
        : value;
}

static int text_equal(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    while (*left != '\0' && *right != '\0') {
        if (ascii_lower((unsigned char)*left) != ascii_lower((unsigned char)*right)) return 0;
        ++left; ++right;
    }
    return *left == '\0' && *right == '\0';
}

size_t reaper_linguistic_system_count(void) { return CATALOG_COUNT; }

const ReaperLinguisticConcept *reaper_linguistic_system_at(size_t index) {
    return index < CATALOG_COUNT ? &CATALOG[index] : NULL;
}

const ReaperLinguisticConcept *reaper_linguistic_system_find_id(const char *id) {
    if (!non_empty(id)) return NULL;
    for (size_t index = 0u; index < CATALOG_COUNT; ++index)
        if (strcmp(CATALOG[index].id, id) == 0) return &CATALOG[index];
    return NULL;
}

size_t reaper_linguistic_system_lookup(const char *label, const ReaperLinguisticConcept **matches, size_t capacity) {
    size_t found = 0u;
    if (!non_empty(label)) return 0u;
    for (size_t index = 0u; index < CATALOG_COUNT; ++index) {
        const ReaperLinguisticConcept *entry = &CATALOG[index];
        int matched = text_equal(label, entry->label);
        for (size_t alias = 0u; !matched && alias < entry->alias_count; ++alias)
            matched = text_equal(label, entry->aliases[alias]);
        if (matched) {
            if (matches != NULL && found < capacity) matches[found] = entry;
            ++found;
        }
    }
    return found;
}

int reaper_linguistic_system_validate(void) {
    for (size_t index = 0u; index < CATALOG_COUNT; ++index) {
        const ReaperLinguisticConcept *entry = &CATALOG[index];
        if (!non_empty(entry->id) || !non_empty(entry->label) ||
            !non_empty(entry->category) || !non_empty(entry->definition) ||
            entry->aliases == NULL || entry->alias_count == 0u) return 0;
        for (size_t other = index + 1u; other < CATALOG_COUNT; ++other)
            if (strcmp(entry->id, CATALOG[other].id) == 0) return 0;
        for (size_t alias = 0u; alias < entry->alias_count; ++alias) {
            if (!non_empty(entry->aliases[alias])) return 0;
            for (size_t other = alias + 1u; other < entry->alias_count; ++other)
                if (text_equal(entry->aliases[alias], entry->aliases[other])) return 0;
        }
        const ReaperLinguisticConcept *cursor = entry;
        for (size_t depth = 0u; cursor->broader_id != NULL; ++depth) {
            if (depth >= CATALOG_COUNT) return 0;
            cursor = reaper_linguistic_system_find_id(cursor->broader_id);
            if (cursor == NULL || cursor == entry) return 0;
        }
    }
    return 1;
}
