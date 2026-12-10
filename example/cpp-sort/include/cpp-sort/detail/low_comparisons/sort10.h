#include <cxx14/cxx14.hpp>
/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_LOW_COMPARISONS_SORT10_H_
#define CPPSORT_DETAIL_LOW_COMPARISONS_SORT10_H_

namespace cppsort
{
namespace detail
{
    template<>
    struct low_comparisons_sorter_impl<10u>
    {
        template<
            typename RandomAccessIterator,
            typename Compare = cxx14::less<>,
            typename Projection = utility::identity,
            typename = detail::enable_if_t<is_projection_iterator_v<
                Projection, RandomAccessIterator, Compare
            >>
        >
        auto operator()(RandomAccessIterator first, RandomAccessIterator,
                        Compare compare={}, Projection projection={}) const
            -> void
        {
            low_comparisons_sorter<9u>{}(first+1u, first+10u, compare, projection);
            front_insert<10u>(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }
    };
}}

#endif // CPPSORT_DETAIL_LOW_COMPARISONS_SORT10_H_
