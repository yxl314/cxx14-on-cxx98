/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_SORT_H_
#define CPPSORT_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <type_traits>
#include <utility>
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
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterable&& iterable)
        -> void
    {
        default_sorter{}(static_cast<Iterable&&>(iterable));
    }

    template<
        typename Iterable,
        typename Compare,
        typename = detail::enable_if_t<not is_sorter_v<Iterable, Compare>>
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterable&& iterable, Compare compare)
        -> void
    {
        default_sorter{}(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
    }

    template<
        typename Iterable,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            not is_comparison_sorter_v<Iterable, Compare, Projection> &&
            not is_projection_sorter_v<Iterable, Compare, Projection> &&
            not is_sorter_iterator_v<Iterable, Compare> &&
            is_projection_v<Projection, Iterable, Compare>
        >
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterable&& iterable, Compare compare, Projection projection)
        -> void
    {
        default_sorter{}(static_cast<Iterable&&>(iterable),
                         static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename Iterator>
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterator first, Iterator last)
        -> void
    {
        default_sorter{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last));
    }

    template<
        typename Iterator,
        typename Func,
        typename = detail::enable_if_t<not is_sorter_iterator_v<Iterator, Func>>
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterator first, Iterator last, Func func)
        -> void
    {
        default_sorter{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((func))>::type&&>(func));
    }

    template<
        typename Iterator,
        typename Compare,
        typename Projection,
        typename = detail::enable_if_t<
            not is_comparison_sorter_iterator_v<Iterator, Compare, Projection> &&
            not is_projection_sorter_iterator_v<Iterator, Compare, Projection>
        >
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(Iterator first, Iterator last, Compare compare, Projection projection)
        -> void
    {
        return default_sorter{}(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    ////////////////////////////////////////////////////////////
    // With a given sorter

    template<
        typename Sorter,
        typename Iterable,
        typename = detail::enable_if_t<is_sorter_v<Sorter, Iterable>>
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterable&& iterable)
        -> decltype(auto)
    {
        return sorter(static_cast<Iterable&&>(iterable));
    }

    template<
        typename Sorter,
        typename Iterable,
        typename Func,
        typename = detail::enable_if_t<
            is_comparison_sorter_v<Sorter, Iterable, Func> ||
            is_projection_sorter_v<Sorter, Iterable, Func>
        >
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterable&& iterable, Func func)
        -> decltype(auto)
    {
        return sorter(static_cast<Iterable&&>(iterable), static_cast<typename std::remove_reference<decltype((func))>::type&&>(func));
    }

    template<
        typename Sorter,
        typename Iterable,
        typename Compare,
        typename Projection
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterable&& iterable,
              Compare compare, Projection projection)
        -> decltype(auto)
    {
        return sorter(static_cast<Iterable&&>(iterable),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename = detail::enable_if_t<is_sorter_iterator_v<Sorter, Iterator>>
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterator first, Iterator last)
        -> decltype(auto)
    {
        return sorter(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename Func,
        typename = detail::enable_if_t<
            is_comparison_sorter_iterator_v<Sorter, Iterator, Func> ||
            is_projection_sorter_iterator_v<Sorter, Iterator, Func>
        >
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterator first, Iterator last, Func func)
        -> decltype(auto)
    {
        return sorter(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((func))>::type&&>(func));
    }

    template<
        typename Sorter,
        typename Iterator,
        typename Compare,
        typename Projection
    >
    CPPSORT_DEPRECATED("cppsort::sort() is deprecated and will be removed in version 2.0.0")
    auto sort(const Sorter& sorter, Iterator first, Iterator last,
              Compare compare, Projection projection)
        -> decltype(auto)
    {
        return sorter(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}

#endif // CPPSORT_SORT_H_
