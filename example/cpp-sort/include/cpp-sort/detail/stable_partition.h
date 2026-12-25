#ifndef CPPSORT_DETAIL_STABLE_PARTITION_H_
#define CPPSORT_DETAIL_STABLE_PARTITION_H_

#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/iter_move.h>
#include "iterator_traits.h"
#include "memory.h"
#include "rotate.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename BidirectionalIterator, typename Predicate>
    auto stable_partition(BidirectionalIterator first, BidirectionalIterator last, Predicate pred,
                          difference_type_t<BidirectionalIterator> len,
                          temporary_buffer<rvalue_type_t<BidirectionalIterator>>& buffer)
        -> BidirectionalIterator
    {
        using rvalue_type = rvalue_type_t<BidirectionalIterator>;
        using utility::iter_move;
        using utility::iter_swap;

        if (len == 2) {
            iter_swap(first, last);
            return last;
        }
        if (len == 3) {
            auto m = first;
            if (pred(*++m)) {
                iter_swap(first, m);
                iter_swap(m, last);
                return last;
            }
            iter_swap(m, last);
            iter_swap(first, m);
            return m;
        }
        if (len <= buffer.size()) {
            destruct_n<rvalue_type> d(0);
            cxx14::unique_ptr<rvalue_type, destruct_n<rvalue_type>&> h(buffer.data(), d);
            auto ptr = buffer.data();
            ::new (ptr) rvalue_type(iter_move(first));
            ++d;
            ++ptr;
            auto it = first;
            while (++it != last) {
                if (pred(*it)) {
                    *first = iter_move(it);
                    ++first;
                } else {
                    ::new (ptr) rvalue_type(iter_move(it));
                    ++d;
                    ++ptr;
                }
            }
            *first = iter_move(it);
            it = ++first;
            for (auto t2 = buffer.data() ; t2 < ptr ; ++t2, (void) ++it)
                *it = iter_move(t2);
            return first;
        }
        auto m = first;
        auto len2 = len / 2;
        cxx14::advance(m, len2);
        auto m1 = m;
        auto first_false = first;
        auto len_half = len2;
        while (not pred(*--m1)) {
            if (m1 == first) {
                goto first_half_done;
            }
            --len_half;
        }
        first_false = stable_partition(first, m1, pred, len_half, buffer);
    first_half_done:
        m1 = m;
        auto second_false = last;
        ++second_false;
        len_half = len - len2;
        while (pred(*m1)) {
            if (++m1 == last) {
                goto second_half_done;
            }
            --len_half;
        }
        second_false = stable_partition(m1, last, static_cast<typename std::remove_reference<decltype((pred))>::type&&>(pred), len_half, buffer);
    second_half_done:
        return detail::rotate(first_false, m, second_false);
    }

    template<typename BidirectionalIterator, typename Predicate>
    auto stable_partition(BidirectionalIterator first, BidirectionalIterator last,
                          difference_type_t<BidirectionalIterator> size,
                          Predicate predicate)
        -> BidirectionalIterator
    {
        using difference_type = difference_type_t<BidirectionalIterator>;
        auto&& pred = utility::as_function(predicate);

        constexpr difference_type alloc_limit = 4;

        while (true) {
            if (first == last) {
                return first;
            }
            if (not pred(*first)) {
                break;
            }
            --size;
            ++first;
        }
        do {
            --size;
            if (first == --last) {
                return first;
            }
        } while (not pred(*last));
        auto len = size + 1;
        temporary_buffer<rvalue_type_t<BidirectionalIterator>> buffer(nullptr);
        if (len >= alloc_limit) {
            buffer.try_grow(len);
        }
        return stable_partition(first, last, static_cast<typename std::remove_reference<decltype((pred))>::type&&>(pred), len, buffer);
    }
}}

#endif
