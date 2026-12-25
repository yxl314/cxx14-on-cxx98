#ifndef CPP_COMPARE_HPP
#define CPP_COMPARE_HPP

#if __cplusplus > 201703L && __has_include(<compare>) && \
    defined(__cpp_concepts) && defined(__cpp_impl_three_way_comparison)

#include <compare>
#include <concepts/concepts.hpp>
#include <range/v3/compare.hpp>

namespace concepts
{
    namespace detail
    {
        template<typename T, typename Cat>
        concept compares_as = same_as<ranges::common_comparison_category_t<T, Cat>, Cat>;
    }

    inline namespace defs
    {
        template<typename T, typename Cat = std::partial_ordering>
        concept three_way_comparable =
            detail::weakly_equality_comparable_with_<T, T> &&
            detail::partially_ordered_with_<T ,T> &&
            requires(detail::as_cref_t<T>& a, detail::as_cref_t<T>& b) {
                { a <=> b } -> detail::compares_as<Cat>;
            };

        template<typename T, typename U, typename Cat = std::partial_ordering>
        concept three_way_comparable_with =
            three_way_comparable<T, Cat> &&
            three_way_comparable<U, Cat> &&
            common_reference_with<detail::as_cref_t<T>&, detail::as_cref_t<U>&> &&
            three_way_comparable<common_reference_t<detail::as_cref_t<T>&, detail::as_cref_t<U>&>> &&
            detail::partially_ordered_with_<T, U> &&
            requires(detail::as_cref_t<T>& t, detail::as_cref_t<U>& u) {
                { t <=> u } -> detail::compares_as<Cat>;
                { u <=> t } -> detail::compares_as<Cat>;
            };
    }
}

#endif
#endif
