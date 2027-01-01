#include "reaper/markdown.h"

/* Stable shared-library composition point for Reaper's checked C ABI loader. */
int reaper_markdown_ffi_link_anchor_v1(void) {
    return (int)reaper_markdown_abi_version_v1();
}
