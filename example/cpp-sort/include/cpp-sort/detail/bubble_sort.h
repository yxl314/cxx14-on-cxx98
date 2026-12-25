#ifndef CPPSORT_DETAIL_BUBBLE_SORT_H_
#define CPPSORT_DETAIL_BUBBLE_SORT_H_

#include <iterator>
#include "iterator_traits.h"
#include "swap_if.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto bubble_sort(ForwardIterator first, difference_type_t<ForwardIterator> size,
                     Compare compare, Projection projection)
        -> void
    {
        if (size < 2) return;

        while (--size) {
            ForwardIterator current = first;
            ForwardIterator next = cxx14::next(current);
            for (difference_type_t<ForwardIterator> i = 0 ; i < size ; ++i) {
                iter_swap_if(current, next, compare, projection);
                ++next;
                ++current;
            }
        }
    }
}}

#endif
