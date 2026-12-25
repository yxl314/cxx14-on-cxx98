#ifndef CPPSORT_DETAIL_WIKI_SORT_H_
#define CPPSORT_DETAIL_WIKI_SORT_H_

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "bitops.h"
#include "buffered_inplace_merge.h"
#include "config.h"
#include "insertion_sort.h"
#include "iterator_traits.h"
#include "lower_bound.h"
#include "merge_move.h"
#include "move.h"
#include "rotate.h"
#include "swap_ranges.h"
#include "type_traits.h"
#include "upper_bound.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename Iterator>
    struct Range
    {
        Iterator start;
        Iterator end;

        Range() {}

        Range(Iterator start, Iterator end):
            start(static_cast<typename std::remove_reference<decltype((start))>::type&&>(start)),
            end(static_cast<typename std::remove_reference<decltype((end))>::type&&>(end))
        {}

        auto length() const
            -> difference_type_t<Iterator>
        {
            return end - start;
        }
    };

    template<typename RandomAccessIterator, typename T, typename Compare, typename Projection>
    auto FindFirstForward(RandomAccessIterator first, RandomAccessIterator last, T&& value,
                          Compare compare, Projection projection,
                          difference_type_t<RandomAccessIterator> unique)
        -> RandomAccessIterator
    {
        using difference_type = difference_type_t<RandomAccessIterator>;

        difference_type size = last - first;
        if (size == 0) return first;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        auto&& value_proj = proj(static_cast<T&&>(value));
        difference_type skip = cxx14::max<difference_type>(size / unique, 1);

        RandomAccessIterator index;
        for (index = first + skip ; comp(proj(*cxx14::prev(index)), value_proj) ; index += skip) {
            if (index >= last - skip) {
                return lower_bound(index, last, value_proj,
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        }
        return lower_bound(index - skip, index, value_proj,
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename T, typename Compare, typename Projection>
    auto FindLastForward(RandomAccessIterator first, RandomAccessIterator last, T&& value,
                         Compare compare, Projection projection,
                         difference_type_t<RandomAccessIterator> unique)
        -> RandomAccessIterator
    {
        using difference_type = difference_type_t<RandomAccessIterator>;

        difference_type size = last - first;
        if (size == 0) return first;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        auto&& value_proj = proj(static_cast<T&&>(value));
        difference_type skip = cxx14::max<difference_type>(size / unique, 1);

        RandomAccessIterator index;
        for (index = first + skip ; not comp(value_proj, proj(*cxx14::prev(index))) ; index += skip) {
            if (index >= last - skip) {
                return upper_bound(index, last, value_proj,
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        }
        return upper_bound(index - skip, index, value_proj,
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename T, typename Compare, typename Projection>
    auto FindFirstBackward(RandomAccessIterator first, RandomAccessIterator last, T&& value,
                           Compare compare, Projection projection,
                           difference_type_t<RandomAccessIterator> unique)
        -> RandomAccessIterator
    {
        using difference_type = difference_type_t<RandomAccessIterator>;

        difference_type size = last - first;
        if (size == 0) return first;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        auto&& value_proj = proj(static_cast<T&&>(value));
        difference_type skip = cxx14::max<difference_type>(size / unique, 1);

        RandomAccessIterator index;
        for (index = last - skip ; index > first && not comp(proj(*cxx14::prev(index)), value_proj) ; index -= skip) {
            if (index < first + skip) {
                return lower_bound(first, index, value_proj,
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        }
        return lower_bound_n(index, skip, value_proj, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename T, typename Compare, typename Projection>
    auto FindLastBackward(RandomAccessIterator first, RandomAccessIterator last, T&& value,
                          Compare compare, Projection projection,
                          difference_type_t<RandomAccessIterator> unique)
        -> RandomAccessIterator
    {
        using difference_type = difference_type_t<RandomAccessIterator>;

        difference_type size = last - first;
        if (size == 0) return first;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        auto&& value_proj = proj(static_cast<T&&>(value));
        difference_type skip = cxx14::max<difference_type>(size / unique, 1);

        RandomAccessIterator index;
        for (index = last - skip ; index > first && comp(value_proj, proj(*cxx14::prev(index))) ; index -= skip) {
            if (index < first + skip) {
                return upper_bound(first, index, value_proj,
                                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        }
        return upper_bound_n(index, skip, value_proj, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    namespace Wiki
    {
        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto MergeInternal(RandomAccessIterator first1, RandomAccessIterator last1,
                           RandomAccessIterator first2, RandomAccessIterator last2,
                           RandomAccessIterator buffer,
                           Compare compare, Projection projection)
            -> void
        {
            using utility::iter_swap;

            RandomAccessIterator A_index = buffer;
            RandomAccessIterator B_index = first2;
            RandomAccessIterator A_last = buffer + (last1 - first1);
            RandomAccessIterator B_last = last2;
            RandomAccessIterator insert_index = first1;

            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            if (first1 != last1 && first2 != last2) {
                while (true) {
                    if (not comp(proj(*B_index), proj(*A_index))) {
                        iter_swap(insert_index, A_index);
                        ++A_index;
                        ++insert_index;
                        if (A_index == A_last) break;
                    } else {
                        iter_swap(insert_index, B_index);
                        ++B_index;
                        ++insert_index;
                        if (B_index == B_last) break;
                    }
                }
            }

            detail::swap_ranges_overlap(static_cast<typename std::remove_reference<decltype((A_index))>::type&&>(A_index), static_cast<typename std::remove_reference<decltype((A_last))>::type&&>(A_last), static_cast<typename std::remove_reference<decltype((insert_index))>::type&&>(insert_index));
        }

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto MergeInPlace(RandomAccessIterator first, RandomAccessIterator middle, RandomAccessIterator last,
                          Compare compare, Projection projection)
            -> void
        {
            if (first == middle || middle == last) return;

            auto&& proj = utility::as_function(projection);

            while (true) {
                RandomAccessIterator mid2 = lower_bound(middle, last, proj(*first), compare, projection);

                auto amount = mid2 - middle;
                detail::rotate(first, middle, mid2);
                if (last == mid2) break;

                middle = mid2;
                first += amount;
                first = upper_bound(first, middle, proj(*first), compare, projection);
                if (first == middle) break;
            }
        }

        template<typename Iter>
        class Iterator
        {
            using iterator = Iter;
            using difference_type = difference_type_t<iterator>;

            difference_type size, power_of_two;
            difference_type decimal, numerator, denominator;
            difference_type decimal_step, numerator_step;

        public:

            Iterator(difference_type size, difference_type min_level):
                size(size),
                power_of_two(hyperfloor(size)),
                decimal(0),
                numerator(0),
                denominator(power_of_two / min_level),
                decimal_step(size / denominator),
                numerator_step(size % denominator)
            {}

            auto begin()
                -> void
            {
                numerator = decimal = 0;
            }

            auto nextRange(iterator it)
                -> Range<iterator>
            {
                difference_type start = decimal;

                decimal += decimal_step;
                numerator += numerator_step;
                if (numerator >= denominator) {
                    numerator -= denominator;
                    ++decimal;
                }

                return { it + start, it + decimal };
            }

            auto finished() const
                -> bool
            {
                return decimal >= size;
            }

            auto nextLevel()
                -> bool
            {
                decimal_step += decimal_step;
                numerator_step += numerator_step;
                if (numerator_step >= denominator) {
                    numerator_step -= denominator;
                    ++decimal_step;
                }

                return decimal_step < size;
            }

            auto length() const
                -> difference_type
            {
                return decimal_step;
            }
        };

        template<typename RandomAccessIterator, typename CacheIterator,
                 typename Compare, typename Projection>
        auto sort(RandomAccessIterator first, RandomAccessIterator last,
                  CacheIterator cache_begin, difference_type_t<CacheIterator> cache_size,
                  Compare compare, Projection projection)
            -> void
        {
            using utility::iter_swap;
            using difference_type = difference_type_t<RandomAccessIterator>;

            difference_type size = last - first;
            if (size < 15) {
                insertion_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                               static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                return;
            }

            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            Wiki::Iterator<RandomAccessIterator> iterator(size, 4);
            while (not iterator.finished()) {
                std::uint8_t order[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
                auto range = iterator.nextRange(first);

                auto do_swap = [&](difference_type x, difference_type y) {
                    if (comp(proj(range.start[y]), proj(range.start[x])) ||
                        (order[x] > order[y] && not comp(proj(range.start[x]), proj(range.start[y])))
                    ) {
                        iter_swap(range.start + x, range.start + y);
                        iter_swap(order + x, order + y);
                    }
                };

                if (range.length() == 8) {
                    do_swap(0, 1); do_swap(2, 3); do_swap(4, 5); do_swap(6, 7);
                    do_swap(0, 2); do_swap(1, 3); do_swap(4, 6); do_swap(5, 7);
                    do_swap(1, 2); do_swap(5, 6); do_swap(0, 4); do_swap(3, 7);
                    do_swap(1, 5); do_swap(2, 6);
                    do_swap(1, 4); do_swap(3, 6);
                    do_swap(2, 4); do_swap(3, 5);
                    do_swap(3, 4);

                } else if (range.length() == 7) {
                    do_swap(1, 2); do_swap(3, 4); do_swap(5, 6);
                    do_swap(0, 2); do_swap(3, 5); do_swap(4, 6);
                    do_swap(0, 1); do_swap(4, 5); do_swap(2, 6);
                    do_swap(0, 4); do_swap(1, 5);
                    do_swap(0, 3); do_swap(2, 5);
                    do_swap(1, 3); do_swap(2, 4);
                    do_swap(2, 3);

                } else if (range.length() == 6) {
                    do_swap(1, 2); do_swap(4, 5);
                    do_swap(0, 2); do_swap(3, 5);
                    do_swap(0, 1); do_swap(3, 4); do_swap(2, 5);
                    do_swap(0, 3); do_swap(1, 4);
                    do_swap(2, 4); do_swap(1, 3);
                    do_swap(2, 3);

                } else if (range.length() == 5) {
                    do_swap(0, 1); do_swap(3, 4);
                    do_swap(2, 4);
                    do_swap(2, 3); do_swap(1, 4);
                    do_swap(0, 3);
                    do_swap(0, 2); do_swap(1, 3);
                    do_swap(1, 2);

                } else if (range.length() == 4) {
                    do_swap(0, 1); do_swap(2, 3);
                    do_swap(0, 2); do_swap(1, 3);
                    do_swap(1, 2);
                }
            }

            while (true) {
                if (iterator.length() < cache_size) {

                    if ((iterator.length() + 1) * 4 <= cache_size && iterator.length() * 4 <= size) {
                        iterator.begin();
                        while (not iterator.finished()) {
                            auto A1 = iterator.nextRange(first);
                            auto B1 = iterator.nextRange(first);
                            auto A2 = iterator.nextRange(first);
                            auto B2 = iterator.nextRange(first);

                            if (comp(proj(*cxx14::prev(B1.end)), proj(*A1.start))) {
                                detail::move(A1.start, A1.end, cache_begin + B1.length());
                                detail::move(B1.start, B1.end, cache_begin);
                            } else if (comp(proj(*B1.start), proj(*cxx14::prev(A1.end)))) {
                                merge_move(A1.start, A1.end, B1.start, B1.end, cache_begin,
                                           compare, projection, projection);
                            } else {
                                if (not comp(proj(*B2.start), proj(*cxx14::prev(A2.end))) &&
                                    not comp(proj(*A2.start), proj(*cxx14::prev(B1.end)))) continue;

                                detail::move(A1.start, B1.end, cache_begin);
                            }
                            A1 = { A1.start, B1.end };

                            if (comp(proj(*cxx14::prev(B2.end)), proj(*A2.start))) {
                                detail::move(A2.start, A2.end, cache_begin + (A1.length() + B2.length()));
                                detail::move(B2.start, B2.end, cache_begin + A1.length());
                            } else if (comp(proj(*B2.start), proj(*cxx14::prev(A2.end)))) {
                                merge_move(A2.start, A2.end, B2.start, B2.end, cache_begin + A1.length(),
                                           compare, projection, projection);
                            } else {
                                detail::move(A2.start, B2.end, cache_begin + A1.length());
                            }
                            A2 = { A2.start, B2.end };

                            Range<CacheIterator> A3 = { cache_begin, cache_begin + A1.length() };
                            Range<CacheIterator> B3 = {
                                cache_begin + A1.length(),
                                cache_begin + (A1.length() + A2.length())
                            };

                            if (comp(proj(*cxx14::prev(B3.end)), proj(*A3.start))) {
                                detail::move(A3.start, A3.end, A1.start + A2.length());
                                detail::move(B3.start, B3.end, A1.start);
                            } else if (comp(proj(*B3.start), proj(*cxx14::prev(A3.end)))) {
                                merge_move(A3.start, A3.end, B3.start, B3.end, A1.start,
                                           compare, projection, projection);
                            } else {
                                detail::move(A3.start, B3.end, A1.start);
                            }
                        }

                        iterator.nextLevel();

                    } else {
                        iterator.begin();
                        while (not iterator.finished()) {
                            auto A = iterator.nextRange(first);
                            auto B = iterator.nextRange(first);

                            if (comp(proj(*cxx14::prev(B.end)), proj(*A.start))) {
                                detail::rotate(A.start, A.end, B.end);
                            } else if (comp(proj(*B.start), proj(*cxx14::prev(A.end)))) {
                                buffered_inplace_merge(A.start, A.end, B.end, compare, projection,
                                                       A.length(), B.length(), cache_begin);
                            }
                        }
                    }
                } else {

                    difference_type block_size = static_cast<difference_type>(std::sqrt(iterator.length()));
                    difference_type buffer_size = iterator.length() / block_size + 1;

                    Range<RandomAccessIterator> buffer1 = { first, first };
                    Range<RandomAccessIterator> buffer2 = { first, first };
                    RandomAccessIterator index, last;
                    difference_type count, pull_index = 0;
                    struct
                    {
                        RandomAccessIterator from, to;
                        difference_type count;
                        Range<RandomAccessIterator> range;
                    } pull[2];
                    pull[0].count = 0; pull[0].range = { first, first };
                    pull[1].count = 0; pull[1].range = { first, first };

                    difference_type find = buffer_size + buffer_size;
                    bool find_separately = false;

                    if (cache_size > 0 && block_size <= cache_size) {
                        find = buffer_size;
                    } else if (find > iterator.length()) {
                        find = buffer_size;
                        find_separately = true;
                    }

                    iterator.begin();
                    while (not iterator.finished()) {
                        auto A = iterator.nextRange(first);
                        auto B = iterator.nextRange(first);

                        auto do_pull = [&](RandomAccessIterator to) {
                            pull[pull_index].range = { A.start, B.end };
                            pull[pull_index].count = count;
                            pull[pull_index].from = index;
                            pull[pull_index].to = to;
                        };

                        for (last = A.start, count = 1; count < find ; last = index, (void) ++count) {
                            index = FindLastForward(cxx14::next(last), A.end, *last, compare, projection, find - count);
                            if (index == A.end) break;
                            CPPSORT_ASSERT(index < A.end);
                        }
                        index = last;

                        if (count >= buffer_size) {
                            do_pull(A.start);
                            pull_index = 1;

                            if (count == buffer_size + buffer_size) {
                                buffer1 = { A.start, A.start + buffer_size };
                                buffer2 = { A.start + buffer_size, A.start + count };
                                break;
                            } else if (find == buffer_size + buffer_size) {
                                buffer1 = { A.start, A.start + count };
                                find = buffer_size;
                            } else if (cache_size > 0 && block_size <= cache_size) {
                                buffer1 = { A.start, A.start + count };
                                break;
                            } else if (find_separately) {
                                buffer1 = { A.start, A.start + count };
                                find_separately = false;
                            } else {
                                buffer2 = { A.start, A.start + count };
                                break;
                            }
                        } else if (pull_index == 0 && count > buffer1.length()) {
                            buffer1 = { A.start, A.start + count };
                            do_pull(A.start);
                        }

                        for (last = cxx14::prev(B.end), count = 1; count < find; last = cxx14::prev(index), (void) ++count) {
                            index = FindFirstBackward(B.start, last, *last, compare, projection, find - count);
                            if (index == B.start) break;
                            CPPSORT_ASSERT(index > B.start);
                        }
                        index = last;

                        if (count >= buffer_size) {
                            do_pull(B.end);
                            pull_index = 1;

                            if (count == buffer_size + buffer_size) {
                                buffer1 = { B.end - count, B.end - buffer_size };
                                buffer2 = { B.end - buffer_size, B.end };
                                break;
                            } else if (find == buffer_size + buffer_size) {
                                buffer1 = { B.end - count, B.end };
                                find = buffer_size;
                            } else if (cache_size > 0 && block_size <= cache_size) {
                                buffer1 = { B.end - count, B.end };
                                break;
                            } else if (find_separately) {
                                buffer1 = { B.end - count, B.end };
                                find_separately = false;
                            } else {
                                if (pull[0].range.start == A.start) {
                                    pull[0].range.end -= pull[1].count;
                                }

                                buffer2 = { B.end - count, B.end };
                                break;
                            }
                        } else if (pull_index == 0 && count > buffer1.length()) {
                            buffer1 = { B.end - count, B.end };
                            do_pull(B.end);
                        }
                    }

                    for (pull_index = 0; pull_index < 2; ++pull_index) {
                        difference_type length = pull[pull_index].count;

                        if (pull[pull_index].to < pull[pull_index].from) {
                            index = pull[pull_index].from;
                            for (count = 1; count < length; ++count) {
                                index = FindFirstBackward(pull[pull_index].to, pull[pull_index].from - (count - 1),
                                                          *cxx14::prev(index), compare, projection, length - count);
                                Range<RandomAccessIterator> range = {
                                    cxx14::next(index),
                                    cxx14::next(pull[pull_index].from)
                                };
                                detail::rotate(range.start, range.end - count, range.end);
                                pull[pull_index].from = index + count;
                            }
                        } else if (pull[pull_index].to > pull[pull_index].from) {
                            index = cxx14::next(pull[pull_index].from);
                            for (count = 1; count < length; ++count) {
                                index = FindLastForward(index, pull[pull_index].to, *index,
                                                        compare, projection, length - count);
                                Range<RandomAccessIterator> range = { pull[pull_index].from, cxx14::prev(index) };
                                detail::rotate(range.start, range.start + count, range.end);
                                pull[pull_index].from = cxx14::prev(index - count);
                            }
                        }
                    }

                    buffer_size = buffer1.length();
                    block_size = iterator.length() / buffer_size + 1;

                    iterator.begin();
                    while (not iterator.finished()) {
                        auto A = iterator.nextRange(first);
                        auto B = iterator.nextRange(first);

                        RandomAccessIterator start = A.start;
                        if (start == pull[0].range.start) {
                            if (pull[0].from > pull[0].to) {
                                A.start += pull[0].count;

                                if (A.length() == 0) continue;
                            } else if (pull[0].from < pull[0].to) {
                                B.end -= pull[0].count;
                                if (B.length() == 0) continue;
                            }
                        }
                        if (start == pull[1].range.start) {
                            if (pull[1].from > pull[1].to) {
                                A.start += pull[1].count;
                                if (A.length() == 0) continue;
                            } else if (pull[1].from < pull[1].to) {
                                B.end -= pull[1].count;
                                if (B.length() == 0) continue;
                            }
                        }

                        if (comp(proj(*cxx14::prev(B.end)), proj(*A.start))) {
                            detail::rotate(A.start, A.end, B.end);
                        } else if (comp(proj(*B.start), proj(*cxx14::prev(A.end)))) {

                            Range<RandomAccessIterator> blockA = A;
                            Range<RandomAccessIterator> firstA = { A.start, A.start + blockA.length() % block_size };

                            for (auto indexA = buffer1.start, index = firstA.end ; index < blockA.end ; ++indexA) {
                                iter_swap(indexA, index);
                                index += block_size;
                            }

                            Range<RandomAccessIterator> lastA = firstA;
                            Range<RandomAccessIterator> lastB = { first, first };
                            Range<RandomAccessIterator> blockB = { B.start, B.start + (cxx14::min)(block_size, B.length()) };
                            blockA.start += firstA.length();
                            RandomAccessIterator indexA = buffer1.start;

                            if (cache_size >  0 && lastA.length() <= cache_size) {
                                detail::move(lastA.start, lastA.end, cache_begin);
                            } else if (buffer2.length() > 0) {
                                detail::swap_ranges_overlap(lastA.start, lastA.end, buffer2.start);
                            }

                            if (blockA.length() > 0) {
                                while (true) {
                                    if ((lastB.length() > 0 && not comp(proj(*cxx14::prev(lastB.end)), proj(*indexA))) ||
                                        blockB.length() == 0) {
                                        RandomAccessIterator B_split = lower_bound(lastB.start, lastB.end, proj(*indexA),
                                                                                   compare, projection);
                                        difference_type B_remaining = lastB.end - B_split;

                                        RandomAccessIterator minA = blockA.start;
                                        for (auto findA = minA + block_size ; findA < blockA.end ; findA += block_size) {
                                            if (comp(proj(*findA), proj(*minA))) {
                                                minA = findA;
                                            }
                                        }
                                        detail::swap_ranges_overlap(blockA.start, blockA.start + block_size, minA);

                                        iter_swap(blockA.start, indexA);
                                        ++indexA;

                                        if (cache_size > 0 && lastA.length() <= cache_size) {
                                            half_inplace_merge(cache_begin, cache_begin + lastA.length(),
                                                               lastA.end, B_split, lastA.start,
                                                               (cxx14::min)(lastA.length(), B_split - lastA.end),
                                                               compare, projection);
                                        } else if (buffer2.length() > 0) {
                                            MergeInternal(lastA.start, lastA.end, lastA.end, B_split,
                                                          buffer2.start, compare, projection);
                                        } else {
                                            MergeInPlace(lastA.start, lastA.end, B_split, compare, projection);
                                        }

                                        if (buffer2.length() > 0 || (cache_size > 0 && block_size <= cache_size)) {
                                            if (block_size <= cache_size) {
                                                detail::move(blockA.start, blockA.start + block_size, cache_begin);
                                                detail::move(B_split, B_split + B_remaining, blockA.start + (block_size - B_remaining));
                                            } else {
                                                detail::swap_ranges_overlap(blockA.start, blockA.start + block_size, buffer2.start);
                                                detail::swap_ranges_overlap(B_split, B_split + B_remaining, blockA.start + (block_size - B_remaining));
                                            }
                                        } else {
                                            detail::rotate(B_split, blockA.start, blockA.start + block_size);
                                        }

                                        lastA = { blockA.start - B_remaining, blockA.start - (B_remaining - block_size) };
                                        lastB = { lastA.end, lastA.end + B_remaining };

                                        blockA.start += block_size;
                                        if (blockA.length() == 0) break;

                                    } else if (blockB.length() < block_size) {
                                        detail::rotate(blockA.start, blockB.start, blockB.end);

                                        lastB = { blockA.start, blockA.start + blockB.length() };
                                        blockA.start += blockB.length();
                                        blockA.end += blockB.length();
                                        blockB.end = blockB.start;
                                    } else {
                                        detail::swap_ranges_overlap(blockA.start, blockA.start + block_size, blockB.start);
                                        lastB = { blockA.start, blockA.start + block_size };

                                        blockA.start += block_size;
                                        blockA.end += block_size;
                                        blockB.start += block_size;

                                        if (blockB.end > B.end - block_size) {
                                            blockB.end = B.end;
                                        } else {
                                            blockB.end += block_size;
                                        }
                                    }
                                }
                            }

                            if (cache_size > 0 && lastA.length() <= cache_size) {
                                half_inplace_merge(cache_begin, cache_begin + lastA.length(),
                                                   lastA.end, B.end, lastA.start,
                                                   (cxx14::min)(lastA.length(), B.end - lastA.end),
                                                   compare, projection);
                            } else if (buffer2.length() > 0) {
                                MergeInternal(lastA.start, lastA.end, lastA.end, B.end,
                                              buffer2.start, compare, projection);
                            } else {
                                MergeInPlace(lastA.start, lastA.end, B.end, compare, projection);
                            }
                        }
                    }

                    insertion_sort(buffer2.start, buffer2.end, compare, projection);

                    for (pull_index = 0 ; pull_index < 2 ; ++pull_index) {
                        difference_type unique = pull[pull_index].count * 2;
                        if (pull[pull_index].from > pull[pull_index].to) {
                            Range<RandomAccessIterator> buffer = {
                                pull[pull_index].range.start,
                                pull[pull_index].range.start + pull[pull_index].count
                            };
                            while (buffer.length() > 0) {
                                index = FindFirstForward(buffer.end, pull[pull_index].range.end,
                                                         *buffer.start, compare, projection, unique);
                                difference_type amount = index - buffer.end;
                                detail::rotate(buffer.start, buffer.end, index);
                                buffer.start += (amount + 1);
                                buffer.end += amount;
                                unique -= 2;
                            }
                        } else if (pull[pull_index].from < pull[pull_index].to) {
                            Range<RandomAccessIterator> buffer = {
                                pull[pull_index].range.end - pull[pull_index].count,
                                pull[pull_index].range.end
                            };
                            while (buffer.length() > 0) {
                                index = FindLastBackward(pull[pull_index].range.start, buffer.start,
                                                         *cxx14::prev(buffer.end), compare, projection, unique);
                                difference_type amount = buffer.start - index;
                                detail::rotate(index, index + amount, buffer.end);
                                buffer.start -= amount;
                                buffer.end -= (amount + 1);
                                unique -= 2;
                            }
                        }
                    }
                }

                if (not iterator.nextLevel()) break;
            }
        }
    }

    template<typename BufferProvider, typename RandomAccessIterator,
             typename Compare, typename Projection>
    auto wiki_sort(RandomAccessIterator first, RandomAccessIterator last,
                   Compare compare, Projection projection)
        -> void
    {
        using rvalue_type = rvalue_type_t<RandomAccessIterator>;
        typename BufferProvider::template buffer<rvalue_type> cache(last - first);

        Wiki::sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                   cache.begin(), cache.size(),
                   static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
