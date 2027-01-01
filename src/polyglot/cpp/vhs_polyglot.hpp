#ifndef VHS_POLYGLOT_HPP
#define VHS_POLYGLOT_HPP

#include "vhs_polyglot.h"

#include <cstdint>
#include <string>
#include <utility>

namespace vhs::polyglot {

class Module final {
public:
    Module(std::string id, std::string version, std::uint64_t capabilities = 0)
        : id_(std::move(id)), version_(std::move(version)), capabilities_(capabilities)
    {
    }

    [[nodiscard]] vhs_polyglot_module_v1 descriptor() const noexcept
    {
        return {
            VHS_POLYGLOT_ABI_VERSION,
            static_cast<std::uint32_t>(sizeof(vhs_polyglot_module_v1)),
            id_.c_str(),
            version_.c_str(),
            capabilities_
        };
    }

    [[nodiscard]] vhs_polyglot_status validate() const noexcept
    {
        const auto value = descriptor();
        return vhs_polyglot_validate_module_v1(&value);
    }

private:
    std::string id_;
    std::string version_;
    std::uint64_t capabilities_;
};

} // namespace vhs::polyglot

#endif
