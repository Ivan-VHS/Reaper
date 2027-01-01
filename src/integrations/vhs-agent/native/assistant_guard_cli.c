#include "assistant_guard.h"

#include <stdio.h>

int main(void) {
    char input[ASSISTANT_GUARD_MAX_INPUT + 1u];
    char output[(ASSISTANT_GUARD_MAX_INPUT * 2u) + 1u];
    const size_t count = fread(input, 1u, sizeof(input), stdin);
    size_t output_size = 0u;
    int result;

    if (ferror(stdin) != 0 || count > ASSISTANT_GUARD_MAX_INPUT) {
        fputs("assistant_guard: input is unreadable or exceeds the limit\n", stderr);
        return 2;
    }

    result = assistant_guard_sanitize(input, count, output, sizeof(output),
                                      &output_size);
    if (result != 0) {
        fputs("assistant_guard: sanitization failed\n", stderr);
        return 3;
    }

    if (fwrite(output, 1u, output_size, stdout) != output_size) {
        fputs("assistant_guard: output write failed\n", stderr);
        return 4;
    }
    return 0;
}
