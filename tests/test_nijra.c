#include "reaper/nijra.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_symbolic_surface(void)
{
    static const char source[] =
        "§ nijenhuis.geometry\n"
        "¤ M : SmoothManifold := manifold(4)\n"
        "¤ N : End(T(M)) := op⟦X ↦ A · X⟧\n"
        "⊢ torsion(N) ≡ 0\n"
        "¤ P(λ) := N − λ · I\n"
        "¤ Ldot := comm(P(λ), L)\n"
        "⊢ compatible(P, π)\n";
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(nijra_check(source, &error));
}

static void test_ascii_surface(void)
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
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(nijra_check(source, &error));
}

static void test_rejects_empty_source(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("", &error));
    assert(strcmp(error.code, "NJR-E023") == 0);
}

static void test_rejects_missing_expression(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("¤ N : End(M) :=\n", &error));
    assert(error.code[0] != '\0');
    assert(error.line == 1u);
}

static void test_rejects_unclosed_group(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("⊢ (1 + 2\n", &error));
    assert(strcmp(error.code, "NJR-E011") == 0);
}

static void test_rejects_duplicate_binding(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("¤ N := 1\n¤ N := 2\n", &error));
    assert(strcmp(error.code, "NJR-E012") == 0);
    assert(error.line == 2u);
}

static void test_rejects_repeat_overflow(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("⟲ 1000001 { ¤x := 1 }\n", &error));
    assert(strcmp(error.code, "NJR-E020") == 0);
}

static void test_rejects_malformed_utf8(void)
{
    static const char invalid[] = { (char)0xC0, (char)0xAF, '\0' };
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check(invalid, &error));
    assert(strcmp(error.code, "NJR-E003") == 0);
}

static void test_rejects_missing_lambda_arrow(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("¤N := op⟦X A · X⟧\n", &error));
    assert(strcmp(error.code, "NJR-E009") == 0);
}

static void test_reports_line_and_column(void)
{
    NijraError error = {{0}, {0}, 0u, 0u};
    assert(!nijra_check("§ sample\n⊢\n", &error));
    assert(error.line == 2u);
    assert(error.column == 2u);
}

int main(void)
{
    test_symbolic_surface();
    test_ascii_surface();
    test_rejects_empty_source();
    test_rejects_missing_expression();
    test_rejects_unclosed_group();
    test_rejects_duplicate_binding();
    test_rejects_repeat_overflow();
    test_rejects_malformed_utf8();
    test_rejects_missing_lambda_arrow();
    test_reports_line_and_column();
    puts("Nijra C tests passed");
    return 0;
}
