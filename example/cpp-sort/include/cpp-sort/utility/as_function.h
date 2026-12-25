#ifndef CPPSORT_UTILITY_AS_FUNCTION_H_
#define CPPSORT_UTILITY_AS_FUNCTION_H_

#include <functional>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/static_const.h>
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace utility
{
    namespace detail
    {
        struct as_function_fn
        {
            template<typename T>
            constexpr auto operator()(T&& t) const
                noexcept(noexcept(cxx14::mem_fn(t)))
                -> cppsort::detail::enable_if_t<
                    cxx14::is_member_pointer<cppsort::detail::remove_cvref_t<T>>::value,
                    decltype(cxx14::mem_fn(t))
                >
            {
                return cxx14::mem_fn(t);
            }

            template<typename T>
            constexpr auto operator()(T&& t) const
                noexcept(cxx14::is_nothrow_constructible<T, T>::value)
                -> cppsort::detail::enable_if_t<
                    not cxx14::is_member_pointer<cppsort::detail::remove_cvref_t<T>>::value,
                    T
                >
            {
                return static_cast<T&&>(t);
            }
        };
    }

    namespace
    {
        constexpr auto&& as_function = static_const<
            detail::as_function_fn
        >::value;
    }
}}

#endif
