#ifndef CPPSORT_COMPARATORS_TOTAL_GREATER_H_
#define CPPSORT_COMPARATORS_TOTAL_GREATER_H_

#include <type_traits>
#include <utility>
#include <cpp-sort/utility/branchless_traits.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

#if defined(__cpp_lib_three_way_comparison)
#   include <compare>
#else
#   include <cmath>
#   include "../detail/floating_point_weight.h"
#endif

namespace cppsort
{
    namespace detail
    {

        template<typename T>
        constexpr auto total_greater(T lhs, T rhs) noexcept
            -> detail::enable_if_t<is_integral<T>::value, bool>
        {
            return lhs > rhs;
        }

        template<typename T>
        auto total_greater(T lhs, T rhs)
            -> detail::enable_if_t<cxx14::is_floating_point<T>::value, bool>
        {
#if defined(__cpp_lib_three_way_comparison)
            return std::is_gt(std::strong_order(lhs, rhs));
#else
            if (std::isfinite(lhs) && std::isfinite(rhs)) {
                if (lhs == 0 && rhs == 0) {
                    return std::signbit(rhs) && not std::signbit(lhs);
                }
                return lhs > rhs;
            }

            int lhs_weight = total_weight(lhs);
            int rhs_weight = total_weight(rhs);
            return lhs_weight > rhs_weight;
#endif
        }

        struct total_greater_fn
        {
            template<typename T, typename U>
            constexpr auto operator()(T&& lhs, U&& rhs) const
                noexcept(noexcept(total_greater(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                -> decltype(total_greater(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
            {
                return total_greater(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
            }

            using is_transparent = void;
        };
    }

    using total_greater_t = detail::total_greater_fn;

    namespace
    {
        constexpr auto&& total_greater = utility::static_const<
            detail::total_greater_fn
        >::value;
    }

    namespace utility
    {
        template<typename T>
        struct is_probably_branchless_comparison<cppsort::total_greater_t, T>:
            cxx14::is_integral<T>
        {};
    }
}

#endif
