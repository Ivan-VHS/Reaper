#include "reaper/linguistic_pragmatics.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect_match(const char *text) {
    ReaperPragmaticAnalysis analysis;
    assert(reaper_pragmatics_analyze_ru(text, &analysis) ==
           REAPER_PRAGMATICS_STATUS_OK);
    assert(analysis.abi_version == REAPER_LINGUISTIC_PRAGMATICS_ABI_VERSION);
    assert(analysis.intent ==
           REAPER_PRAGMATICS_INTENT_POLITE_NEGATIVE_EXPECTATION);
    assert(analysis.consent_signal ==
           REAPER_PRAGMATICS_CONSENT_NOT_EXPRESSED);
    assert(analysis.action_hint == REAPER_PRAGMATICS_ACTION_ASK_FOR_CONTEXT);
    assert(analysis.context_required == 1);
    assert((analysis.evidence_flags &
            REAPER_PRAGMATICS_EVIDENCE_NEGATIVE_EXPECTATION) != 0u);
}

static void expect_no_match(const char *text) {
    ReaperPragmaticAnalysis analysis;
    assert(reaper_pragmatics_analyze_ru(text, &analysis) ==
           REAPER_PRAGMATICS_STATUS_OK);
    assert(analysis.intent == REAPER_PRAGMATICS_INTENT_UNKNOWN);
    assert(analysis.consent_signal ==
           REAPER_PRAGMATICS_CONSENT_NOT_ESTABLISHED);
    assert(analysis.evidence_flags == 0u);
    assert(analysis.context_required == 0);
}

static void test_canonical_and_punctuation_variants(void) {
    expect_match("спасибо но надеюсь что нет");
    expect_match("Спасибо, но надеюсь, что нет.");
    expect_match("«СПАСИБО», НО НАДЕЮСЬ, ЧТО НЕТ!");
    expect_match("Спасибо — но, надеюсь, что нет");
    expect_match("Спасибо, но я надеюсь, что нет.");
    expect_match("Возможно, спасибо, но надеюсь, что нет, посмотрим.");
}

static void test_negative_and_boundary_cases(void) {
    expect_no_match("спасибо, надеюсь, что нет");
    expect_no_match("спасибо, но не надеюсь, что нет");
    expect_no_match("спасибо, но надеюсь, что неточно");
    expect_no_match("спасибо, но надеюсь, что да");
    expect_no_match("спасибо, но я не надеюсь, что нет");
    expect_no_match("");
}

static void test_invalid_inputs_and_limits(void) {
    ReaperPragmaticAnalysis analysis;
    const char invalid_utf8[] = { (char)0xD0, '\0' };
    static const char phrase[] = "спасибо но надеюсь что нет";
    char invalid_after_phrase[sizeof phrase + 2u];
    char too_long[REAPER_LINGUISTIC_PRAGMATICS_MAX_INPUT_BYTES + 2u];

    assert(reaper_pragmatics_analyze_ru(NULL, &analysis) ==
           REAPER_PRAGMATICS_STATUS_INVALID_ARGUMENT);
    assert(reaper_pragmatics_analyze_ru("спасибо", NULL) ==
           REAPER_PRAGMATICS_STATUS_INVALID_ARGUMENT);
    assert(reaper_pragmatics_analyze_ru(invalid_utf8, &analysis) ==
           REAPER_PRAGMATICS_STATUS_INVALID_UTF8);

    memcpy(invalid_after_phrase, phrase, sizeof phrase - 1u);
    invalid_after_phrase[sizeof phrase - 1u] = ' ';
    invalid_after_phrase[sizeof phrase] = (char)0xD0;
    invalid_after_phrase[sizeof phrase + 1u] = '\0';
    assert(reaper_pragmatics_analyze_ru(invalid_after_phrase, &analysis) ==
           REAPER_PRAGMATICS_STATUS_INVALID_UTF8);

    memset(too_long, 'a', sizeof too_long);
    too_long[sizeof too_long - 1u] = '\0';
    assert(reaper_pragmatics_analyze_ru(too_long, &analysis) ==
           REAPER_PRAGMATICS_STATUS_INPUT_TOO_LONG);
}

int main(void) {
    test_canonical_and_punctuation_variants();
    test_negative_and_boundary_cases();
    test_invalid_inputs_and_limits();
    puts("Reaper linguistic pragmatics v1 tests: PASS");
    return 0;
}
