#ifndef REAPER_LINGUISTIC_PRAGMATICS_H
#define REAPER_LINGUISTIC_PRAGMATICS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_LINGUISTIC_PRAGMATICS_ABI_VERSION 1u
#define REAPER_LINGUISTIC_PRAGMATICS_MAX_INPUT_BYTES 4096u

typedef enum {
    REAPER_PRAGMATICS_STATUS_OK = 0,
    REAPER_PRAGMATICS_STATUS_INVALID_ARGUMENT = 1,
    REAPER_PRAGMATICS_STATUS_INVALID_UTF8 = 2,
    REAPER_PRAGMATICS_STATUS_INPUT_TOO_LONG = 3
} ReaperPragmaticsStatus;

typedef enum {
    REAPER_PRAGMATICS_INTENT_UNKNOWN = 0,
    REAPER_PRAGMATICS_INTENT_POLITE_NEGATIVE_EXPECTATION = 1
} ReaperPragmaticIntent;

typedef enum {
    REAPER_PRAGMATICS_CONSENT_NOT_ESTABLISHED = 0,
    REAPER_PRAGMATICS_CONSENT_NOT_EXPRESSED = 1
} ReaperPragmaticConsentSignal;

typedef enum {
    REAPER_PRAGMATICS_ACTION_NONE = 0,
    REAPER_PRAGMATICS_ACTION_ASK_FOR_CONTEXT = 1
} ReaperPragmaticActionHint;

enum {
    REAPER_PRAGMATICS_EVIDENCE_THANKS = 1u << 0,
    REAPER_PRAGMATICS_EVIDENCE_CONTRAST = 1u << 1,
    REAPER_PRAGMATICS_EVIDENCE_HOPE = 1u << 2,
    REAPER_PRAGMATICS_EVIDENCE_CLAUSAL_NEGATION = 1u << 3,
    REAPER_PRAGMATICS_EVIDENCE_NEGATIVE_EXPECTATION = 1u << 4
};

typedef struct {
    uint32_t abi_version;
    ReaperPragmaticIntent intent;
    ReaperPragmaticConsentSignal consent_signal;
    ReaperPragmaticActionHint action_hint;
    uint32_t evidence_flags;
    int context_required;
} ReaperPragmaticAnalysis;

/*
 * Recognizes the bounded Russian lexical pattern:
 * "спасибо, но (я) надеюсь, что нет".
 *
 * This is a deterministic pattern recognizer, not a general NLP model. It
 * reports observable speech-act evidence and deliberately leaves the omitted
 * proposition unresolved. It never reports consent, refusal, emotion or motive
 * as established facts.
 *
 * Input is UTF-8. ASCII and Russian Cyrillic uppercase letters are folded;
 * common whitespace and punctuation are treated as token boundaries.
 * The function performs no allocation and reads at most MAX_INPUT_BYTES.
 */
ReaperPragmaticsStatus reaper_pragmatics_analyze_ru(
    const char *utf8_text,
    ReaperPragmaticAnalysis *analysis
);

#ifdef __cplusplus
}
#endif

#endif
