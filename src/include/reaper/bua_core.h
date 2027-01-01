#ifndef REAPER_BUA_CORE_H
#define REAPER_BUA_CORE_H

/*
 * BUA is the supported umbrella include for Reaper's language/runtime core.
 *
 * Domain-specific products (audio, music, graphics, robotics and processor
 * experiments) stay in their own headers. The two historical framework
 * registries are intentionally not included here because they describe
 * separate legacy catalogues with overlapping ABI names.
 */

#include "reaper/bua.h"

#include "reaper/ast.h"
#include "reaper/backend.h"
#include "reaper/codegen.h"
#include "reaper/codegen_dak_lir.h"
#include "reaper/compiler_ir.h"

#include "reaper/dabi64.h"
#include "reaper/dabi64_desktop.h"
#include "reaper/dabi64_process.h"
#include "reaper/dabi64_program.h"
#include "reaper/dak_abi.h"
#include "reaper/elf64.h"
#include "reaper/elf64_link.h"
#include "reaper/elf64_linker.h"
#include "reaper/elf64_loader.h"
#include "reaper/ffi.h"
#include "reaper/freestanding.h"

#include "reaper/capability_suite.h"
#include "reaper/division.h"
#include "reaper/evolution.h"
#include "reaper/evolution_apply.h"
#include "reaper/execution_trace.h"
#include "reaper/hardware.h"
#include "reaper/lineage.h"
#include "reaper/locale_tag.h"
#include "reaper/resource_runtime.h"
#include "reaper/snapshot_audit.h"
#include "reaper/system.h"
#include "reaper/system_bridge.h"
#include "reaper/system_features.h"
#include "reaper/system_runtime.h"

#include "reaper/hir.h"
#include "reaper/import.h"
#include "reaper/intrinsics.h"
#include "reaper/ir.h"
#include "reaper/lexer.h"
#include "reaper/lir.h"
#include "reaper/lower.h"
#include "reaper/mir.h"
#include "reaper/operators.h"
#include "reaper/optimizer.h"
#include "reaper/parser.h"
#include "reaper/strict_types_v1.h"
#include "reaper/token_catalog.h"
#include "reaper/typed_expression.h"
#include "reaper/typed_ir.h"
#include "reaper/typed_registry.h"

#endif
