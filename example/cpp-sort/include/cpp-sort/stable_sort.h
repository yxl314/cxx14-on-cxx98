/*
 * Copyright (c) 2016-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_STABLE_SORT_H_
#define CPPSORT_STABLE_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <type_traits>
#include <utility>
#include <cpp-sort/adapters/stable_adapter.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/sorters/default_sorter.h>
#include "detail/config.h"
#include "detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    ////////////////////////////////////////////////////////////
    // With default_sorter

    template<typename Iterable>
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterable&& iterable)
        -> void
    {
        stable_t<default_sorter>{}(static_cast<Iterable&&>(iterable));
    }

    template<
        typename Iterable,
        typename Compare,
        typename = detail::enable_if_t<not is_sorter_v<Iterable, Compare>>
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterable&& iterable, Compare compare)
        -> void
    {
        stable_t<default_sorter>{}(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
    }

    template<
        typename Iterable,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            not is_comparison_sorter_v<Iterable, Compare, Projection> &&
            not is_projection_sorter_v<Iterable, Compare, Projection>
        >
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterable&& iterable, Compare compare, Projection projection)
        -> void
    {
        stable_t<default_sorter>{}(static_cast<Iterable&&>(iterable),
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename Iterator>
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterator first, Iterator last)
        -> void
    {
        stable_t<default_sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last));
    }

    template<
        typename Iterator,
        typename Compare,
        typename = detail::enable_if_t<not is_sorter_iterator_v<Compare, Iterator>>
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterator first, Iterator last, Compare compare)
        -> void
    {
        stable_t<default_sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
    }

    template<
        typename Iterator,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            not is_comparison_sorter_iterator_v<Compare, Iterator, Projection> &&
            not is_projection_sorter_iterator_v<Compare, Iterator, Projection>
        >
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(Iterator first, Iterator last, Compare compare, Projection projection)
        -> void
    {
        return stable_t<default_sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                                          static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    ////////////////////////////////////////////////////////////
    // With a given sorter

    template<
        typename Sorter,
        typename Iterable,
        typename = detail::enable_if_t<
            is_sorter_v<Sorter, Iterable>
        >
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterable&& iterable)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<Iterable&&>(iterable));
    }

    template<
        typename Sorter,
        typename Iterable,
        typename Func,
        typename = detail::enable_if_t<detail::disjunction<
            is_comparison_sorter<Sorter, Iterable, Func>,
            is_projection_sorter<Sorter, Iterable, Func>
        >::value>
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterable&& iterable, Func func)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((func))>::type&&>(func));
    }

    template<
        typename Sorter,
        typename Iterable,
        typename Compare,
        typename Projection
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterable&& iterable,
                     Compare compare, Projection projection)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<Iterable&&>(iterable),
                                  static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename = detail::enable_if_t<is_sorter_iterator_v<
            stable_t<Sorter>, Iterator
        >>
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterator first, Iterator last)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename Func,
        typename = detail::enable_if_t<
            is_comparison_sorter_iterator_v<stable_t<Sorter>, Iterator, Func> ||
            is_projection_sorter_iterator_v<stable_t<Sorter>, Iterator, Func>
        >
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterator first, Iterator last, Func func)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((func))>::type&&>(func));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename Compare,
        typename Projection
    >
    CPPSORT_DEPRECATED("cppsort::stable_sort() is deprecated and will be removed in version 2.0.0")
    auto stable_sort(const Sorter&, Iterator first, Iterator last,
                     Compare compare, Projection projection)
        -> decltype(auto)
    {
        return stable_t<Sorter>{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                                  static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}

#endif // CPPSORT_STABLE_SORT_H_
