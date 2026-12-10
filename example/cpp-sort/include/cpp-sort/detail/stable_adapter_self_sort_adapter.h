/*
 * Copyright (c) 2016-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_STABLE_ADAPTER_SELF_SORT_ADAPTER_H_
#define CPPSORT_DETAIL_STABLE_ADAPTER_SELF_SORT_ADAPTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <forward_list>
#include <list>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/as_function.h>
#include "checkers.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    template<typename Sorter>
    struct stable_adapter<self_sort_adapter<Sorter>>:
        utility::adapter_storage<stable_t<Sorter>>,
        detail::check_iterator_category<Sorter>,
        detail::sorter_facade_fptr<
            stable_adapter<self_sort_adapter<Sorter>>,
            cxx14::is_empty<Sorter>::value
        >
    {
        ////////////////////////////////////////////////////////////
        // Construction

        stable_adapter() = default;

        constexpr explicit stable_adapter(self_sort_adapter<Sorter> sorter):
            utility::adapter_storage<stable_t<Sorter>>(
                stable_t<Sorter>(static_cast<typename std::remove_reference<decltype((sorter.get()))>::type&&>(sorter.get()))
            )
        {}

        ////////////////////////////////////////////////////////////
        // Generic cases

        template<typename Iterable, typename... Args>
        auto operator()(Iterable&& iterable, Args&&... args) const
            -> detail::enable_if_t<
                detail::has_stable_sort_method<Iterable, Args...>,
                decltype(static_cast<Iterable&&>(iterable).stable_sort(utility::as_function(args)...))
            >
        {
            return static_cast<Iterable&&>(iterable).stable_sort(utility::as_function(args)...);
        }

        template<typename Iterable, typename... Args>
        auto operator()(Iterable&& iterable, Args&&... args) const
            -> detail::enable_if_t<
                not detail::has_stable_sort_method<Iterable, Args...>,
                decltype(this->get()(static_cast<Iterable&&>(iterable), static_cast<Args&&>(args)...))
            >
        {
            return this->get()(static_cast<Iterable&&>(iterable), static_cast<Args&&>(args)...);
        }

        template<typename Iterator, typename... Args>
        auto operator()(Iterator first, Iterator last, Args&&... args) const
            -> decltype(this->get()(first, last, static_cast<Args&&>(args)...))
        {
            return this->get()(first, last, static_cast<Args&&>(args)...);
        }

        ////////////////////////////////////////////////////////////
        // Special cases for standard library lists whose sort
        // method implements a stable sort

        template<typename T>
        auto operator()(cxx14::forward_list<T>& iterable) const
            -> void
        {
            iterable.sort();
        }

        template<
            typename T,
            typename Compare,
            typename = detail::enable_if_t<not is_projection_v<Compare, cxx14::forward_list<T>&>>
        >
        auto operator()(cxx14::forward_list<T>& iterable, Compare compare) const
            -> void
        {
            iterable.sort(utility::as_function(compare));
        }

        template<typename T>
        auto operator()(cxx14::list<T>& iterable) const
            -> void
        {
            iterable.sort();
        }

        template<
            typename T,
            typename Compare,
            typename = detail::enable_if_t<not is_projection_v<Compare, cxx14::list<T>&>>
        >
        auto operator()(cxx14::list<T>& iterable, Compare compare) const
            -> void
        {
            iterable.sort(utility::as_function(compare));
        }

        ////////////////////////////////////////////////////////////
        // Sorter traits

        using is_always_stable = cxx14::true_type;
    };
}

#endif // CPPSORT_DETAIL_STABLE_ADAPTER_SELF_SORT_ADAPTER_H_
