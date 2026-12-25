#ifndef CPPSORT_DETAIL_QUICK_MERGE_SORT_H_
#define CPPSORT_DETAIL_QUICK_MERGE_SORT_H_

#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "config.h"
#include "iterator_traits.h"
#include "nth_element.h"
#include "quicksort.h"
#include "swap_ranges.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    constexpr int qmsort_limit = 32;

    template<typename ForwardIterator1, typename ForwardIterator2, typename OutputIterator,
             typename Size, typename Compare, typename Projection>
    auto internal_half_inplace_merge(ForwardIterator1 first1, ForwardIterator1 last1,
                                     ForwardIterator2 first2, ForwardIterator2 last2,
                                     OutputIterator result, Size size_left,
                                     Compare compare, Projection projection)
        -> void
    {
        using utility::iter_swap;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        for (; size_left != 0 ; --size_left) {
            CPPSORT_ASSUME(first1 != last1);
            CPPSORT_ASSUME(first2 != last2);
            if (comp(proj(*first2), proj(*first1))) {
                iter_swap(result, first2);
                ++first2;
            } else {
                iter_swap(result, first1);
                ++first1;
            }
            ++result;
        }

        for (; first1 != last1; ++result) {
            if (first2 == last2) {
                detail::swap_ranges_inner(first1, last1, result);
                return;
            }

            if (comp(proj(*first2), proj(*first1))) {
                iter_swap(result, first2);
                ++first2;
            } else {
                iter_swap(result, first1);
                ++first1;
            }
        }
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto internal_buffered_inplace_merge(ForwardIterator first, ForwardIterator middle,
                                         ForwardIterator last,
                                         difference_type_t<ForwardIterator> size_left,
                                         ForwardIterator buffer,
                                         Compare compare, Projection projection)
        -> void
    {
        auto buffer_end = detail::swap_ranges_inner(first, middle, buffer);
        internal_half_inplace_merge(buffer, buffer_end, middle, last, first, size_left,
                                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto internal_mergesort(ForwardIterator first, ForwardIterator last,
                            difference_type_t<ForwardIterator> size,
                            ForwardIterator buffer,
                            Compare compare, Projection projection)
        -> void
    {
        if (size <= qmsort_limit) {
            small_sort(first, last, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto size_left = size / 2;
        auto middle = cxx14::next(first, size_left);

        internal_mergesort(first, middle, size_left, buffer, compare, projection);
        internal_mergesort(middle, last, size - size_left, buffer, compare, projection);

        auto&& mid_value = proj(*middle);
        while (first != middle && not comp(mid_value, proj(*first))) {
            ++first;
            --size_left;
        }
        if (first == middle) return;

        internal_buffered_inplace_merge(first, middle, last, size_left, buffer,
                                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto quick_merge_sort(ForwardIterator first, ForwardIterator last,
                          difference_type_t<ForwardIterator> size,
                          Compare compare, Projection projection)
        -> void
    {

        while (size > qmsort_limit) {
            auto size_left = 2 * (size / 3) - 2;
            auto pivot = detail::nth_element(first, last, size_left, size, compare, projection);
            internal_mergesort(first, pivot, size_left, pivot, compare, projection);

            if (std::is_base_of<cxx14::random_access_iterator_tag, iterator_category_t<ForwardIterator>>::value) {
                cxx14::advance(first, size_left);
            } else {
                first = pivot;
            }
            size -= size_left;
        }
        small_sort(first, last, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
