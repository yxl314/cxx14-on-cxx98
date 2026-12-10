/*
 * Copyright (c) 2015-2021 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_LOW_MOVES_SORT2_H_
#define CPPSORT_DETAIL_LOW_MOVES_SORT2_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <type_traits>
#include <utility>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include "../swap_if.h"
#include "../type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<>
    struct low_moves_sorter_impl<2u>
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
            iter_swap_if(first, first + 1u,
                         static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
        }
    };
}}

#endif // CPPSORT_DETAIL_LOW_MOVES_SORT2_H_
