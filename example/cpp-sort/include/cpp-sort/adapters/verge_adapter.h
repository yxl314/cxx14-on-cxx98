/*
 * Copyright (c) 2017-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_VERGE_ADAPTER_H_
#define CPPSORT_ADAPTERS_VERGE_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/adapters/stable_adapter.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/functional.h>
#include "../detail/vergesort.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // Adapter

    namespace detail
    {
        template<typename Sorter, bool Stable>
        struct verge_adapter_impl:
            utility::adapter_storage<Sorter>
        {
            verge_adapter_impl() = default;

            constexpr explicit verge_adapter_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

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
                    "verge_adapter requires a stronger iterator category"
                );

                verge::sort<Stable>(std::begin(iterable), std::end(iterable),
                                    utility::size(iterable),
                                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                                    this->get());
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
                    "verge_adapter requires a stronger iterator category"
                );

                verge::sort<Stable>(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), last - first,
                                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                                    this->get());
            }

            ////////////////////////////////////////////////////////////
            // Sorter traits

            using iterator_category = typename bidir_at_best_tag<Sorter>::type;
            using is_always_stable = cxx14::integral_constant<bool, Stable>;
        };
    }

    template<typename Sorter>
    struct verge_adapter:
        sorter_facade<detail::verge_adapter_impl<Sorter, false>>
    {
        verge_adapter() = default;

        constexpr explicit verge_adapter(Sorter sorter):
            sorter_facade<detail::verge_adapter_impl<Sorter, false>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };

    template<typename Sorter>
    struct stable_adapter<verge_adapter<Sorter>>:
        sorter_facade<detail::verge_adapter_impl<Sorter, true>>
    {
        stable_adapter() = default;

        constexpr explicit stable_adapter(verge_adapter<Sorter> sorter):
            sorter_facade<detail::verge_adapter_impl<Sorter, true>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter).get())
        {}
    };
}

#endif // CPPSORT_ADAPTERS_VERGE_ADAPTER_H_
