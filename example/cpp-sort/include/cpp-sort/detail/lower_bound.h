/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_LOWER_BOUND_H_
#define CPPSORT_DETAIL_LOWER_BOUND_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include "bitops.h"
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename T,
             typename Compare, typename Projection>
    auto lower_bound_n(ForwardIterator first, difference_type_t<ForwardIterator> size,
                       T&& value, Compare compare, Projection projection)
        -> ForwardIterator
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        while (size > 0) {
            auto it = cxx14::next(first, half(size));;
            if (comp(proj(*it), value)) {
                first = ++it;
                size -= half(size) + 1;
            } else {
                size = half(size);
            }
        }
        return first;
    }

    template<typename ForwardIterator, typename T,
             typename Compare, typename Projection>
    auto lower_bound(ForwardIterator first, ForwardIterator last, T&& value,
                     Compare compare, Projection projection)
        -> ForwardIterator
    {
        return lower_bound_n(first, cxx14::distance(first, last),
                             static_cast<T&&>(value),
                             static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename ForwardIterator, typename T,
        typename Compare, typename Projection>
    auto lower_monobound_n(ForwardIterator first, difference_type_t<ForwardIterator> size,
                           T&& value, Compare compare, Projection projection)
        -> ForwardIterator
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (size == 0) {
            return first;
        }

        while (size > 1) {
            auto it = cxx14::next(first, half(size));
            if (comp(proj(*it), value)) {
                first = it;
            }
            size -= half(size);
        }

        if (comp(proj(*first), value)) {
            ++first;
        }
        return first;
    }
}}

#endif // CPPSORT_DETAIL_LOWER_BOUND_H_
