#include "reaper/diagnostics.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    static const char *const expected[] = {
        REAPER_DIAG_L001, REAPER_DIAG_P001, REAPER_DIAG_P002,
        REAPER_DIAG_P004, REAPER_DIAG_P010, REAPER_DIAG_P019
    };
    for (size_t index = 0u; index < sizeof expected / sizeof expected[0]; ++index) {
        const ReaperDiagnosticDefinition *item =
            reaper_diagnostic_lookup(expected[index]);
        assert(item != NULL);
        assert(strcmp(item->code, expected[index]) == 0);
        assert(strcmp(item->severity, "error") == 0);
        assert(item->stage[0] != '\0');
        assert(item->message[0] != '\0');
        assert(item->hint[0] != '\0');
    }
    assert(reaper_diagnostic_lookup("RPR-P999") == NULL);
    return 0;
}
