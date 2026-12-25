#ifndef CPPSORT_DETAIL_POPLAR_SORT_H_
#define CPPSORT_DETAIL_POPLAR_SORT_H_

#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "bitops.h"
#include "insertion_sort.h"
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename RandomAccessIterator>
    struct poplar
    {
        RandomAccessIterator begin, end;
        typename cxx14::make_unsigned<difference_type_t<RandomAccessIterator>>::type size;

        auto root() const
            -> RandomAccessIterator
        {
            auto res = end;
            return --res;
        }
    };

    template<typename RandomAccessIterator, typename Size,
             typename Compare, typename Projection>
    auto sift(RandomAccessIterator first, Size size,
              Compare compare, Projection projection)
        -> void
    {
        if (size < 2) return;

        using utility::iter_move;
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto root = first + (size - 1);
        auto child_root1 = root - 1;
        auto child_root2 = first + (size / 2 - 1);

        auto max_root = root;
        if (comp(proj(*max_root), proj(*child_root1))) {
            max_root = child_root1;
        }
        if (comp(proj(*max_root), proj(*child_root2))) {
            max_root = child_root2;
        }
        if (max_root != root) {
            auto value = iter_move(root);
            auto&& value_proj = proj(value);
            do {
                *root = iter_move(max_root);

                size /= 2;
                if (size < 2) {
                    break;
                };

                root = max_root;
                child_root1 = cxx14::prev(root);
                child_root2 = root - (size - size / 2);

                auto max_child_it = child_root2;
                if (comp(proj(*child_root2), proj(*child_root1))) {
                    max_child_it = child_root1;
                }
                if (comp(value_proj, proj(*max_child_it))) {
                    max_root = max_child_it;
                }
            } while (max_root != root);
            *max_root = static_cast<typename std::remove_reference<decltype((value))>::type&&>(value);
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto relocate(const cxx14::vector<poplar<RandomAccessIterator>>& poplars,
                  Compare compare, Projection projection)
        -> void
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto last = cxx14::prev(poplars.end());
        auto bigger = last;
        for (auto it = poplars.begin() ; it != last ; ++it) {
            if (comp(proj(*bigger->root()), proj(*it->root()))) {
                bigger = it;
            }
        }

        if (bigger != last) {
            using utility::iter_swap;
            iter_swap(bigger->root(), last->root());
            sift(bigger->begin, bigger->size,
                 static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto make_poplar(RandomAccessIterator first, RandomAccessIterator last,
                     Compare compare, Projection projection)
        -> void
    {
        auto size = as_unsigned(last - first);
        if (size < 16) {
            insertion_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last),
                           static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            return;
        }

        auto middle = first + size / 2;
        make_poplar(first, middle, compare, projection);
        make_poplar(middle, cxx14::prev(last), compare, projection);
        sift(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), size, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename Compare, typename Projection>
    auto poplar_sort(RandomAccessIterator first, RandomAccessIterator last,
                     Compare compare, Projection projection)
        -> void
    {
        using poplar_size_t = typename cxx14::make_unsigned<difference_type_t<RandomAccessIterator>>::type;

        poplar_size_t size = last - first;
        if (size < 2) return;

        cxx14::vector<poplar<RandomAccessIterator>> poplars;
        poplars.reserve(log2(size + 1) + 1);

        poplar_size_t poplar_size = hyperfloor(size + 1u) - 1u;

        auto it = first;
        do {
            if (poplar_size_t(last - it) >= poplar_size) {
                auto begin = it;
                auto end = it + poplar_size;
                make_poplar(begin, end, compare, projection);
                poplars.push_back({begin, end, poplar_size});
                it = end;
            } else {
                poplar_size = (poplar_size + 1) / 2 - 1;
            }
        } while (poplar_size > 0);

        do {
            relocate(poplars, compare, projection);
            if (poplars.back().size == 1) {
                poplars.pop_back();
                if (poplars.size() == 0) return;
                if (poplars.size() == 1) {
                    if (poplars.back().size == 1) return;
                    auto& back = poplars.back();
                    auto old_end = back.end;
                    poplar_size_t new_size = (back.size - 1) / 2;
                    auto middle = back.begin + new_size;
                    back.end = middle;
                    back.size = new_size;
                    poplars.push_back({middle, --old_end, new_size});
                }
            } else {
                auto& back = poplars.back();
                auto old_end = back.end;
                poplar_size_t new_size = (back.size - 1) / 2;
                auto middle = back.begin + new_size;
                back.end = middle;
                back.size = new_size;
                poplars.push_back({middle, --old_end, new_size});
            }

        } while (poplars.size() > 1);
    }
}}

#endif
