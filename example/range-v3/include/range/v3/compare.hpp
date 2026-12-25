#ifndef RANGES_V3_COMPARE_HPP
#define RANGES_V3_COMPARE_HPP

#include <range/v3/detail/cxx14_compat.hpp>

#if __cplusplus > 201703L && __has_include(<compare>) && \
    defined(__cpp_concepts) && defined(__cpp_impl_three_way_comparison)

#include <compare>
#include <type_traits>

namespace ranges
{
   template<typename... Ts>
   struct common_comparison_category
   {
       using type = void;
   };

    template<typename... Ts>
    requires ((std::is_same_v<Ts, std::partial_ordering> ||
               std::is_same_v<Ts, std::weak_ordering> ||
               std::is_same_v<Ts, std::strong_ordering>) && ...)
    struct common_comparison_category<Ts...> : cxx14::common_type<Ts...>
    {};

    template<typename... Ts>
    using common_comparison_category_t = typename common_comparison_category<Ts...>::type;
}

#endif
#endif
