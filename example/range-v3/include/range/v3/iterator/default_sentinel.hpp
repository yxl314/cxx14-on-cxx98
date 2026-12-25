#ifndef RANGES_V3_ITERATOR_DEFAULT_SENTINEL_HPP
#define RANGES_V3_ITERATOR_DEFAULT_SENTINEL_HPP

#include <range/v3/detail/config.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    struct default_sentinel_t
    {};

    RANGES_INLINE_VARIABLE(default_sentinel_t, default_sentinel)

    namespace cpp20
    {
        using ranges::default_sentinel;
        using ranges::default_sentinel_t;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
