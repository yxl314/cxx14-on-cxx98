#ifndef CPPSORT_DETAIL_INSERTION_SORT_H_
#define CPPSORT_DETAIL_INSERTION_SORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto insertion_sort(BidirectionalIterator first, BidirectionalIterator last,
                        Compare compare, Projection projection)
        -> void
    {
        if (first == last) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        for (BidirectionalIterator cur = cxx14::next(first) ; cur != last ; ++cur) {
            BidirectionalIterator sift = cur;
            BidirectionalIterator sift_1 = cxx14::prev(cur);

            if (comp(proj(*sift), proj(*sift_1))) {
                auto tmp = iter_move(sift);
                auto&& tmp_proj = proj(tmp);

                do {
                    *sift = iter_move(sift_1);
                } while (--sift != first && comp(tmp_proj, proj(*--sift_1)));
                *sift = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
            }
        }
    }
}}

#endif
