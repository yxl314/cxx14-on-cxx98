#ifndef CPPSORT_REFINED_H_
#define CPPSORT_REFINED_H_

#include <type_traits>
#include <utility>
#include "detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {

        template<typename Function, typename T>
        using has_refine_method_t
            = decltype(cxx14::declval<Function&>().template refine<T>());

        template<typename Function, typename T>
        constexpr bool has_refine_method
            = is_detected_v<has_refine_method_t, Function, T>;
    }

    template<
        typename T,
        typename Function,
        typename = detail::enable_if_t<detail::has_refine_method<Function, T>>
    >
    auto refined(Function func)
        noexcept(noexcept(func.template refine<T>()))
        -> decltype(func.template refine<T>())
    {
        return func.template refine<T>();
    }

    template<
        typename T,
        typename Function,
        typename = detail::enable_if_t<not detail::has_refine_method<Function, T>>
    >
    constexpr auto refined(Function&& func) noexcept
        -> Function&&
    {
        return static_cast<Function&&>(func);
    }

    template<typename T, typename Function>
    using refined_t = detail::remove_cvref_t<
        decltype(refined<std::decay_t<T>>(cxx14::declval<Function&>()))
    >;
}

#endif
