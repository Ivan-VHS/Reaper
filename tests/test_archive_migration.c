#include "reaper/source_audit.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    const char *canonical_source =
        "craft double(value) {\n"
        "    yield value * 2\n"
        "}\n"
        "make result := 5 :: double\n"
        "emit result\n";
    ReaperSourceAudit audit = {0};
    ReaperLexError error = {{0}, 0u, 0u};

    assert(reaper_source_audit_rpr(canonical_source, &audit, &error));
    assert(audit.token_count > 10u);
    assert(audit.identifier_count == 6u);
    assert(audit.flow_operator_count == 1u);
    assert(audit.catalogue_operator_count == 0u);

    assert(!reaper_source_audit_rpr("make result := 5 |> double\n", &audit, &error));
    assert(audit.token_count == 0u);
    assert(strstr(error.message, "use '::'") != NULL);

    assert(!reaper_source_audit_rpr(NULL, &audit, &error));
    assert(strstr(error.message, "must not be null") != NULL);

    assert(!reaper_source_audit_rpr(canonical_source, NULL, &error));
    assert(strstr(error.message, "output must not be null") != NULL);

    puts("archive migration source audit: passed");
    return 0;
}
