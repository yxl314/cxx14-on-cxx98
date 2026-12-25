#ifndef CPPSORT_DETAIL_PDQSORT_H_
#define CPPSORT_DETAIL_PDQSORT_H_

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/branchless_traits.h>
#include <cpp-sort/utility/iter_move.h>
#include "bitops.h"
#include "heapsort.h"
#include "insertion_sort.h"
#include "iterator_traits.h"
#include "iter_sort3.h"
#include <cxx14/cxx14.hpp>

#ifdef __MINGW32__
#   include <cstdint>
#endif

namespace cppsort
{
namespace detail
{
    namespace pdqsort_detail {
        enum {
            insertion_sort_threshold = 24,

            ninther_threshold = 128,

            partial_insertion_sort_limit = 8,

            block_size = 64,

            cacheline_size = 64
        };

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto unguarded_insertion_sort(RandomAccessIterator begin, RandomAccessIterator end,
                                      Compare compare, Projection projection)
            -> void
        {
            if (begin == end) return;

            using utility::iter_move;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            for (auto cur = cxx14::next(begin); cur != end; ++cur) {
                auto sift = cur;
                auto sift_1 = cxx14::prev(cur);

                if (comp(proj(*sift), proj(*sift_1))) {
                    auto tmp = iter_move(sift);
                    auto&& tmp_proj = proj(tmp);

                    do {
                        *sift = iter_move(sift_1);
                        --sift;
                    } while (comp(tmp_proj, proj(*--sift_1)));

                    *sift = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                }
            }
        }

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto partial_insertion_sort(RandomAccessIterator begin, RandomAccessIterator end,
                                    Compare compare, Projection projection)
            -> bool
        {
            if (begin == end) return true;

            using utility::iter_move;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            difference_type_t<RandomAccessIterator> limit = 0;
            for (auto cur = cxx14::next(begin); cur != end; ++cur) {
                auto sift = cur;
                auto sift_1 = cxx14::prev(cur);

                if (comp(proj(*sift), proj(*sift_1))) {
                    auto tmp = iter_move(sift);
                    auto&& tmp_proj = proj(tmp);

                    do {
                        *sift = iter_move(sift_1);
                    } while (--sift != begin && comp(tmp_proj, proj(*--sift_1)));

                    *sift = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
                    limit += cur - sift;
                }

                if (limit > partial_insertion_sort_limit) return false;
            }

            return true;
        }

#ifdef __MINGW32__
        template<typename T>
        auto align_cacheline(T* ptr)
            -> T*
        {
#ifdef UINTPTR_MAX
            std::uintptr_t ip = reinterpret_cast<std::uintptr_t>(ptr);
#else
            std::size_t ip = reinterpret_cast<std::size_t>(ptr);
#endif
            ip = (ip + cacheline_size - 1) & -cacheline_size;
            return reinterpret_cast<T*>(ip);
        }
#endif

        template<typename RandomAccessIterator>
        auto swap_offsets(RandomAccessIterator first, RandomAccessIterator last,
                          unsigned char* offsets_l, unsigned char* offsets_r,
                          std::size_t num, bool use_swaps)
            -> void
        {
            using utility::iter_move;
            using utility::iter_swap;

            if (use_swaps) {
                for (std::size_t i = 0 ; i < num ; ++i) {
                    iter_swap(first + offsets_l[i], last - offsets_r[i]);
                }
            } else if (num > 0) {
                RandomAccessIterator l = first + offsets_l[0];
                RandomAccessIterator r = last - offsets_r[0];
                auto tmp = iter_move(l);
                *l = iter_move(r);
                for (std::size_t i = 1 ; i < num ; ++i) {
                    l = first + offsets_l[i];
                    *r = iter_move(l);
                    r = last - offsets_r[i];
                    *l = iter_move(r);
                }
                *r = static_cast<typename std::remove_reference<decltype((tmp))>::type&&>(tmp);
            }
        }

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto partition_right_branchless(RandomAccessIterator begin, RandomAccessIterator end,
                                        Compare compare, Projection projection)
            -> cxx14::pair<RandomAccessIterator, bool>
        {
            using utility::iter_move;
            using utility::iter_swap;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            auto pivot = iter_move(begin);
            auto&& pivot_proj = proj(pivot);

            RandomAccessIterator first = begin;
            RandomAccessIterator last = end;

            while (comp(proj(*++first), pivot_proj));

            if (first - 1 == begin) while (first < last && !comp(proj(*--last), pivot_proj));
            else                    while (                !comp(proj(*--last), pivot_proj));

            bool already_partitioned = first >= last;
            if (!already_partitioned) {
                iter_swap(first, last);
                ++first;

#ifdef __MINGW32__
                unsigned char offsets_l_storage[block_size + cacheline_size];
                unsigned char offsets_r_storage[block_size + cacheline_size];
                unsigned char* offsets_l = align_cacheline(offsets_l_storage);
                unsigned char* offsets_r = align_cacheline(offsets_r_storage);
#else
                alignas(cacheline_size) unsigned char offsets_l_storage[block_size];
                alignas(cacheline_size) unsigned char offsets_r_storage[block_size];
                unsigned char* offsets_l = offsets_l_storage;
                unsigned char* offsets_r = offsets_r_storage;
#endif

                auto offsets_l_base = first;
                auto offsets_r_base = last;
                std::size_t num_l, num_r, start_l, start_r;
                num_l = num_r = start_l = start_r = 0;

                while (first < last) {
                    std::size_t num_unknown = last - first;
                    std::size_t left_split = num_l == 0 ? (num_r == 0 ? num_unknown / 2 : num_unknown) : 0;
                    std::size_t right_split = num_r == 0 ? (num_unknown - left_split) : 0;

                    if (left_split >= block_size) {
                        for (std::size_t i = 0 ; i < block_size ;) {
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                            offsets_l[num_l] = i++; num_l += not comp(proj(*first), pivot_proj); ++first;
                        }
                    } else {
                        for (std::size_t i = 0 ; i < left_split ;) {
                            offsets_l[num_l] = i++;
                            num_l += not comp(proj(*first), pivot_proj);
                            ++first;
                        }
                    }

                    if (right_split >= block_size) {
                        for (std::size_t i = 0 ; i < block_size ;) {
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                            offsets_r[num_r] = ++i; num_r += comp(proj(*--last), pivot_proj);
                        }
                    } else {
                        for (std::size_t i = 0 ; i < right_split ;) {
                            offsets_r[num_r] = ++i;
                            num_r += comp(proj(*--last), pivot_proj);
                        }
                    }

                    std::size_t num = (cxx14::min)(num_l, num_r);
                    swap_offsets(offsets_l_base, offsets_r_base,
                                 offsets_l + start_l, offsets_r + start_r,
                                 num, num_l == num_r);
                    num_l -= num;
                    num_r -= num;
                    start_l += num;
                    start_r += num;

                    if (num_l == 0) {
                        start_l = 0;
                        offsets_l_base = first;
                    }

                    if (num_r == 0) {
                        start_r = 0;
                        offsets_r_base = last;
                    }
                }

                if (num_l) {
                    offsets_l += start_l;
                    while (num_l--) {
                        iter_swap(offsets_l_base + offsets_l[num_l], --last);
                    }
                    first = last;
                }
                if (num_r) {
                    offsets_r += start_r;
                    while (num_r--) {
                        iter_swap(offsets_r_base - offsets_r[num_r], first);
                        ++first;
                    }
                    last = first;
                }
            }

            auto pivot_pos = first - 1;
            *begin = iter_move(pivot_pos);
            *pivot_pos = static_cast<typename std::remove_reference<decltype((pivot))>::type&&>(pivot);

            return cxx14::make_pair(pivot_pos, already_partitioned);
        }

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto partition_right(RandomAccessIterator begin, RandomAccessIterator end,
                             Compare compare, Projection projection)
            -> cxx14::pair<RandomAccessIterator, bool>
        {
            using utility::iter_move;
            using utility::iter_swap;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            auto pivot = iter_move(begin);
            auto&& pivot_proj = proj(pivot);

            RandomAccessIterator first = begin;
            RandomAccessIterator last = end;

            while (comp(proj(*++first), pivot_proj));

            if (first - 1 == begin) while (first < last && !comp(proj(*--last), pivot_proj));
            else                    while (                !comp(proj(*--last), pivot_proj));

            bool already_partitioned = first >= last;

            while (first < last) {
                iter_swap(first, last);
                while (comp(proj(*++first), pivot_proj));
                while (!comp(proj(*--last), pivot_proj));
            }

            RandomAccessIterator pivot_pos = first - 1;
            *begin = iter_move(pivot_pos);
            *pivot_pos = static_cast<typename std::remove_reference<decltype((pivot))>::type&&>(pivot);

            return cxx14::make_pair(pivot_pos, already_partitioned);
        }

        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto partition_left(RandomAccessIterator begin, RandomAccessIterator end,
                            Compare compare, Projection projection)
            -> RandomAccessIterator
        {
            using utility::iter_move;
            using utility::iter_swap;
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            auto pivot = iter_move(begin);
            auto&& pivot_proj = proj(pivot);
            RandomAccessIterator first = begin;
            RandomAccessIterator last = end;

            while (comp(pivot_proj, proj(*--last)));

            if (last + 1 == end) while (first < last && !comp(pivot_proj, proj(*++first)));
            else                 while (                !comp(pivot_proj, proj(*++first)));

            while (first < last) {
                iter_swap(first, last);
                while (comp(pivot_proj, proj(*--last)));
                while (!comp(pivot_proj, proj(*++first)));
            }

            RandomAccessIterator pivot_pos = last;
            *begin = iter_move(pivot_pos);
            *pivot_pos = static_cast<typename std::remove_reference<decltype((pivot))>::type&&>(pivot);

            return pivot_pos;
        }


        template<typename RandomAccessIterator, typename Compare, typename Projection>
        auto pdqsort_loop(RandomAccessIterator begin, RandomAccessIterator end,
                          Compare compare, Projection projection,
                          int bad_allowed, bool leftmost=true)
            -> void
        {
            using utility::iter_swap;
            using difference_type = difference_type_t<RandomAccessIterator>;
            using value_type = value_type_t<RandomAccessIterator>;
            using projected_type = projected_t<RandomAccessIterator, Projection>;

            constexpr bool is_branchless =
                utility::is_probably_branchless_comparison_v<Compare, projected_type> &&
                utility::is_probably_branchless_projection_v<Projection, value_type>;
            (void)is_branchless;

            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            while (true) {
                difference_type size = end - begin;

                if (size < insertion_sort_threshold) {
                    if (leftmost) {
                        insertion_sort(begin, end, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                    } else {
                        unguarded_insertion_sort(begin, end, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                    }
                    return;
                }

                difference_type s2 = size / 2;
                if (size > ninther_threshold) {
                    iter_sort3(begin, begin + s2, end - 1, compare, projection);
                    iter_sort3(begin + 1, begin + (s2 - 1), end - 2, compare, projection);
                    iter_sort3(begin + 2, begin + (s2 + 1), end - 3, compare, projection);
                    iter_sort3(begin + (s2 - 1), begin + s2, begin + (s2 + 1), compare, projection);
                    iter_swap(begin, begin + s2);
                } else {
                    iter_sort3(begin + s2, begin, end - 1, compare, projection);
                }

                if (!leftmost && !comp(proj(*(begin - 1)), proj(*begin))) {
                    begin = partition_left(begin, end, compare, projection) + 1;
                    continue;
                }

                cxx14::pair<RandomAccessIterator, bool> part_result = is_branchless ?
                    partition_right_branchless(begin, end, compare, projection) :
                    partition_right(begin, end, compare, projection);
                RandomAccessIterator pivot_pos = part_result.first;
                bool already_partitioned = part_result.second;

                difference_type l_size = pivot_pos - begin;
                difference_type r_size = end - (pivot_pos + 1);
                bool highly_unbalanced = l_size < size / 8 || r_size < size / 8;

                if (highly_unbalanced) {
                    if (--bad_allowed == 0) {
                        heapsort(static_cast<typename std::remove_reference<decltype((begin))>::type&&>(begin), static_cast<typename std::remove_reference<decltype((end))>::type&&>(end),
                                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
                        return;
                    }

                    if (l_size >= insertion_sort_threshold) {
                        iter_swap(begin,             begin + l_size / 4);
                        iter_swap(pivot_pos - 1, pivot_pos - l_size / 4);

                        if (l_size > ninther_threshold) {
                            iter_swap(begin + 1,         begin + (l_size / 4 + 1));
                            iter_swap(begin + 2,         begin + (l_size / 4 + 2));
                            iter_swap(pivot_pos - 2, pivot_pos - (l_size / 4 + 1));
                            iter_swap(pivot_pos - 3, pivot_pos - (l_size / 4 + 2));
                        }
                    }

                    if (r_size >= insertion_sort_threshold) {
                        iter_swap(pivot_pos + 1, pivot_pos + (1 + r_size / 4));
                        iter_swap(end - 1,                   end - r_size / 4);

                        if (r_size > ninther_threshold) {
                            iter_swap(pivot_pos + 2, pivot_pos + (2 + r_size / 4));
                            iter_swap(pivot_pos + 3, pivot_pos + (3 + r_size / 4));
                            iter_swap(end - 2,             end - (1 + r_size / 4));
                            iter_swap(end - 3,             end - (2 + r_size / 4));
                        }
                    }
                } else {
                    if (already_partitioned &&
                        partial_insertion_sort(begin, pivot_pos, compare, projection) &&
                        partial_insertion_sort(pivot_pos + 1, end, compare, projection)) {
                        return;
                    }
                }

                pdqsort_loop(begin, pivot_pos, compare, projection, bad_allowed, leftmost);
                begin = pivot_pos + 1;
                leftmost = false;
            }
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto pdqsort(RandomAccessIterator begin, RandomAccessIterator end,
                 Compare compare, Projection projection)
        -> void
    {
        auto size = end - begin;
        if (size < 2) return;

        pdqsort_detail::pdqsort_loop(static_cast<typename std::remove_reference<decltype((begin))>::type&&>(begin), static_cast<typename std::remove_reference<decltype((end))>::type&&>(end),
                                     static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection),
                                     detail::log2(size));
    }
}}

#endif
