/*
 * Copyright (c) 2015-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_ADAPTERS_COUNTING_ADAPTER_H_
#define CPPSORT_ADAPTERS_COUNTING_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <utility>
#include <cpp-sort/fwd.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include "../detail/checkers.h"
#include "../detail/comparison_counter.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // is_stable specialization

    // Declared first to avoid deprecation warning
    template<typename Sorter, typename CountType, typename... Args>
    struct is_stable<counting_adapter<Sorter, CountType>(Args...)>:
        is_stable<Sorter(Args...)>
    {};

    ////////////////////////////////////////////////////////////
    // Adapter

    namespace detail
    {
        template<typename Sorter, typename CountType>
        struct counting_adapter_impl:
            utility::adapter_storage<Sorter>,
            check_iterator_category<Sorter>,
            check_is_always_stable<Sorter>
        {
            counting_adapter_impl() = default;

            constexpr explicit counting_adapter_impl(Sorter&& sorter):
                utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
            {}

            template<
                typename Iterable,
                typename Compare = cxx14::less<>,
                typename = detail::enable_if_t<
                    not is_projection_v<Compare, Iterable>
                >
            >
            auto operator()(Iterable&& iterable, Compare compare={}) const
                -> CountType
            {
                CountType count(0);
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp));
                return count;
            }

            template<
                typename Iterator,
                typename Compare = cxx14::less<>,
                typename = detail::enable_if_t<
                    not is_projection_iterator_v<Compare, Iterator>
                >
            >
            auto operator()(Iterator first, Iterator last, Compare compare={}) const
                -> CountType
            {
                CountType count(0);
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp));
                return count;
            }

            template<
                typename Iterable,
                typename Compare,
                typename Projection,
                typename = detail::enable_if_t<
                    is_projection_v<Projection, Iterable, Compare>
                >
            >
            auto operator()(Iterable&& iterable, Compare compare, Projection projection) const
                -> CountType
            {
                CountType count(0);
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                return count;
            }

            template<
                typename Iterator,
                typename Compare,
                typename Projection,
                typename = detail::enable_if_t<
                    is_projection_iterator_v<Projection, Iterator, Compare>
                >
            >
            auto operator()(Iterator first, Iterator last,
                            Compare compare, Projection projection) const
                -> CountType
            {
                CountType count(0);
                comparison_counter<Compare, CountType> cmp(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), count);
                this->get()(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((cmp))>::type&&>(cmp), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                return count;
            }
        };
    }

    template<typename Sorter, typename CountType>
    struct CPPSORT_DEPRECATED("counting_adapter is deprecated and will be removed in version 2.0.0, use metrics::comparisons instead")
    counting_adapter:
        sorter_facade<detail::counting_adapter_impl<
            Sorter,
            CountType
        >>
    {
        counting_adapter() = default;

        constexpr explicit counting_adapter(Sorter sorter):
            sorter_facade<detail::counting_adapter_impl<Sorter, CountType>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };
}

#endif // CPPSORT_ADAPTERS_COUNTING_ADAPTER_H_
