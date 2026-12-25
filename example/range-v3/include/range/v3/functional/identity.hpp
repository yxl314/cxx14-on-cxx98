#ifndef RANGES_V3_FUNCTIONAL_IDENTITY_HPP
#define RANGES_V3_FUNCTIONAL_IDENTITY_HPP

#include <range/v3/detail/config.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    struct identity
    {
        template<typename T>
        constexpr T && operator()(T && t) const noexcept
        {
            return (T &&) t;
        }
        using is_transparent = void;
    };

    using ident RANGES_DEPRECATED("Replace uses of ranges::ident with ranges::identity") =
        identity;

    namespace cpp20
    {
        using ranges::identity;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
