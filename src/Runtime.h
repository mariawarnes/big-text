#pragma once
#include <array>
#include <cstdint>

namespace readable {
inline bool SupportedRuntime(std::array<std::uint16_t, 4> v)
{
    // Keep unknown future layouts out; 1.7 needs the updated library and v5 IDs.
    return (v >= std::array<std::uint16_t, 4>{1,5,97,0} && v < std::array<std::uint16_t, 4>{1,7,0,0}) ||
           v == std::array<std::uint16_t, 4>{1,7,99,0} || v == std::array<std::uint16_t, 4>{1,7,104,0};
}
}
