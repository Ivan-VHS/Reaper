#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ivhs_framework_scale3.h"

#include <assert.h>
#include <string.h>

static const char *const foundation_caps[] = {"runtime.registry.v1"};
static const char *const planner_deps[] = {"runtime.foundation"};
static const char *const planner_caps[] = {"graph.plan.v1", "graph.validate.v1"};
static const char *const evidence_deps[] = {"runtime.planner"};
static const char *const evidence_caps[] = {"evidence.trace.v1"};

int main(void)
{
    const IvhsFw3Descriptor valid[] = {
        {"runtime.foundation", "1.0.0", "runtime",
         NULL, 0u, foundation_caps, 1u},
        {"runtime.planner", "1.2.0", "composition",
         planner_deps, 1u, planner_caps, 2u},
        {"runtime.evidence", "1.0.1", "evidence",
         evidence_deps, 1u, evidence_caps, 1u}
    };
    const IvhsFw3Descriptor cycle[] = {
        {"runtime.alpha", "1.0.0", "runtime",
         (const char *const[]){"runtime.beta"}, 1u, NULL, 0u},
        {"runtime.beta", "1.0.0", "runtime",
         (const char *const[]){"runtime.alpha"}, 1u, NULL, 0u}
    };
    size_t order[3] = {99u, 99u, 99u};
    size_t written = 0u;
    IvhsFw3Health health = {0u, 0u, 0u, 0u, 0u, 0u};

    assert(ivhs_fw3_validate(valid, 3u) == IVHS_FW3_OK);
    assert(ivhs_fw3_resolve(valid, 3u, order, 3u, &written) == IVHS_FW3_OK);
    assert(written == 3u);
    assert(order[0] == 0u && order[1] == 1u && order[2] == 2u);
    assert(ivhs_fw3_supports(&valid[1], "graph.plan.v1") == 1);
    assert(ivhs_fw3_supports(&valid[1], "graph.unknown.v1") == 0);
    assert(ivhs_fw3_resolve(valid, 3u, order, 2u, &written) ==
           IVHS_FW3_BUFFER_TOO_SMALL);
    assert(written == 0u);
    assert(ivhs_fw3_validate(cycle, 2u) == IVHS_FW3_OK);
    assert(ivhs_fw3_resolve(cycle, 2u, order, 3u, &written) ==
           IVHS_FW3_DEPENDENCY_CYCLE);

    ivhs_fw3_health_record(&health, 1, 12u, 0u);
    assert(ivhs_fw3_health_ready(&health) == 1);
    ivhs_fw3_health_record(&health, 0, 25u, 4102u);
    assert(ivhs_fw3_health_ready(&health) == 0);
    assert(health.invocations == 2u && health.failures == 1u);
    assert(health.last_diagnostic == 4102u);
    assert(health.max_duration_ms == 25u);
    assert(strcmp(ivhs_fw3_result_name(IVHS_FW3_DEPENDENCY_CYCLE),
                  "dependency_cycle") == 0);
    return 0;
}
