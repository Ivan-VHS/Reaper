#include "reaper/godra.h"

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
    GodRaError error = {0};
    REQUIRE(godra_check(source, &error) == 1);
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
    GodRaError error = {0};
    REQUIRE(godra_check(source, &error) == 1);
    return 1;
}

static int test_rejects_empty_source(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("", &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E023") == 0);
    return 1;
}

static int test_rejects_missing_expression(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("¤ N : End(M) :=\n", &error) == 0);
    REQUIRE(error.code[0] != '\0');
    REQUIRE(error.line == 1u);
    return 1;
}

static int test_rejects_unclosed_group(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("⊢ (1 + 2\n", &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E011") == 0);
    return 1;
}

static int test_rejects_duplicate_binding(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("¤ N := 1\n¤ N := 2\n", &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E012") == 0);
    REQUIRE(error.line == 2u);
    return 1;
}

static int test_rejects_repeat_overflow(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("⟲ 1000001 { ¤x := 1 }\n", &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E020") == 0);
    return 1;
}

static int test_rejects_malformed_utf8(void)
{
    static const unsigned char invalid[] = {0xC0u, 0xAFu, 0u};
    GodRaError error = {0};
    REQUIRE(godra_check((const char *)invalid, &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E003") == 0);
    return 1;
}

static int test_rejects_missing_lambda_arrow(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("¤N := op⟦X A · X⟧\n", &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E009") == 0);
    return 1;
}

static int test_reports_line_and_column(void)
{
    GodRaError error = {0};
    REQUIRE(godra_check("§ sample\n⊢\n", &error) == 0);
    REQUIRE(error.line == 2u);
    REQUIRE(error.column == 2u);
    return 1;
}

static int test_gdx_round_trip(void)
{
    static const char source[] =
        "section bridge.test\n"
        "$value := 7 * 6\n"
        "check value == 42\n";
    unsigned char exchange[1024];
    char decoded[1024];
    size_t written = 0u;
    size_t decoded_length = 0u;
    GodRaError error = {0};

    REQUIRE(godra_exchange_size(strlen(source)) ==
            GODRA_EXCHANGE_HEADER_BYTES + strlen(source));
    REQUIRE(godra_exchange_encode(source, exchange, sizeof exchange, &written, &error) == 1);
    REQUIRE(written == GODRA_EXCHANGE_HEADER_BYTES + strlen(source));
    REQUIRE(godra_exchange_validate(exchange, written, &error) == 1);
    REQUIRE(godra_exchange_decode(exchange, written, decoded, sizeof decoded,
                                  &decoded_length, &error) == 1);
    REQUIRE(decoded_length == strlen(source));
    REQUIRE(strcmp(decoded, source) == 0);
    return 1;
}

static int test_gdx_detects_corruption(void)
{
    static const char source[] = "section crc.test\n$answer := 42\n";
    unsigned char exchange[256];
    size_t written = 0u;
    GodRaError error = {0};

    REQUIRE(godra_exchange_encode(source, exchange, sizeof exchange, &written, &error) == 1);
    exchange[GODRA_EXCHANGE_HEADER_BYTES] ^= 1u;
    REQUIRE(godra_exchange_validate(exchange, written, &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E029") == 0);
    return 1;
}

static int test_gdx_rejects_wrong_magic(void)
{
    static const unsigned char invalid[GODRA_EXCHANGE_HEADER_BYTES] = {0};
    GodRaError error = {0};
    REQUIRE(godra_exchange_validate(invalid, sizeof invalid, &error) == 0);
    REQUIRE(strcmp(error.code, "GDR-E026") == 0);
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
        !test_reports_line_and_column() ||
        !test_gdx_round_trip() ||
        !test_gdx_detects_corruption() ||
        !test_gdx_rejects_wrong_magic()) {
        return 1;
    }

    puts("GodRa C tests passed");
    return 0;
}
