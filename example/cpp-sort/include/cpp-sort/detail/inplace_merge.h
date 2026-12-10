/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_INPLACE_MERGE_H_
#define CPPSORT_DETAIL_INPLACE_MERGE_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include "config.h"
#include "is_sorted_until.h"
#include "iterator_traits.h"
#include "memory.h"
#include "recmerge_bidirectional.h"
#include "recmerge_forward.h"
#include "symmerge.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    ////////////////////////////////////////////////////////////
    // Forward algorithm using recmerge

    template<typename ForwardIterator, typename RandomAccessIterator,
             typename Compare, typename Projection>
    auto inplace_merge(ForwardIterator first, ForwardIterator middle, ForwardIterator last,
                       Compare compare, Projection projection,
                       difference_type_t<ForwardIterator> len1,
                       difference_type_t<ForwardIterator> len2,
                       RandomAccessIterator buff, std::ptrdiff_t buff_size,
                       cxx14::forward_iterator_tag)
        -> void
    {
        CPPSORT_AUDIT(detail::is_sorted(first, middle, compare, projection));
        CPPSORT_AUDIT(detail::is_sorted(middle, last, compare, projection));
        (void)last;
        recmerge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), len1, static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), len2,
                 buff, buff_size,
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    ////////////////////////////////////////////////////////////
    // Bidirectional algorithm using recmerge

    template<typename BidirectionalIterator, typename RandomAccessIterator,
             typename Compare, typename Projection>
    auto inplace_merge(BidirectionalIterator first, BidirectionalIterator middle,
                       BidirectionalIterator last,
                       Compare compare, Projection projection,
                       difference_type_t<BidirectionalIterator> len1,
                       difference_type_t<BidirectionalIterator> len2,
                       RandomAccessIterator buff, std::ptrdiff_t buff_size,
                       cxx14::bidirectional_iterator_tag tag)
        -> void
    {
        CPPSORT_AUDIT(detail::is_sorted(first, middle, compare, projection));
        CPPSORT_AUDIT(detail::is_sorted(middle, last, compare, projection));
        recmerge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                 len1, len2, buff, buff_size, tag);
    }

    ////////////////////////////////////////////////////////////
    // Random-access algorithm using symmerge

    template<typename RandomAccessIterator1, typename RandomAccessIterator2,
             typename Compare, typename Projection>
    auto inplace_merge(RandomAccessIterator1 first, RandomAccessIterator1 middle,
                       RandomAccessIterator1 last,
                       Compare compare, Projection projection,
                       difference_type_t<RandomAccessIterator1> len1,
                       difference_type_t<RandomAccessIterator1> len2,
                       RandomAccessIterator2 buff, std::ptrdiff_t buff_size,
                       cxx14::random_access_iterator_tag)
        -> void
    {
        CPPSORT_AUDIT(detail::is_sorted(first, middle, compare, projection));
        CPPSORT_AUDIT(detail::is_sorted(middle, last, compare, projection));
        symmerge(first, 0, middle - first, last - first,
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                 len1, len2, buff, buff_size);
    }

    ////////////////////////////////////////////////////////////
    // Intermediate functions allocating the memory buffer if
    // one wasn't passed

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto inplace_merge(ForwardIterator first, ForwardIterator middle,
                       ForwardIterator last, Compare compare, Projection projection,
                       cxx14::forward_iterator_tag)
        -> void
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        // Shrink the problem size on the left side, makes the
        // size computation potentially cheaper
        while (first != middle && not comp(proj(*middle), proj(*first))) {
            ++first;
        }
        if (first == middle) return;

        auto n0 = cxx14::distance(first, middle);
        auto n1 = cxx14::distance(middle, last);

        auto buffer = temporary_buffer<rvalue_type_t<ForwardIterator>>((cxx14::max)(n0, n1));
        recmerge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), n0, static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), n1,
                 buffer.data(), buffer.size(),
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto inplace_merge(BidirectionalIterator first, BidirectionalIterator middle,
                       BidirectionalIterator last,
                       Compare compare, Projection projection,
                       difference_type_t<BidirectionalIterator> len1,
                       difference_type_t<BidirectionalIterator> len2,
                       cxx14::bidirectional_iterator_tag)
        -> void
    {
        temporary_buffer<rvalue_type_t<BidirectionalIterator>> buffer((cxx14::min)(len1, len2));

        using category = iterator_category_t<BidirectionalIterator>;
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      len1, len2, buffer.data(), buffer.size(),
                      category{});
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto inplace_merge(BidirectionalIterator first, BidirectionalIterator middle,
                       BidirectionalIterator last, Compare compare, Projection projection,
                       cxx14::bidirectional_iterator_tag)
        -> void
    {
        using category = iterator_category_t<BidirectionalIterator>;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        // Shrink the problem size on the left side, makes the
        // size computation potentially cheaper
        while (first != middle && not comp(proj(*middle), proj(*first))) {
            ++first;
        }
        if (first == middle) return;

        auto len1 = cxx14::distance(first, middle);
        auto len2 = cxx14::distance(middle, last);

        temporary_buffer<rvalue_type_t<BidirectionalIterator>> buffer((cxx14::min)(len1, len2));
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      len1, len2, buffer.data(), buffer.size(),
                      category{});
    }

    ////////////////////////////////////////////////////////////
    // Generic inplace_merge interfaces

    // Unbuffered overload, defers the buffer allocation to a specific
    // function depending on the iterator category

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto inplace_merge(ForwardIterator first, ForwardIterator middle, ForwardIterator last,
                       Compare compare, Projection projection)
        -> void
    {
        using category = iterator_category_t<ForwardIterator>;
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      category{});
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto inplace_merge(BidirectionalIterator first, BidirectionalIterator middle,
                       BidirectionalIterator last,
                       Compare compare, Projection projection,
                       difference_type_t<BidirectionalIterator> len1,
                       difference_type_t<BidirectionalIterator> len2)
        -> void
    {
        using category = iterator_category_t<BidirectionalIterator>;
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      len1, len2, category{});
    }

    // Buffered overload, which also happens to take the length of the
    // subranges, allowing not to cross the whole range to compute them
    // from time to time

    template<typename ForwardIterator, typename RandomAccessIterator,
             typename Compare, typename Projection>
    auto inplace_merge(ForwardIterator first, ForwardIterator middle, ForwardIterator last,
                       Compare compare, Projection projection,
                       difference_type_t<ForwardIterator> len1,
                       difference_type_t<ForwardIterator> len2,
                       RandomAccessIterator buff, std::ptrdiff_t buff_size)
        -> void
    {
        using category = iterator_category_t<ForwardIterator>;
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      len1, len2, buff, buff_size,
                      category{});
    }
}}

#endif // CPPSORT_DETAIL_INPLACE_MERGE_H_
