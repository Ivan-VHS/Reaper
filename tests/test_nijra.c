#include "reaper/nijra.h"

#include <stdio.h>
#include <string.h>

#define REQUIRE(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "%s:%d: check failed: %s\n", \
                    __FILE__, __LINE__, #condition); \
            return 0; \
        } \
    } while (0)

static int test_symbolic_surface(void)
{
    static const char source[] =
        "§ nijenhuis.geometry\n"
        "¤ M : SmoothManifold := manifold(4)\n"
        "¤ N : End(T(M)) := op⟦X ↦ A · X⟧\n"
        "⊢ torsion(N) ≡ 0\n"
        "¤ P(λ) := N − λ · I\n"
        "¤ Ldot := comm(P(λ), L)\n"
        "⊢ compatible(P, π)\n";
    NijraError error = {0};
    REQUIRE(nijra_check(source, &error) == 1);
    return 1;
}

static int test_ascii_surface(void)
{
    static const char source[] =
        "section nijenhuis.geometry\n"
        "$M : SmoothManifold := manifold(4)\n"
        "$N : End(T(M)) := op{ X -> A * X }\n"
        "check torsion(N) == 0\n"
        "$P(lambda) := N - lambda * I\n"
        "$Ldot := comm(P(lambda), L)\n"
        "check compatible(P, pi)\n"
        "repeat 2 { $step := update(step + 1) }\n";
    NijraError error = {0};
    REQUIRE(nijra_check(source, &error) == 1);
    return 1;
}

static int test_rejects_empty_source(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("", &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E023") == 0);
    return 1;
}

static int test_rejects_missing_expression(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("¤ N : End(M) :=\n", &error) == 0);
    REQUIRE(error.code[0] != '\0');
    REQUIRE(error.line == 1u);
    return 1;
}

static int test_rejects_unclosed_group(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("⊢ (1 + 2\n", &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E011") == 0);
    return 1;
}

static int test_rejects_duplicate_binding(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("¤ N := 1\n¤ N := 2\n", &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E012") == 0);
    REQUIRE(error.line == 2u);
    return 1;
}

static int test_rejects_repeat_overflow(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("⟲ 1000001 { ¤x := 1 }\n", &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E020") == 0);
    return 1;
}

static int test_rejects_malformed_utf8(void)
{
    static const unsigned char invalid[] = {0xC0u, 0xAFu, 0u};
    NijraError error = {0};
    REQUIRE(nijra_check((const char *)invalid, &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E003") == 0);
    return 1;
}

static int test_rejects_missing_lambda_arrow(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("¤N := op⟦X A · X⟧\n", &error) == 0);
    REQUIRE(strcmp(error.code, "NJR-E009") == 0);
    return 1;
}

static int test_reports_line_and_column(void)
{
    NijraError error = {0};
    REQUIRE(nijra_check("§ sample\n⊢\n", &error) == 0);
    REQUIRE(error.line == 2u);
    REQUIRE(error.column == 2u);
    return 1;
}

int main(void)
{
    if (!test_symbolic_surface() ||
        !test_ascii_surface() ||
        !test_rejects_empty_source() ||
        !test_rejects_missing_expression() ||
        !test_rejects_unclosed_group() ||
        !test_rejects_duplicate_binding() ||
        !test_rejects_repeat_overflow() ||
        !test_rejects_malformed_utf8() ||
        !test_rejects_missing_lambda_arrow() ||
        !test_reports_line_and_column()) {
        return 1;
    }

    puts("Nijra C tests passed");
    return 0;
}
