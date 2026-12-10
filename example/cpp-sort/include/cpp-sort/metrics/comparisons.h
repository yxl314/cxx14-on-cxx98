/*
 * Copyright (c) 2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_METRICS_COMPARISONS_H_
#define CPPSORT_METRICS_COMPARISONS_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <utility>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/metrics_tools.h>
#include "../detail/checkers.h"
#include "../detail/comparison_counter.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace metrics
{
    ////////////////////////////////////////////////////////////
    // Tag

    struct comparisons_tag {};

    ////////////////////////////////////////////////////////////
    // Metric

    namespace detail
    {
        template<typename Sorter, typename CountType>
        struct comparisons_impl:
            utility::adapter_storage<Sorter>,
            cppsort::detail::check_iterator_category<Sorter>,
            cppsort::detail::check_is_always_stable<Sorter>
        {
            using tag_t = comparisons_tag;
            using metric_t = utility::metric<CountType, tag_t>;

            comparisons_impl() = default;

            constexpr explicit comparisons_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

            template<
                typename Iterable,
                typename Compare = cxx14::less<>,
                typename = cppsort::detail::enable_if_t<
                    not is_projection_v<Compare, Iterable>
                >
            >
            auto operator()(Iterable&& iterable, Compare compare={}) const
                -> metric_t
            {
                CountType count(0);
                using cppsort::detail::comparison_counter;
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp));
                return metric_t(count);
            }

            template<
                typename Iterator,
                typename Compare = cxx14::less<>,
                typename = cppsort::detail::enable_if_t<
                    not is_projection_iterator_v<Compare, Iterator>
                >
            >
            auto operator()(Iterator first, Iterator last, Compare compare={}) const
                -> metric_t
            {
                CountType count(0);
                using cppsort::detail::comparison_counter;
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp));
                return metric_t(count);
            }

            template<
                typename Iterable,
                typename Compare,
                typename Projection,
                typename = cppsort::detail::enable_if_t<
                    is_projection_v<Projection, Iterable, Compare>
                >
            >
            auto operator()(Iterable&& iterable, Compare compare, Projection projection) const
                -> metric_t
            {
                CountType count(0);
                using cppsort::detail::comparison_counter;
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                return metric_t(count);
            }

            template<
                typename Iterator,
                typename Compare,
                typename Projection,
                typename = cppsort::detail::enable_if_t<
                    is_projection_iterator_v<Projection, Iterator, Compare>
                >
            >
            auto operator()(Iterator first, Iterator last,
                            Compare compare, Projection projection) const
                -> metric_t
            {
                CountType count(0);
                using cppsort::detail::comparison_counter;
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                return metric_t(count);
            }
        };
    }

    template<typename Sorter, typename CountType>
    struct comparisons:
        sorter_facade<detail::comparisons_impl<
            Sorter,
            CountType
        >>
    {
        comparisons() = default;

        constexpr explicit comparisons(Sorter sorter):
            sorter_facade<detail::comparisons_impl<Sorter, CountType>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };
}}

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // is_stable specialization

    template<typename Sorter, typename CountType, typename... Args>
    struct is_stable<metrics::comparisons<Sorter, CountType>(Args...)>:
        is_stable<Sorter(Args...)>
    {};
}

#endif // CPPSORT_METRICS_COMPARISONS_H_
