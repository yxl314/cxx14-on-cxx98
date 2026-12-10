/*
 * Copyright (c) 2022-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_SPLIT_ADAPTER_H_
#define CPPSORT_ADAPTERS_SPLIT_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/functional.h>
#include "../detail/split_sort.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Adapter

    namespace detail
    {
        template<typename Sorter>
        struct split_adapter_impl:
            utility::adapter_storage<Sorter>
        {
            split_adapter_impl() = default;

            constexpr explicit split_adapter_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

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
                    "split_adapter requires a stronger iterator category"
                );

                split_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                           this->get());
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = typename bidir_at_best_tag<Sorter>::type;
            using is_always_stable = cxx14::false_type;
        };
    }

    template<typename Sorter>
    struct split_adapter:
        sorter_facade<detail::split_adapter_impl<Sorter>>
    {
        split_adapter() = default;

        constexpr explicit split_adapter(Sorter sorter):
            sorter_facade<detail::split_adapter_impl<Sorter>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };
}

#endif // CPPSORT_ADAPTERS_SPLIT_ADAPTER_H_
