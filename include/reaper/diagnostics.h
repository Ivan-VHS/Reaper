#ifndef REAPER_DIAGNOSTICS_H
#define REAPER_DIAGNOSTICS_H

/* Stable frontend diagnostic identifiers shared by native, CLI and editor layers. */
#define REAPER_DIAG_L001 "RPR-L001"
#define REAPER_DIAG_P001 "RPR-P001"
#define REAPER_DIAG_P002 "RPR-P002"
#define REAPER_DIAG_P004 "RPR-P004"
#define REAPER_DIAG_P010 "RPR-P010"
#define REAPER_DIAG_P019 "RPR-P019"

typedef struct ReaperDiagnosticDefinition {
    const char *code;
    const char *severity;
    const char *stage;
    const char *message;
    const char *hint;
} ReaperDiagnosticDefinition;

/* Returns NULL for an unknown code. Definitions have static lifetime. */
const ReaperDiagnosticDefinition *reaper_diagnostic_lookup(const char *code);

#endif
