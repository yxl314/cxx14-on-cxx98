/*
 * Copyright (c) 2015-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_COMPARISON_COUNTER_H_
#define CPPSORT_DETAIL_COMPARISON_COUNTER_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/branchless_traits.h>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
    namespace detail
    {
        template<typename Compare, typename CountType>
        class comparison_counter
        {
            public:

                comparison_counter(Compare compare, CountType& count):
                    compare(static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare)),
                    count(count)
                {}

                template<typename T, typename U>
                auto operator()(T&& lhs, U&& rhs)
                    -> decltype(auto)
                {
                    ++count;
                    auto&& comp = utility::as_function(compare);
                    return comp(static_cast<T&&>(lhs), static_cast<U&&>(rhs));
                }

                // Accessible member data
                Compare compare;

            private:

                // Comparison functions are generally passed by value,
                // therefore we need to know where is the original counter
                // in order to increment it
                CountType& count;
        };
    }

    namespace utility
    {
        template<typename Compare, typename CountType, typename T>
        struct is_probably_branchless_comparison<
            cppsort::detail::comparison_counter<Compare, CountType>,
            T
        >:
            // Lie about being branchless if needed: what matters is to get
            // an accurate count of the number of comparisons performed by
            // algorithms even when not under analysis
            is_probably_branchless_comparison<Compare, T>
        {};
    }
}

#endif // CPPSORT_DETAIL_COMPARISON_COUNTER_H_
