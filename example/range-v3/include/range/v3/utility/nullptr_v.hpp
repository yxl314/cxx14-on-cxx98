#ifndef RANGES_V3_UTILITY_NULLPTR_V_HPP
#define RANGES_V3_UTILITY_NULLPTR_V_HPP

#include <range/v3/detail/config.hpp>
RANGES_DEPRECATED_HEADER(
    "This header is deprecated and will be removed from a future version of range-v3.")

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    template<typename T>
    constexpr T * _nullptr_v()
    {
        return nullptr;
    }

#if RANGES_CXX_VARIABLE_TEMPLATES
    template<typename T>
    constexpr T * nullptr_v = nullptr;
#endif
}

#include <range/v3/detail/epilogue.hpp>

#endif
