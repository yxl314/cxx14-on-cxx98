#ifndef CPPSORT_COMPARATORS_WEAK_LESS_H_
#define CPPSORT_COMPARATORS_WEAK_LESS_H_

#include <cmath>
#include <type_traits>
#include <utility>
#include <cpp-sort/comparators/total_less.h>
#include <cpp-sort/utility/branchless_traits.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/floating_point_weight.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {

        template<typename T>
        auto weak_less(T lhs, T rhs)
            -> detail::enable_if_t<cxx14::is_floating_point<T>::value, bool>
        {
            if (std::isfinite(lhs) && std::isfinite(rhs)) {
                return lhs < rhs;
            }

            int lhs_weight = weak_weight(lhs);
            int rhs_weight = weak_weight(rhs);
            return lhs_weight < rhs_weight;
        }

        template<typename T>
        constexpr auto weak_less(const T& lhs, const T& rhs)
            noexcept(noexcept(cppsort::total_less(lhs, rhs)))
            -> detail::enable_if_t<
                not cxx14::is_floating_point<T>::value,
                decltype(cppsort::total_less(lhs, rhs))
            >
        {
            return cppsort::total_less(lhs, rhs);
        }

        struct weak_less_fn
        {
            template<typename T, typename U>
            constexpr auto operator()(T&& lhs, U&& rhs) const
                noexcept(noexcept(weak_less(static_cast<T&&>(lhs), static_cast<U&&>(rhs))))
                -> decltype(weak_less(static_cast<T&&>(lhs), static_cast<U&&>(rhs)))
            {
                return weak_less(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
            }

            using is_transparent = void;
        };
    }

    using weak_less_t = detail::weak_less_fn;

    namespace
    {
        constexpr auto&& weak_less = utility::static_const<
            detail::weak_less_fn
        >::value;
    }

    namespace utility
    {
        template<typename T>
        struct is_probably_branchless_comparison<cppsort::weak_less_t, T>:
            cxx14::is_integral<T>
        {};
    }
}

#endif
