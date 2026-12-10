/*
 * Copyright (c) 2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_DROP_MERGE_ADAPTER_H_
#define CPPSORT_ADAPTERS_DROP_MERGE_ADAPTER_H_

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
#include "../detail/drop_merge_sort.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Adapter

    namespace detail
    {
        template<typename Sorter>
        struct drop_merge_adapter_impl:
            utility::adapter_storage<Sorter>
        {
            drop_merge_adapter_impl() = default;

            constexpr explicit drop_merge_adapter_impl(Sorter&& sorter):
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
                    "drop_merge_adapter requires at least bidirectional iterators"
                );

                drop_merge_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                                this->get());
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = cxx14::bidirectional_iterator_tag;
            using is_always_stable = cxx14::false_type;
        };
    }

    template<typename Sorter>
    struct drop_merge_adapter:
        sorter_facade<detail::drop_merge_adapter_impl<Sorter>>
    {
        drop_merge_adapter() = default;

        constexpr explicit drop_merge_adapter(Sorter sorter):
            sorter_facade<detail::drop_merge_adapter_impl<Sorter>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };
}

#endif // CPPSORT_ADAPTERS_DROP_MERGE_ADAPTER_H_
