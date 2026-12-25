#ifndef CPPSORT_DETAIL_DROP_MERGE_SORT_H_
#define CPPSORT_DETAIL_DROP_MERGE_SORT_H_

#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    constexpr static bool double_comparison = true;

    template<
        typename BidirectionalIterator,
        typename Compare,
        typename Projection,
        typename Sorter
    >
    auto drop_merge_sort(BidirectionalIterator begin, BidirectionalIterator end,
                         Compare compare, Projection projection, Sorter&& sorter)
        -> void
    {
        using utility::iter_move;

        if (begin == end || cxx14::next(begin) == end) {
            return;
        }

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        using difference_type = difference_type_t<BidirectionalIterator>;
        using rvalue_type = rvalue_type_t<BidirectionalIterator>;
        cxx14::vector<rvalue_type> dropped;

        difference_type num_dropped_in_row = 0;
        auto write = begin;
        auto read = begin;

        constexpr difference_type recency = 8;

        do {
            if (begin != write && comp(proj(*read), proj(*cxx14::prev(write)))) {

                if (double_comparison && num_dropped_in_row == 0 && write != cxx14::next(begin) &&
                    not comp(proj(*read), proj(*cxx14::prev(write, 2)))) {
                    dropped.push_back(cppsort::detail::tag_of(iter_move(cxx14::prev(write))));
                    *cxx14::prev(write) = iter_move(read);
                    ++read;
                    continue;
                }

                if (num_dropped_in_row < recency) {
                    dropped.push_back(cppsort::detail::tag_of(iter_move(read)));
                    ++read;
                    ++num_dropped_in_row;
                } else {
                    for (difference_type i = 0 ; i < num_dropped_in_row ; ++i) {
                        --read;
                        if (not cxx14::is_trivially_copyable<rvalue_type>::value) {
                            *read = static_cast<typename std::remove_reference<decltype((*cxx14::prev(dropped.end())))>::type&&>(*cxx14::prev(dropped.end()));
                        }
                        dropped.pop_back();
                    }

                    --write;
                    dropped.push_back(cppsort::detail::tag_of(iter_move(write)));

                    num_dropped_in_row = 0;
                }
            } else {
                if (cxx14::is_trivially_copyable<rvalue_type>::value) {
                    *write = iter_move(read);
                } else {
                    if (read != write) {
                        *write = iter_move(read);
                    }
                }
                ++read;
                ++write;
                num_dropped_in_row = 0;
            }
        } while (read != end);

        if (dropped.empty()) {
            return;
        }

        static_cast<Sorter&&>(sorter)(dropped.begin(), dropped.end(),
                                     compare, projection);

        auto back = end;
        do {
            auto& last_dropped = dropped.back();

            while (begin != write && comp(proj(last_dropped), proj(*cxx14::prev(write)))) {
                --back;
                --write;
                *back = iter_move(write);
            }
            --back;
            *back = static_cast<typename std::remove_reference<decltype((last_dropped))>::type&&>(last_dropped);
            dropped.pop_back();
        } while (not dropped.empty());
    }
}}

#endif
