#import <Foundation/Foundation.h>
#include "ivhs_native.h"
#include <cstdint>
#include <optional>
int main(int argc, const char *argv[])
{
    (void)argc; (void)argv;
    @autoreleasepool {
        int32_t value = 0;
        if (!ivhs_checked_add_i32(19, 23, &value)) return 1;
        const std::optional<std::int32_t> result{value};
        if (!result || *result != 42) return 2;
        NSLog(@"Objective-C++ / C ABI interoperability: PASS");
    }
    return 0;
}
