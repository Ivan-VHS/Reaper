#ifndef REAPER_TEST_DABI64_ABI_H
#define REAPER_TEST_DABI64_ABI_H

/*
 * Keep the executable ABI harness on the same public contract as the
 * compiler and DAK reference implementation. The relative include is
 * intentional: tests compile this header from the repository checkout.
 */
#include "../include/reaper/dak_abi.h"

#define DAK_ABI_MAGIC REAPER_DABI64_MAGIC
#define DAK_ABI_MAJOR REAPER_DABI64_MAJOR
#define DAK_ABI_MINOR REAPER_DABI64_MINOR

#define DAK_STATUS_OK REAPER_DAK_STATUS_OK
#define DAK_STATUS_INVALID_POINTER REAPER_DAK_STATUS_INVALID_POINTER
#define DAK_STATUS_BAD_MAGIC REAPER_DAK_STATUS_BAD_MAGIC
#define DAK_STATUS_VERSION_MISMATCH REAPER_DAK_STATUS_VERSION_MISMATCH
#define DAK_STATUS_BAD_FRAME_SIZE REAPER_DAK_STATUS_BAD_FRAME_SIZE
#define DAK_STATUS_BAD_ALIGNMENT REAPER_DAK_STATUS_BAD_ALIGNMENT
#define DAK_STATUS_INVALID_FLAGS REAPER_DAK_STATUS_INVALID_FLAGS
#define DAK_STATUS_ARITHMETIC_OVERFLOW REAPER_DAK_STATUS_ARITHMETIC_OVERFLOW
#define DAK_STATUS_DIVISION_BY_ZERO REAPER_DAK_STATUS_DIVISION_BY_ZERO
#define DAK_STATUS_BAD_ARGUMENT_LAYOUT REAPER_DAK_STATUS_BAD_ARGUMENT_LAYOUT

typedef ReaperDuckValueKind DuckValueKind;
typedef ReaperDuckValue DuckValue;
typedef ReaperDuckCallFrame DuckCallFrame;
typedef ReaperDuckCallResult DuckCallResult;
typedef ReaperDuckAbiStatus DuckAbiStatus;

#define DAK_VALUE_UNIT REAPER_DAK_VALUE_UNIT
#define DAK_VALUE_I64 REAPER_DAK_VALUE_I64

#endif
