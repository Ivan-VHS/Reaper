#ifndef REAPER_NATIVE_BRIDGE_H
#define REAPER_NATIVE_BRIDGE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
int reaper_native_symbol_is_valid(const char *symbol, size_t capacity);
ptrdiff_t reaper_native_find_byte(const unsigned char *bytes, size_t length, unsigned char value);
#ifdef __cplusplus
}
#endif
#endif
