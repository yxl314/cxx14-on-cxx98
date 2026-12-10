/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_MERGE_SORT_H_
#define CPPSORT_DETAIL_MERGE_SORT_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include "bubble_sort.h"
#include "inplace_merge.h"
#include "insertion_sort.h"
#include "iterator_traits.h"
#include "memory.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename Compare, typename Projection>
    auto merge_sort_impl(ForwardIterator first, difference_type_t<ForwardIterator> size,
                         temporary_buffer<rvalue_type_t<ForwardIterator>>&& buffer,
                         Compare compare, Projection projection,
                         cxx14::forward_iterator_tag tag)
        -> temporary_buffer<rvalue_type_t<ForwardIterator>>
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (size < 14) {
            bubble_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), size,
                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
        }

        // Divide the range into two partitions
        auto size_left = size / 2;
        auto middle = cxx14::next(first, size_left);

        // Recursively sort the partitions
        buffer = static_cast<typename std::remove_reference<decltype((merge_sort_impl(
            first, size_left, std::move(buffer),
            compare, projection, tag
        )))>::type&&>(merge_sort_impl(
            first, size_left, std::move(buffer),
            compare, projection, tag
        ));
        buffer = static_cast<typename std::remove_reference<decltype((merge_sort_impl(
            middle, size - size_left, std::move(buffer),
            compare, projection, tag
        )))>::type&&>(merge_sort_impl(
            middle, size - size_left, std::move(buffer),
            compare, projection, tag
        ));

        // Shrink the left partition to merge
        auto&& middle_proj = proj(*middle);
        while (first != middle && not comp(middle_proj, proj(*first))) {
            ++first;
            --size_left;
        }
        if (first == middle) {
            return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
        }

        // Try to increase the memory buffer if it not big enough
        buffer.try_grow(size - (size / 2));

        // Merge the sorted partitions in-place
        recmerge(first, size_left, middle, size - (size / 2),
                 buffer.data(), buffer.size(),
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection), tag);

        return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto merge_sort_impl(BidirectionalIterator first, BidirectionalIterator last,
                         difference_type_t<BidirectionalIterator> size,
                         temporary_buffer<rvalue_type_t<BidirectionalIterator>>&& buffer,
                         Compare compare, Projection projection,
                         cxx14::bidirectional_iterator_tag tag)
        -> temporary_buffer<rvalue_type_t<BidirectionalIterator>>
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (size < 40) {
            insertion_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
        }

        // Divide the range into two partitions
        auto size_left = size / 2;
        auto middle = cxx14::next(first, size_left);

        // Recursively sort the partitions
        buffer = static_cast<typename std::remove_reference<decltype((merge_sort_impl(
            first, middle, size_left, std::move(buffer),
            compare, projection, tag
        )))>::type&&>(merge_sort_impl(
            first, middle, size_left, std::move(buffer),
            compare, projection, tag
        ));
        buffer = static_cast<typename std::remove_reference<decltype((merge_sort_impl(
            middle, last, size - size_left, std::move(buffer),
            compare, projection, tag
        )))>::type&&>(merge_sort_impl(
            middle, last, size - size_left, std::move(buffer),
            compare, projection, tag
        ));

        // Shrink the left partition to merge
        auto&& middle_proj = proj(*middle);
        while (first != middle && not comp(middle_proj, proj(*first))) {
            ++first;
            --size_left;
        }
        if (first == middle) {
            return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
        }

        // Try to increase the memory buffer if it not big enough
        buffer.try_grow(size_left);

        // Merge the sorted partitions in-place
        inplace_merge(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((middle))>::type&&>(middle), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                      size_left, size - (size / 2),
                      buffer.data(), buffer.size());

        return static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer);
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto merge_sort(ForwardIterator first, ForwardIterator,
                    difference_type_t<ForwardIterator> size,
                    Compare compare, Projection projection,
                    cxx14::forward_iterator_tag tag)
        -> void
    {
        if (size < 14) {
            bubble_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), size,
                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        temporary_buffer<rvalue_type_t<ForwardIterator>> buffer(nullptr);
        merge_sort_impl(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), size, static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer),
                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection), tag);
    }

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto merge_sort(BidirectionalIterator first, BidirectionalIterator last,
                    difference_type_t<BidirectionalIterator> size,
                    Compare compare, Projection projection,
                    cxx14::bidirectional_iterator_tag tag)
        -> void
    {
        if (size < 40) {
            insertion_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        temporary_buffer<rvalue_type_t<BidirectionalIterator>> buffer(nullptr);
        merge_sort_impl(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), size, static_cast<typename std::remove_reference<decltype((buffer))>::type&&>(buffer),
                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection), tag);
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto merge_sort(ForwardIterator first, ForwardIterator last,
                    difference_type_t<ForwardIterator> size,
                    Compare compare, Projection projection)
        -> void
    {
        using category = iterator_category_t<ForwardIterator>;
        merge_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), size,
                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                   category{});
    }
}}

#endif // CPPSORT_DETAIL_MERGE_SORT_H_
