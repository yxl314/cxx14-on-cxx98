/*
 * Copyright (c) 2016-2025 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_THREE_WAY_COMPARE_H_
#define CPPSORT_DETAIL_THREE_WAY_COMPARE_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename Derived>
    struct three_way_compare_base
    {
        public:

            template<typename T, typename U>
            constexpr auto operator()(T&& lhs, U&& rhs) const
                -> int
            {
                auto&& compare = derived().base();
                return compare(static_cast<T&&>(lhs), static_cast<U&&>(rhs)) ? -1 :
                       compare(static_cast<U&&>(rhs), static_cast<T&&>(lhs));
            }

            template<typename T, typename U>
            auto lt(T&& x, U&& y) const
                -> decltype(auto)
            {
                return derived().base()(static_cast<T&&>(x), static_cast<U&&>(y));
            }

            template<typename T, typename U>
            auto le(T&& x, U&& y) const
                -> decltype(auto)
            {
                return not derived().base()(static_cast<U&&>(y), static_cast<T&&>(x));
            }

            template<typename T, typename U>
            auto gt(T&& x, U&& y) const
                -> decltype(auto)
            {
                return derived().base()(static_cast<U&&>(y), static_cast<T&&>(x));
            }

            template<typename T, typename U>
            auto ge(T&& x, U&& y) const
                -> decltype(auto)
            {
                return not derived().base()(static_cast<T&&>(x), static_cast<U&&>(y));
            }

        private:

            auto derived() noexcept
                -> Derived&
            {
                return static_cast<Derived&>(*this);
            }

            auto derived() const noexcept
                -> const Derived&
            {
                return static_cast<const Derived&>(*this);
            }
    };

    template<
        typename Compare,
        bool = cxx14::is_empty<Compare>::value && cxx14::is_default_constructible<Compare>::value
    >
    struct three_way_compare:
        three_way_compare_base<three_way_compare<Compare>>
    {
        public:

            constexpr explicit three_way_compare(Compare compare):
                compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare))
            {}

            constexpr auto base() const noexcept
                -> Compare
            {
                return compare;
            }

        private:

            Compare compare;
    };

    template<typename Compare>
    struct three_way_compare<Compare, true>:
        three_way_compare_base<three_way_compare<Compare>>
    {
        constexpr explicit three_way_compare(Compare) {}

        using three_way_compare_base<three_way_compare<Compare>>::operator();

        constexpr auto base() const noexcept
            -> Compare
        {
            // If the comparator is empty, we don't need to store it
            return {};
        }
    };

    template<>
    struct three_way_compare<cxx14::less<>, true>:
        three_way_compare_base<three_way_compare<cxx14::less<>>>
    {
        constexpr explicit three_way_compare(cxx14::less<>) {}

        using three_way_compare_base<three_way_compare<cxx14::less<>>>::operator();

        template<
            typename CharT,
            typename Traits1, typename Alloc1,
            typename Traits2, typename Alloc2
        >
        auto operator()(const std::basic_string<CharT, Traits1, Alloc1>& lhs,
                        const std::basic_string<CharT, Traits2, Alloc2>& rhs) const
            -> int
        {
            return lhs.compare(0, lhs.size(), rhs.data(), rhs.size());
        }

        constexpr auto base() const noexcept
            -> cxx14::less<>
        {
            return {};
        }
    };

#ifdef __cpp_lib_ranges
    template<>
    struct three_way_compare<std::ranges::less, true>:
        three_way_compare_base<three_way_compare<std::ranges::less>>
    {
        constexpr explicit three_way_compare(std::ranges::less) {}

        using three_way_compare_base<three_way_compare<std::ranges::less>>::operator();

        template<
            typename CharT,
            typename Traits1, typename Alloc1,
            typename Traits2, typename Alloc2
        >
        auto operator()(const std::basic_string<CharT, Traits1, Alloc1>& lhs,
                        const std::basic_string<CharT, Traits2, Alloc2>& rhs) const
            -> int
        {
            return lhs.compare(0, lhs.size(), rhs.data(), rhs.size());
        }

        constexpr auto base() const noexcept
            -> std::ranges::less
        {
            return {};
        }
    };
#endif

    template<>
    struct three_way_compare<cxx14::greater<>, true>:
        three_way_compare_base<three_way_compare<cxx14::greater<>>>
    {
        constexpr explicit three_way_compare(cxx14::greater<>) {}

        using three_way_compare_base<three_way_compare<cxx14::greater<>>>::operator();

        template<
            typename CharT,
            typename Traits1, typename Alloc1,
            typename Traits2, typename Alloc2
        >
        auto operator()(const std::basic_string<CharT, Traits1, Alloc1>& lhs,
                        const std::basic_string<CharT, Traits2, Alloc2>& rhs) const
            -> int
        {
            int res = lhs.compare(0, lhs.size(), rhs.data(), rhs.size());
            return (res < 0) ? 1 : -res;
        }

        constexpr auto base() const noexcept
            -> cxx14::greater<>
        {
            return {};
        }
    };

#ifdef __cpp_lib_ranges
    template<>
    struct three_way_compare<std::ranges::greater, true>:
        three_way_compare_base<three_way_compare<std::ranges::greater>>
    {
        constexpr explicit three_way_compare(std::ranges::greater) {}

        using three_way_compare_base<three_way_compare<std::ranges::greater>>::operator();

        template<
            typename CharT,
            typename Traits1, typename Alloc1,
            typename Traits2, typename Alloc2
        >
        auto operator()(const std::basic_string<CharT, Traits1, Alloc1>& lhs,
                        const std::basic_string<CharT, Traits2, Alloc2>& rhs) const
            -> int
        {
            int res = lhs.compare(0, lhs.size(), rhs.data(), rhs.size());
            return (res < 0) ? 1 : -res;
        }

        constexpr auto base() const noexcept
            -> std::ranges::greater
        {
            return {};
        }
    };
#endif
}}

#endif // CPPSORT_DETAIL_THREE_WAY_COMPARE_H_
