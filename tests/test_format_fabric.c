#include "reaper/format_fabric.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

typedef struct {
    const uint8_t *input;
    size_t input_length;
    size_t input_position;
    uint8_t output[32];
    size_t output_length;
} MalbolgeFixture;

static int fixture_read(void *context, uint8_t *value) {
    MalbolgeFixture *fixture = (MalbolgeFixture *)context;
    if (fixture->input_position >= fixture->input_length) return 1;
    *value = fixture->input[fixture->input_position++];
    return 0;
}

static int fixture_write(void *context, uint8_t value) {
    MalbolgeFixture *fixture = (MalbolgeFixture *)context;
    if (fixture->output_length >= sizeof fixture->output) return -1;
    fixture->output[fixture->output_length++] = value;
    return 0;
}

static void test_json(void) {
    static const uint8_t valid[] = "{\"items\":[1,true,null,\"ok\"],\"unicode\":\"\\uD83D\\uDE00\"}";
    static const uint8_t invalid[] = "{\"items\":[1,]}";
    static const uint8_t invalid_surrogate[] = "\"\\uD800x\"";
    ReaperFormatBudget budget = {4096U, 256U, 24U, 4096U};
    ReaperFormatReport report;
    ReaperFormatError error;
    assert(reaper_json_validate_v1(valid, sizeof valid - 1U, &budget,
                                   &report, &error) == REAPER_FORMAT_OK);
    assert(report.source_bytes == sizeof valid - 1U);
    assert(report.token_count >= 8U);
    assert(report.maximum_depth == 2U);
    assert(reaper_json_validate_v1(invalid, sizeof invalid - 1U, &budget,
                                   &report, &error) == REAPER_FORMAT_SYNTAX_ERROR);
    assert(reaper_json_validate_v1(invalid_surrogate, sizeof invalid_surrogate - 1U,
                                   &budget, &report, &error) == REAPER_FORMAT_SYNTAX_ERROR);
    budget.max_source_bytes = 2U;
    assert(reaper_json_validate_v1(valid, sizeof valid - 1U, &budget,
                                   &report, &error) == REAPER_FORMAT_LIMIT_EXCEEDED);
    assert(reaper_json_validate_v1(valid, sizeof valid - 1U, &budget,
                                   &report, NULL) == REAPER_FORMAT_LIMIT_EXCEEDED);
}

static void test_html(void) {
    static const uint8_t source[] =
        "<p>Hello <strong>world</strong><a href=\"https://example.com\">go & now</a></p>";
    static const char expected[] =
        "<p>Hello <strong>world</strong><a href=\"https://example.com\">go &amp; now</a></p>";
    static const uint8_t unsafe[] = "<a href=\"javascript:alert(1)\">x</a>";
    static const uint8_t event[] = "<p onclick=\"run()\">x</p>";
    ReaperFormatBudget budget = {4096U, 128U, 24U, 4096U};
    ReaperFormatReport report;
    ReaperFormatError error;
    size_t required = 0U;
    char output[256];
    char small[8] = "retain";
    assert(reaper_html_sanitize_fragment_v1(source, sizeof source - 1U,
        NULL, 0U, &required, &budget, &report, &error) == REAPER_FORMAT_OK);
    assert(required == sizeof expected);
    assert(reaper_html_sanitize_fragment_v1(source, sizeof source - 1U,
        output, sizeof output, &required, &budget, &report, &error) == REAPER_FORMAT_OK);
    assert(strcmp(output, expected) == 0);
    assert(report.output_bytes == sizeof expected - 1U);
    assert(reaper_html_sanitize_fragment_v1(source, sizeof source - 1U,
        small, sizeof small, &required, &budget, &report, &error) ==
        REAPER_FORMAT_BUFFER_TOO_SMALL);
    assert(strcmp(small, "retain") == 0);
    assert(reaper_html_sanitize_fragment_v1(unsafe, sizeof unsafe - 1U,
        output, sizeof output, &required, &budget, &report, &error) ==
        REAPER_FORMAT_UNSUPPORTED);
    assert(reaper_html_sanitize_fragment_v1(event, sizeof event - 1U,
        output, sizeof output, &required, &budget, &report, &error) ==
        REAPER_FORMAT_UNSUPPORTED);
}

static void test_sql(void) {
    static const uint8_t query[] =
        "SELECT id, name FROM users WHERE id = ? ORDER BY name DESC LIMIT 25;";
    static const uint8_t update[] = "UPDATE users SET name = 'x'";
    static const uint8_t injection[] = "SELECT id FROM users; DELETE FROM users";
    static const uint8_t literal[] = "SELECT id FROM users WHERE id = 7";
    static const uint8_t invalid_operator[] = "SELECT id FROM users WHERE id == ?";
    ReaperSqlSelectPlan plan;
    ReaperFormatError error;
    assert(reaper_sql_plan_select_v1(query, sizeof query - 1U, 4096U,
                                     &plan, &error) == REAPER_FORMAT_OK);
    assert(plan.abi_version == REAPER_FORMAT_FABRIC_ABI_VERSION);
    assert(plan.projection_count == 2U);
    assert(strcmp(plan.projections[0], "id") == 0);
    assert(strcmp(plan.projections[1], "name") == 0);
    assert(strcmp(plan.table, "users") == 0);
    assert(plan.has_where == 1U && plan.parameter_count == 1U);
    assert(strcmp(plan.where_operator, "=") == 0);
    assert(plan.has_order == 1U && plan.order_descending == 1U);
    assert(plan.has_limit == 1U && plan.row_limit == 25U);
    assert(reaper_sql_plan_select_v1(update, sizeof update - 1U, 4096U,
                                     &plan, &error) == REAPER_FORMAT_UNSUPPORTED);
    assert(reaper_sql_plan_select_v1(injection, sizeof injection - 1U, 4096U,
                                     &plan, &error) == REAPER_FORMAT_UNSUPPORTED);
    assert(reaper_sql_plan_select_v1(literal, sizeof literal - 1U, 4096U,
                                     &plan, &error) == REAPER_FORMAT_UNSUPPORTED);
    assert(reaper_sql_plan_select_v1(invalid_operator, sizeof invalid_operator - 1U,
                                     4096U, &plan, &error) == REAPER_FORMAT_UNSUPPORTED);
}

static void test_malbolge(void) {
    static const uint8_t program[] = "'&%$#\"!76543210/43,P0).'&%I6";
    static const uint8_t invalid[] = "vC\n";
    ReaperMalbolgeVm storage;
    ReaperMalbolgeBudget budget = {10000U, 16U};
    ReaperMalbolgeIo io;
    MalbolgeFixture fixture = {NULL, 0U, 0U, {0U}, 0U};
    ReaperFormatError error;
    size_t output_bytes = 0U;
    assert(reaper_malbolge_load_v1(&storage, program, sizeof program - 1U,
                                   REAPER_MALBOLGE_MEMORY_WORDS, &error) ==
           REAPER_FORMAT_OK);
    io.read_byte = fixture_read;
    io.write_byte = fixture_write;
    io.context = &fixture;
    budget.max_steps = 1U;
    assert(reaper_malbolge_run_v1(&storage, &io, &budget, &output_bytes, &error) ==
           REAPER_FORMAT_STEP_LIMIT);
    assert(output_bytes == 0U);
    assert(reaper_malbolge_load_v1(&storage, program, sizeof program - 1U,
                                   REAPER_MALBOLGE_MEMORY_WORDS, &error) ==
           REAPER_FORMAT_OK);
    budget.max_steps = 10000U;
    assert(reaper_malbolge_run_v1(&storage, &io, &budget, &output_bytes, &error) ==
           REAPER_FORMAT_OK);
    assert(storage.halted == 1U);
    assert(output_bytes == 2U && fixture.output_length == 2U);
    assert(fixture.output[0] == (uint8_t)'4' && fixture.output[1] == (uint8_t)'2');
    assert(reaper_malbolge_load_v1(&storage, invalid, sizeof invalid - 1U,
                                   REAPER_MALBOLGE_MEMORY_WORDS, &error) ==
           REAPER_FORMAT_SYNTAX_ERROR);
}

int main(void) {
    test_json();
    test_html();
    test_sql();
    test_malbolge();
    return 0;
}
