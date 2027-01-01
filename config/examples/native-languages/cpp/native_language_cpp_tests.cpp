#include "ivhs_native.h"
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
namespace {
[[nodiscard]] std::optional<std::int32_t> checked_add_i32(std::int32_t lhs, std::int32_t rhs) noexcept
{
    std::int32_t result{};
    if (!ivhs_checked_add_i32(lhs, rhs, &result)) return std::nullopt;
    return result;
}
}
int main()
{
    const auto positive = checked_add_i32(19, 23);
    const auto negative = checked_add_i32(-8, 3);
    const auto overflow = checked_add_i32(std::numeric_limits<std::int32_t>::max(), 1);
    if (!positive || *positive != 42) return 1;
    if (!negative || *negative != -5) return 2;
    if (overflow) return 3;
    std::cout << "C++20 / C ABI interoperability: PASS\n";
    return 0;
}
