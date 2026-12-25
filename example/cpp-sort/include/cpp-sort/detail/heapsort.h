#ifndef CPPSORT_DETAIL_HEAPSORT_H_
#define CPPSORT_DETAIL_HEAPSORT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "config.h"
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename Compare, typename RandomAccessIterator, typename Projection>
    auto sift_down(RandomAccessIterator first, RandomAccessIterator,
                   Compare compare, Projection projection,
                   difference_type_t<RandomAccessIterator> len,
                   RandomAccessIterator start)
        -> void
    {
        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto child = start - first;

        if (len < 2 || (len - 2) / 2 < child) {
            return;
        }

        child = 2 * child + 1;
        auto child_i = first + child;

        if ((child + 1) < len && comp(proj(*child_i), proj(*(child_i + 1)))) {
            ++child_i;
            ++child;
        }

        if (comp(proj(*child_i), proj(*start))) {
            return;
        }

        auto top = iter_move(start);
        do {
            *start = iter_move(child_i);
            start = child_i;

            if ((len - 2) / 2 < child) {
                break;
            }

            child = 2 * child + 1;
            child_i = first + child;

            if ((child + 1) < len && comp(proj(*child_i), proj(*(child_i + 1)))) {
                ++child_i;
                ++child;
            }

        } while (not comp(proj(*child_i), proj(top)));
        *start = static_cast<typename std::remove_reference<decltype((top))>::type&&>(top);
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto floyd_sift_down(RandomAccessIterator first, Compare compare, Projection projection,
                         difference_type_t<RandomAccessIterator> len)
        -> RandomAccessIterator
    {
        CPPSORT_ASSERT(len >= 2);

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        using difference_type = difference_type_t<RandomAccessIterator>;

        auto hole = first;
        auto child_i = first;
        difference_type child = 0;

        while (true) {
            child_i += difference_type(child + 1);
            child = 2 * child + 1;

            if ((child + 1) < len && comp(proj(*child_i), proj(*cxx14::next(child_i)))) {
                ++child_i;
                ++child;
            }

            *hole = iter_move(child_i);
            hole = child_i;

            if (child > (len - 2) / 2) {
                return hole;
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto push_heap(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection,
                   difference_type_t<RandomAccessIterator> len)
    {
        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (len > 1) {
            len = (len - 2) / 2;
            auto ptr = first + len;
            if (comp(proj(*ptr), proj(*--last))) {
                auto t = iter_move(last);
                auto&& proj_t = proj(t);
                do {
                    *last = iter_move(ptr);
                    last = ptr;
                    if (len == 0) {
                        break;
                    }
                    len = (len - 1) / 2;
                    ptr = first + len;
                } while (comp(proj(*ptr), proj_t));
                *last = static_cast<typename std::remove_reference<decltype((t))>::type&&>(t);
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto pop_heap(RandomAccessIterator first, RandomAccessIterator last,
                  Compare compare, Projection projection,
                  difference_type_t<RandomAccessIterator> len)
        -> void
    {
        using utility::iter_move;

        if (len > 1) {
            auto top = iter_move(first);
            auto hole = detail::floyd_sift_down(first, compare, projection, len);
            if (hole == --last) {
                *hole = static_cast<typename std::remove_reference<decltype((top))>::type&&>(top);
            } else {
                *hole = iter_move(last);
                ++hole;
                *last = static_cast<typename std::remove_reference<decltype((top))>::type&&>(top);
                detail::push_heap(first, hole, compare, projection, hole - first);
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto make_heap(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection)
        -> void
    {
        using difference_type = difference_type_t<RandomAccessIterator>;
        difference_type n = last - first;
        if (n > 1) {
            for (difference_type start = (n - 2) / 2; start >= 0; --start) {
                detail::sift_down(first, last, compare, projection, n, first + start);
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto sort_heap(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection)
        -> void
    {
        for (auto n = last - first; n > 1; --last, (void) --n) {
            detail::pop_heap(first, last, compare, projection, n);
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto heapsort(RandomAccessIterator first, RandomAccessIterator last,
                  Compare compare, Projection projection)
        -> void
    {
        detail::make_heap(first, last, compare, projection);
        detail::sort_heap(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                          static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
