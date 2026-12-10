/*
 * Copyright (c) 2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_SORTERS_SLAB_SORTER_H_
#define CPPSORT_SORTERS_SLAB_SORTER_H_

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
#include "../detail/slabsort.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Sorter

    namespace detail
    {
        struct slab_sorter_impl
        {
            template<
                typename BidirectionalIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_v<Projection, BidirectionalIterable, Compare>
                >
            >
            auto operator()(BidirectionalIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of<
                        iterator_category,
                        iterator_category_t<decltype(std::begin(iterable))>
                    >::value,
                    "slab_sorter requires at least bidirectional iterators"
                );

                slabsort(std::begin(iterable), std::end(iterable),
                         utility::size(iterable),
                         static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                typename BidirectionalIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = detail::enable_if_t<
                    is_projection_iterator_v<Projection, BidirectionalIterator, Compare>
                >
            >
            auto operator()(BidirectionalIterator first, BidirectionalIterator last,
                            Compare compare={}, Projection projection={}) const
                -> void
            {
                static_assert(
                    std::is_base_of<
                        iterator_category,
                        iterator_category_t<BidirectionalIterator>
                    >::value,
                    "slab_sorter requires at least bidirectional iterators"
                );

                auto size = cxx14::distance(first, last);
                slabsort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), size,
                         static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = cxx14::bidirectional_iterator_tag;
            using is_always_stable = cxx14::false_type;
        };
    }

    struct slab_sorter:
        sorter_facade<detail::slab_sorter_impl>
    {};

    ////////////////////////////////////////////////////////////
    // Sort function

    namespace
    {
        constexpr auto&& slab_sort
            = utility::static_const<slab_sorter>::value;
    }
}

#endif // CPPSORT_SORTERS_SLAB_SORTER_H_
