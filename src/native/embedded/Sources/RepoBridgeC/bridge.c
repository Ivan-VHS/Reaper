#include "RepoBridge.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#if defined(REAPER_USE_X86_64_ASM) && defined(__x86_64__)
extern ptrdiff_t reaper_native_find_byte_x86_64(const unsigned char *, size_t, int);
#endif

ptrdiff_t reaper_native_find_byte(const unsigned char *bytes, size_t length, unsigned char value)
{
#if !defined(REAPER_USE_X86_64_ASM) || !defined(__x86_64__)
    size_t index;
#endif
    if (bytes == NULL || length == 0 || length > (size_t)PTRDIFF_MAX) return -1;
#if defined(REAPER_USE_X86_64_ASM) && defined(__x86_64__)
    return reaper_native_find_byte_x86_64(bytes, length, (int)value);
#else
    for (index = 0; index < length; ++index) {
        if (bytes[index] == value) return (ptrdiff_t)index;
    }
    return -1;
#endif
}

int reaper_native_symbol_is_valid(const char *symbol, size_t capacity)
{
    ptrdiff_t end;
    size_t index;
    if (symbol == NULL || capacity < 2 || capacity > 130) return 0;
    end = reaper_native_find_byte((const unsigned char *)symbol, capacity, 0);
    if (end < 1 || end > 128) return 0;
    if (!((symbol[0] >= 'A' && symbol[0] <= 'Z') || (symbol[0] >= 'a' && symbol[0] <= 'z') || symbol[0] == '_')) return 0;
    for (index = 1; index < (size_t)end; ++index) {
        unsigned char ch = (unsigned char)symbol[index];
        if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == ':')) return 0;
    }
    return 1;
}

#ifdef REPO_BRIDGE_TEST_MAIN
#include <assert.h>
int main(void)
{
    assert(reaper_native_symbol_is_valid("compile_unit::lower", 20));
    assert(reaper_native_symbol_is_valid("_entry", 7));
    assert(!reaper_native_symbol_is_valid("9entry", 7));
    assert(!reaper_native_symbol_is_valid("bad symbol", 11));
    assert(!reaper_native_symbol_is_valid("unterminated", 3));
    return 0;
}
#endif
