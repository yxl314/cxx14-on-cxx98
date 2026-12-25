#ifndef CPPSORT_DETAIL_REVERSE_H_
#define CPPSORT_DETAIL_REVERSE_H_

#include <algorithm>
#include <iterator>
#include <utility>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"
#include "move.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename BidirectionalIterator>
    auto reverse_impl(BidirectionalIterator first, BidirectionalIterator last,
                      cxx14::bidirectional_iterator_tag)
        -> void
    {
        using utility::iter_swap;

        while (first != last) {
            if (first == --last) break;
            iter_swap(first, last);
            ++first;
        }
    }

#if defined(_USE_STD_VECTOR_ALGORITHMS) && _USE_STD_VECTOR_ALGORITHMS
    template<typename RandomAccessIterator>
    auto reverse_impl(RandomAccessIterator first, RandomAccessIterator last,
                      cxx14::random_access_iterator_tag)
        -> detail::enable_if_t<
            not detail::has_iter_move_v<RandomAccessIterator>,
            void
        >
    {
        cxx14::reverse(first, last);
    }
#endif

    template<typename RandomAccessIterator>
    auto reverse_impl(RandomAccessIterator first, RandomAccessIterator last,
                      cxx14::random_access_iterator_tag)
#if defined(_USE_STD_VECTOR_ALGORITHMS) && _USE_STD_VECTOR_ALGORITHMS
        -> detail::enable_if_t<
            detail::has_iter_move_v<RandomAccessIterator>,
            void
        >
#else
        -> void
#endif
    {
        if (first != last) {
            for (; first < --last ; ++first) {
                using utility::iter_swap;
                iter_swap(first, last);
            }
        }
    }

    template<typename BidirectionalIterator>
    auto reverse(BidirectionalIterator first, BidirectionalIterator last)
        -> void
    {
        reverse_impl(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                     iterator_category_t<BidirectionalIterator>{});
    }
}}

#endif
