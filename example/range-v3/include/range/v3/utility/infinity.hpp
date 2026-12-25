#ifndef RANGES_V3_UTILITY_INFINITY_HPP
#define RANGES_V3_UTILITY_INFINITY_HPP

#include <concepts/concepts.hpp>

#include <range/v3/range_fwd.hpp>
RANGES_DEPRECATED_HEADER(
    "This header is deprecated and will be removed from a future version of range-v3.")

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    struct infinity
    {
        friend constexpr bool operator==(infinity, infinity)
        {
            return true;
        }
        friend constexpr bool operator!=(infinity, infinity)
        {
            return false;
        }
        template<typename Integer>
        friend constexpr auto operator==(Integer, infinity) noexcept
            -> CPP_broken_friend_ret(bool)(
                requires integral<Integer>)
        {
            return false;
        }
        template<typename Integer>
        friend constexpr auto operator==(infinity, Integer) noexcept
            -> CPP_broken_friend_ret(bool)(
                requires integral<Integer>)
        {
            return false;
        }
        template<typename Integer>
        friend constexpr auto operator!=(Integer, infinity) noexcept
            -> CPP_broken_friend_ret(bool)(
                requires integral<Integer>)
        {
            return true;
        }
        template<typename Integer>
        friend constexpr auto operator!=(infinity, Integer) noexcept
            -> CPP_broken_friend_ret(bool)(
                requires integral<Integer>)
        {
            return true;
        }
    };
}

#include <range/v3/detail/epilogue.hpp>

#endif
