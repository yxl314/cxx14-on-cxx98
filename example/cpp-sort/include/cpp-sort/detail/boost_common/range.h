#ifndef CPPSORT_DETAIL_BOOST_COMMON_RANGE_H_
#define CPPSORT_DETAIL_BOOST_COMMON_RANGE_H_

#include <functional>
#include <iterator>
#include <memory>
#include <vector>
#include "util/merge.h"
#include "../config.h"
#include "../iterator_traits.h"
#include "../move.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace boost_common
{
    template<typename RandomAccessIterator>
    struct range
    {
        RandomAccessIterator first, last;

        range() = default;

        range(const RandomAccessIterator& frs, const RandomAccessIterator& lst):
            first(frs),
            last(lst)
        {}

        auto empty() const
            -> bool
        {
            return first == last;
        }

        auto not_empty() const
            -> bool
        {
            return first != last;
        }

        auto valid() const
            -> bool
        {
            return (last - first) >= 0;
        }

        auto size() const
            -> difference_type_t<RandomAccessIterator>
        {
            return last - first;
        }

        auto front() const
            -> RandomAccessIterator
        {
            return first;
        }

        auto back() const
            -> RandomAccessIterator
        {
            return cxx14::prev(last);
        }
    };

    template<typename Iter1_t, typename Iter2_t>
    auto move_forward(const range<Iter2_t>& dest, const range<Iter1_t>& src)
        -> range<Iter2_t>
    {
        CPPSORT_ASSERT(dest.size() >= src.size());
        auto it_aux = cppsort::detail::move(src.first, src.last, dest.first);
        return range<Iter2_t>(dest.first, it_aux);
    }

    template<typename Iter1_t, typename Iter2_t>
    auto move_backward(const range<Iter2_t>& dest, const range<Iter1_t>& src)
        -> range<Iter2_t>
    {
        CPPSORT_ASSERT(dest.size() >= src.size());
        auto it_aux = cppsort::detail::move_backward(src.first, src.last, dest.first + src.size());
        return range<Iter2_t>(dest.first, dest.src.size());
    }

    template<typename Iter1_t, typename Iter2_t, typename Iter3_t, typename Compare, typename Projection>
    auto merge(const range<Iter3_t>& dest, const range<Iter1_t>& src1, const range<Iter2_t>& src2,
               Compare compare, Projection projection)
        -> range<Iter3_t>
    {
        auto it_aux = util::merge(src1.first, src1.last, src2.first, src2.last, dest.first,
                                  compare, projection);
        return range<Iter3_t>(dest.first, it_aux);
    }

    template<typename Iter1_t, typename Iter2_t, typename Compare, typename Projection>
    auto merge_half(const range<Iter2_t>& dest, const range<Iter1_t>& src1, const range<Iter2_t>& src2,
                    Compare compare, Projection projection)
        -> range<Iter2_t>
    {
        auto it_aux = util::merge_half(src1.first, src1.last, src2.first, src2.last, dest.first,
                                       compare, projection);
        return range<Iter2_t>(dest.first, it_aux);
    }
}}}

#endif
