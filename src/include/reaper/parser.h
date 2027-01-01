#ifndef REAPER_PARSER_H
#define REAPER_PARSER_H

/*
 * Compatibility include for the unified AST/parser API.
 * New code should include reaper/ast.h directly.
 */
#include "reaper/ast.h"

/* Legacy kind names retained for source compatibility. */
#define REAPER_AST_NUMBER REAPER_AST_INTEGER
#define REAPER_AST_NOTHING REAPER_AST_NULL

#endif
