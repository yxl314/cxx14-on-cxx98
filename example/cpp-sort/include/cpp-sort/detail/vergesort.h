#ifndef CPPSORT_DETAIL_VERGESORT_H_
#define CPPSORT_DETAIL_VERGESORT_H_

#include <iterator>
#include <list>
#include <type_traits>
#include <utility>
#include <cpp-sort/adapters/stable_adapter.h>
#include <cpp-sort/utility/as_function.h>
#include "bitops.h"
#include "config.h"
#include "inplace_merge.h"
#include "iterator_traits.h"
#include "lower_bound.h"
#include "merge_sort.h"
#include "reverse.h"
#include "rotate.h"
#include "sized_range.h"
#include "upper_bound.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace verge
{

    template<typename Iterator>
    struct run
    {
        Iterator end;
        difference_type_t<Iterator> size;
    };

    template<typename BidirectionalIterator, typename Compare, typename Projection>
    auto merge_runs(BidirectionalIterator first, cxx14::list<verge::run<BidirectionalIterator>>& runs,
                    Compare compare, Projection projection)
        -> void
    {
        if (runs.size() < 2) return;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        do {
            auto begin = first;
            for (auto it = runs.begin() ; it != runs.end() && it != cxx14::prev(runs.end()) ; ++it) {
                auto next_it = cxx14::next(it);

                if (it->size == 1) {
                    auto&& target = proj(*begin);
                    if (comp(proj(*it->end), target)) {
                        auto insert_it = detail::lower_bound_n(it->end, next_it->size, target, compare, projection);
                        detail::rotate_left(first, insert_it);
                    } else {
                    }
                } else if (next_it->size == 1) {
                    auto&& target = proj(*cxx14::prev(next_it->end));
                    if (comp(target, proj(*cxx14::prev(it->end)))) {
                        auto insert_it = detail::upper_bound_n(begin, it->size, target, compare, projection);
                        detail::rotate_right(insert_it, next_it->end);
                    }
                } else {
                    detail::inplace_merge(begin, it->end, next_it->end, compare, projection,
                                          it->size, next_it->size);
                }

                next_it->size += it->size;
                it = runs.erase(it);
                begin = it->end;
            }
        } while (runs.size() > 1);
    }

    template<
        bool Stable,
        typename BidirectionalIterator,
        typename Compare,
        typename Projection,
        typename Fallback
    >
    auto sort(cxx14::bidirectional_iterator_tag,
              BidirectionalIterator first, BidirectionalIterator last,
              difference_type_t<BidirectionalIterator> size,
              Compare compare, Projection projection, Fallback fallback)
        -> void
    {
        if (size < 128) {
            fallback(make_sized_range(first, last, size),
                     static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        using difference_type = difference_type_t<BidirectionalIterator>;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        int minrun_limit = size / log2(size);

        cxx14::list<verge::run<BidirectionalIterator>> runs;

        auto begin_unsorted = last;

        difference_type size_unsorted = 0;

        auto current = first;
        auto next = cxx14::next(current);

        if (comp(proj(*next), proj(*current))) {
            goto find_descending;
        } else {
            goto find_ascending;
        }

        while (true) {

            find_ascending: {
                CPPSORT_ASSERT(not comp(proj(*next), proj(*current)));

                auto begin_rng = current;
                ++current;
                ++next;

                difference_type run_size = 2;
                while (next != last) {
                    if (comp(proj(*next), proj(*current))) break;
                    ++current;
                    ++next;
                    ++run_size;
                }

                if (run_size > minrun_limit) {
                    if (begin_unsorted != last) {
                        fallback(make_sized_range(begin_unsorted, begin_rng, size_unsorted),
                                 compare, projection);
                        runs.push_back({ begin_rng, size_unsorted} );
                        runs.push_back({ next, run_size });
                        begin_unsorted = last;
                        size_unsorted = 0;
                    } else {
                        runs.push_back({ next, run_size });
                    }
                    if (next == last) break;

                    ++current;
                    ++next;
                    if (next == last) {
                        begin_unsorted = current;
                        size_unsorted = 0;
                        break;
                    }
                    if (comp(proj(*next), proj(*current))) {
                        goto find_descending;
                    } else {
                        goto find_ascending;
                    }
                } else {
                    size_unsorted += (run_size - 1);
                    if (begin_unsorted == last) {
                        begin_unsorted = begin_rng;
                    }
                }

                if (next == last) break;
            }

            find_descending: {
                CPPSORT_ASSERT(comp(proj(*next), proj(*current)));

                auto begin_rng = current;
                ++current;
                ++next;

                difference_type run_size = 2;
                if (Stable) {
                    while (next != last) {
                        if (not comp(proj(*next), proj(*current))) break;
                        ++current;
                        ++next;
                        ++run_size;
                    }
                } else {
                    while (next != last) {
                        if (comp(proj(*current), proj(*next))) break;
                        ++current;
                        ++next;
                        ++run_size;
                    }
                }

                if (run_size > minrun_limit) {
                    if (begin_unsorted != last) {
                        fallback(make_sized_range(begin_unsorted, begin_rng, size_unsorted),
                                 compare, projection);
                        runs.push_back({ begin_rng, size_unsorted });
                        detail::reverse(begin_rng, next);
                        runs.push_back({ next, run_size });
                        begin_unsorted = last;
                        size_unsorted = 0;
                    } else {
                        detail::reverse(begin_rng, next);
                        runs.push_back({ next, run_size });
                    }

                    if (next == last) break;
                    ++current;
                    ++next;
                    if (next == last) {
                        begin_unsorted = current;
                        size_unsorted = 0;
                        break;
                    }
                    if (comp(proj(*next), proj(*current))) {
                        goto find_descending;
                    } else {
                        goto find_ascending;
                    }
                } else {
                    size_unsorted += (run_size - 1);
                    if (begin_unsorted == last) {
                        begin_unsorted = begin_rng;
                    }
                }

                if (next == last) break;
            }
        }

        if (begin_unsorted != last) {
            ++size_unsorted;
            if (size_unsorted > 1) {
                fallback(make_sized_range(begin_unsorted, last, size_unsorted),
                         compare, projection);
            }
            runs.push_back({ last, size_unsorted });
        }

        verge::merge_runs(first, runs, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<
        bool Stable,
        typename RandomAccessIterator,
        typename Compare,
        typename Projection,
        typename Fallback
    >
    auto sort(cxx14::random_access_iterator_tag,
              RandomAccessIterator first, RandomAccessIterator last,
              difference_type_t<RandomAccessIterator> size,
              Compare compare, Projection projection, Fallback fallback)
        -> void
    {
        if (size < 128) {
            fallback(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                     static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        const difference_type_t<RandomAccessIterator> minrun_limit = size / log2(size);
        cxx14::list<verge::run<RandomAccessIterator>> runs;
        auto begin_unsorted = last;

        auto current = first;
        auto next = cxx14::next(first);

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        while (true) {

            auto begin_range = current;

            if (last - next <= minrun_limit) {
                if (begin_unsorted == last) {
                    begin_unsorted = begin_range;
                }
                break;
            }

            current += minrun_limit;
            next += minrun_limit;

            auto current2 = current;
            auto next2 = next;

            if (comp(proj(*next), proj(*current))) {
                if (Stable) {
                    do {
                        --current;
                        --next;
                        if (not comp(proj(*next), proj(*current))) break;
                    } while (current != begin_range);
                    if (not comp(proj(*next), proj(*current))) {
                        ++current;
                    }

                    ++current2;
                    ++next2;
                    while (next2 != last) {
                        if (not comp(proj(*next2), proj(*current2))) break;
                        ++current2;
                        ++next2;
                    }
                } else {
                    do {
                        --current;
                        --next;
                        if (comp(proj(*current), proj(*next))) break;
                    } while (current != begin_range);
                    if (comp(proj(*current), proj(*next))) {
                        ++current;
                    }

                    ++current2;
                    ++next2;
                    while (next2 != last) {
                        if (comp(proj(*current2), proj(*next2))) break;
                        ++current2;
                        ++next2;
                    }
                }

                if (next2 - current >= minrun_limit) {
                    detail::reverse(current, next2);
                    if ((current - begin_range) && begin_unsorted == last) {
                        begin_unsorted = begin_range;
                    }
                    if (begin_unsorted != last) {
                        fallback(begin_unsorted, current, compare, projection);
                        runs.push_back({ current, current - begin_unsorted });
                        begin_unsorted = last;
                    }
                    runs.push_back({ next2, next2 - current });
                } else {
                    if (begin_unsorted == last) {
                        begin_unsorted = begin_range;
                    }
                }
            } else {
                do {
                    --current;
                    --next;
                    if (comp(proj(*next), proj(*current))) break;
                } while (current != begin_range);
                if (comp(proj(*next), proj(*current))) ++current;

                ++current2;
                ++next2;
                while (next2 != last) {
                    if (comp(proj(*next2), proj(*current2))) break;
                    ++current2;
                    ++next2;
                }

                if (next2 - current >= minrun_limit) {
                    if ((current - begin_range) && begin_unsorted == last) {
                        begin_unsorted = begin_range;
                    }
                    if (begin_unsorted != last) {
                        fallback(begin_unsorted, current, compare, projection);
                        runs.push_back({ current, current - begin_unsorted });
                        begin_unsorted = last;
                    }
                    runs.push_back({ next2, next2 - current });
                } else {
                    if (begin_unsorted == last) {
                        begin_unsorted = begin_range;
                    }
                }
            }

            if (next2 == last) break;

            current = cxx14::next(current2);
            next = cxx14::next(next2);
        }

        if (begin_unsorted != last) {
            fallback(begin_unsorted, last, compare, projection);
            runs.push_back({ last, last - begin_unsorted });
        }

        verge::merge_runs(first, runs, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename Sorter>
    auto get_maybe_stable(cxx14::true_type, Sorter&& sorter)
        -> cppsort::stable_t<Sorter>
    {
        return cppsort::stable_t<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter));
    }

    template<typename Sorter>
    auto get_maybe_stable(cxx14::false_type, Sorter&& sorter)
        -> Sorter
    {
        return static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter);
    }

    template<
        bool Stable,
        typename BidirectionalIterator,
        typename Compare,
        typename Projection,
        typename Fallback
    >
    auto sort(BidirectionalIterator first, BidirectionalIterator last,
              difference_type_t<BidirectionalIterator> size,
              Compare compare, Projection projection, Fallback fallback)
        -> void
    {
        verge::sort<Stable>(iterator_category_t<BidirectionalIterator>{},
                            static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), size,
                            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                            get_maybe_stable(cxx14::integral_constant<bool, Stable>{}, static_cast<typename std::remove_reference<decltype((fallback))>::type&&>(fallback)));
    }
}}}

#endif
