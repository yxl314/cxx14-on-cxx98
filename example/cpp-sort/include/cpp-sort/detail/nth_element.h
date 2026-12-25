#ifndef CPPSORT_DETAIL_NTH_ELEMENT_H_
#define CPPSORT_DETAIL_NTH_ELEMENT_H_

#include <iterator>
#include <utility>
#include "adaptive_quickselect.h"
#include "introselect.h"
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto nth_element(cxx14::forward_iterator_tag,
                     ForwardIterator first, ForwardIterator last,
                     difference_type_t<ForwardIterator> nth_pos,
                     difference_type_t<ForwardIterator> size,
                     Compare compare, Projection projection)
        -> ForwardIterator
    {
        return introselect(first, last, nth_pos, size,
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto nth_element(cxx14::random_access_iterator_tag,
                     RandomAccessIterator first, RandomAccessIterator last,
                     difference_type_t<RandomAccessIterator> nth_pos,
                     difference_type_t<RandomAccessIterator>,
                     Compare compare, Projection projection)
        -> RandomAccessIterator
    {
        return median_of_ninthers_select(first, first + nth_pos, last,
                                         static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto nth_element(ForwardIterator first, ForwardIterator last,
                     difference_type_t<ForwardIterator> nth_pos,
                     difference_type_t<ForwardIterator> size,
                     Compare compare, Projection projection)
        -> ForwardIterator
    {
        using category = iterator_category_t<ForwardIterator>;
        return detail::nth_element(category{}, first, last, nth_pos, size,
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
