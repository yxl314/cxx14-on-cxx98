/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_SORTERS_MERGE_SORTER_H_
#define CPPSORT_SORTERS_MERGE_SORTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/size.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/iterator_traits.h"
#include "../detail/merge_sort.h"
#include "../detail/type_traits.h"

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Sorter

    namespace detail
    {
        struct merge_sorter_impl
        {
            template<
                typename ForwardIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_v<Projection, ForwardIterable, Compare>
                >
            >
            auto operator()(ForwardIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of<
                        iterator_category,
                        iterator_category_t<decltype(std::begin(iterable))>
                    >::value,
                    "merge_sorter requires at least forward iterators"
                );

                merge_sort(std::begin(iterable), std::end(iterable),
                           utility::size(iterable),
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                typename ForwardIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_iterator_v<Projection, ForwardIterator, Compare>
                >
            >
            auto operator()(ForwardIterator first, ForwardIterator last,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of<
                        iterator_category,
                        iterator_category_t<ForwardIterator>
                    >::value,
                    "merge_sorter requires at least forward iterators"
                );

                auto dist = cxx14::distance(first, last);
                merge_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), dist,
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = cxx14::forward_iterator_tag;
            using is_always_stable = cxx14::true_type;
        };
    }

    struct merge_sorter:
        sorter_facade<detail::merge_sorter_impl>
    {};

    ////////////////////////////////////////////////////////////
    // Sort function

    namespace
    {
        constexpr auto&& merge_sort
            = utility::static_const<merge_sorter>::value;
    }
}

#ifdef CPPSORT_ADAPTERS_CONTAINER_AWARE_ADAPTER_DONE_
#include "../detail/container_aware/merge_sort.h"
#include <cxx14/cxx14.hpp>
#endif

#define CPPSORT_SORTERS_MERGE_SORTER_DONE_

#endif // CPPSORT_SORTERS_MERGE_SORTER_H_
