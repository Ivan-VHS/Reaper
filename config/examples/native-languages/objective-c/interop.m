#import <Foundation/Foundation.h>
#include "ivhs_native.h"
int main(int argc, const char *argv[])
{
    (void)argc; (void)argv;
    @autoreleasepool {
        int32_t result = 0;
        if (!ivhs_checked_add_i32(19, 23, &result) || result != 42) return 1;
        NSLog(@"Objective-C / C ABI interoperability: PASS");
    }
    return 0;
}
