#include "vhs_polyglot.hpp"

#include <type_traits>

static_assert(std::is_standard_layout_v<vhs_polyglot_module_v1>);
static_assert(std::is_trivially_copyable_v<vhs_polyglot_module_v1>);

int main()
{
    const vhs::polyglot::Module valid{"vhs.polyglot.cpp-smoke", "1.0.0"};
    if (valid.validate() != VHS_POLYGLOT_OK) {
        return 1;
    }

    const vhs::polyglot::Module invalid{"", "1.0.0"};
    return invalid.validate() == VHS_POLYGLOT_E_EMPTY_MODULE_ID ? 0 : 2;
}
