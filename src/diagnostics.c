#include "reaper/diagnostics.h"

#include <stddef.h>
#include <string.h>

static const ReaperDiagnosticDefinition definitions[] = {
    {REAPER_DIAG_L001, "error", "lexer",
     "unexpected character",
     "remove the character or use a valid Reaper identifier/operator"},
    {REAPER_DIAG_P001, "error", "parser",
     "expected right-hand operand after '-+'",
     "provide an expression on this line or synchronize at a statement boundary"},
    {REAPER_DIAG_P002, "error", "parser",
     "expected ')' to close call argument list",
     "insert ')' before EOF"},
    {REAPER_DIAG_P004, "error", "parser",
     "expected expression before ','",
     "remove trailing ',' or supply an argument"},
    {REAPER_DIAG_P010, "error", "parser",
     "expected ':' separating contract branches",
     "write 'condition ?: success : fallback'"},
    {REAPER_DIAG_P019, "error", "parser",
     "unexpected ')' in block expression",
     "drop unmatched ')' or synchronize at ';'"}
};

const ReaperDiagnosticDefinition *reaper_diagnostic_lookup(const char *code)
{
    if (code == NULL || code[0] == '\0') return NULL;
    for (size_t index = 0u;
         index < sizeof definitions / sizeof definitions[0];
         ++index) {
        if (strcmp(definitions[index].code, code) == 0) {
            return &definitions[index];
        }
    }
    return NULL;
}
