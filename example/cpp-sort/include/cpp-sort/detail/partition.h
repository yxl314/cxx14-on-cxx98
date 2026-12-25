#ifndef CPPSORT_DETAIL_PARTITION_H_
#define CPPSORT_DETAIL_PARTITION_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename Predicate, typename ForwardIterator>
    auto partition_impl(ForwardIterator first, ForwardIterator last, Predicate pred,
                        cxx14::forward_iterator_tag)
        -> ForwardIterator
    {
        while (true) {
            if (first == last) {
                return first;
            }
            if (not pred(*first)) {
                break;
            }
            ++first;
        }
        for (auto p = first; ++p != last;) {
            if (pred(*p)) {
                using utility::iter_swap;
                iter_swap(first, p);
                ++first;
            }
        }
        return first;
    }

    template<typename Predicate, typename BidirectionalIterator>
    auto partition_impl(BidirectionalIterator first, BidirectionalIterator last, Predicate pred,
                        cxx14::bidirectional_iterator_tag)
        -> BidirectionalIterator
    {
        while (true) {
            while (true) {
                if (first == last) {
                    return first;
                }
                if (not pred(*first)) {
                    break;
                }
                ++first;
            }
            do {
                if (first == --last) {
                    return first;
                }
            } while (not pred(*last));
            using utility::iter_swap;
            iter_swap(first, last);
            ++first;
        }
    }

    template<typename ForwardIterator, typename Predicate>
    auto partition(ForwardIterator first, ForwardIterator last, Predicate pred)
        -> ForwardIterator
    {
        return partition_impl<Predicate&>(
            static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), pred,
            iterator_category_t<ForwardIterator>{}
        );
    }
}}

#endif
