/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_SWAP_IF_H_
#define CPPSORT_DETAIL_SWAP_IF_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <algorithm>
#include <functional>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/iter_move.h>
#include "config.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    ////////////////////////////////////////////////////////////
    // swap_if

    template<typename T, typename Compare, typename Projection>
    auto swap_if(T& lhs, T& rhs, Compare compare, Projection projection)
        -> void
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (comp(proj(rhs), proj(lhs))) {
            using std::swap;
            swap(lhs, rhs);
        }
    }

    template<typename T>
    auto swap_if(T& lhs, T& rhs)
        noexcept(noexcept(swap_if(lhs, rhs, cxx14::less<>{}, utility::identity{})))
        -> void
    {
        swap_if(lhs, rhs, cxx14::less<>{}, utility::identity{});
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, cxx14::less<>, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        Integer dx = x;
        x = (cxx14::min)(x, y);
        y ^= dx ^ x;
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, cxx14::less<>, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        Float dx = x;
        x = (cxx14::min)(x, y);
        y = (cxx14::max)(dx, y);
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, cxx14::greater<>, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        Integer dx = x;
        x = (cxx14::max)(x, y);
        y ^= dx ^ x;
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, cxx14::greater<>, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        Float dx = x;
        x = (cxx14::max)(x, y);
        y = (cxx14::min)(dx, y);
    }

#if CPPSORT_STD_IDENTITY_AVAILABLE
    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, cxx14::less<> comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, cxx14::less<> comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, cxx14::greater<> comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, cxx14::greater<> comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }
#endif

#ifdef __cpp_lib_ranges
    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, std::ranges::less comp, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, std::ranges::less comp, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, std::ranges::greater comp, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, std::ranges::greater comp, utility::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, std::ranges::less comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, std::ranges::less comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Integer>
    auto swap_if(Integer& x, Integer& y, std::ranges::greater comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_integral<Integer>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }

    template<typename Float>
    auto swap_if(Float& x, Float& y, std::ranges::greater comp, std::identity) noexcept
        -> detail::enable_if_t<cxx14::is_floating_point<Float>::value>
    {
        return swap_if(x, y, comp, utility::identity{});
    }
#endif

    ////////////////////////////////////////////////////////////
    // iter_swap_if

    template<
        typename Iterator,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            cppsort::detail::has_iter_move_v<Iterator> ||
            cppsort::detail::has_iter_swap_v<Iterator>
        >
    >
    auto iter_swap_if(Iterator lhs, Iterator rhs, Compare compare, Projection projection)
        -> void
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (comp(proj(*rhs), proj(*lhs))) {
            using utility::iter_swap;
            iter_swap(lhs, rhs);
        }
    }

    template<
        typename Iterator,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            not cppsort::detail::has_iter_move_v<Iterator> &&
            not cppsort::detail::has_iter_swap_v<Iterator>
        >,
        typename = void // dummy parameter for ODR
    >
    auto iter_swap_if(Iterator lhs, Iterator rhs, Compare compare, Projection projection)
        noexcept(noexcept(swap_if(*lhs, *rhs, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection))))
        -> void
    {
        // Take advantage of the swap_if optimizations
        // only when the iterators don't have dedicated
        // iter_move or iter_swap ADL-found functions
        swap_if(*lhs, *rhs, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif // CPPSORT_DETAIL_SWAP_IF_H_
