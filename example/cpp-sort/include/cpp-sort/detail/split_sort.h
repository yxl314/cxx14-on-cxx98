#ifndef CPPSORT_DETAIL_SPLIT_SORT_H_
#define CPPSORT_DETAIL_SPLIT_SORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "inplace_merge.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<
        typename BidirectionalIterator,
        typename Compare,
        typename Projection,
        typename Sorter
    >
    auto split_sort(BidirectionalIterator first, BidirectionalIterator last,
                    Compare compare, Projection projection, Sorter&& sorter)
        -> void
    {

        if (first == last || cxx14::next(first) == last) {
            return;
        }

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto middle = first;
        for (auto reader_it = cxx14::next(first); reader_it != last; ++reader_it) {
            if (comp(proj(*reader_it), proj(*middle))) {
                if (middle != first) {
                    --middle;
                }
            } else {
                ++middle;
                using utility::iter_swap;
                iter_swap(middle, reader_it);
            }
        }

        static_cast<Sorter&&>(sorter)(middle, last, compare, projection);
        inplace_merge(first, middle, last, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
