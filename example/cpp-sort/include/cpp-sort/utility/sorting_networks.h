#ifndef CPPSORT_UTILITY_SORTING_NETWORKS_H_
#define CPPSORT_UTILITY_SORTING_NETWORKS_H_

#include <array>
#include <cstddef>
#include <functional>
#include <utility>
#include <cpp-sort/utility/functional.h>
#include "../detail/swap_if.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace utility
{

    template<typename IndexType>
    struct index_pair
    {
        IndexType first, second;
    };

    template<
        typename RandomAccessIterator,
        typename IndexType,
        std::size_t N,
        typename Compare = cxx14::less<>,
        typename Projection = utility::identity
    >
    auto swap_index_pairs(RandomAccessIterator first, const cxx14::array<index_pair<IndexType>, N>& index_pairs,
                          Compare compare={}, Projection projection={})
        -> void
    {
        for (const index_pair<IndexType>& pair: index_pairs) {
            cppsort::detail::iter_swap_if(first + pair.first, first + pair.second,
                                          compare, projection);
        }
    }

    namespace detail
    {
        template<std::size_t CurrentPairIndex>
        struct index_pair_swapper_force_unroll
        {
            template<
                typename RandomAccessIterator,
                typename IndexType,
                std::size_t N,
                typename Compare,
                typename Projection
            >
            constexpr static auto do_it(RandomAccessIterator first,
                                        const cxx14::array<index_pair<IndexType>, N>& index_pairs,
                                        Compare compare, Projection projection)
                -> void
            {
                static_assert(CurrentPairIndex < N, "this should never happen, what did you do? o_o");
                cppsort::detail::iter_swap_if(first + index_pairs[CurrentPairIndex].first,
                                              first + index_pairs[CurrentPairIndex].second,
                                              compare, projection);
                index_pair_swapper_force_unroll<CurrentPairIndex + 1>::do_it(first, index_pairs,
                                                                            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<
                typename RandomAccessIterator,
                typename IndexType,
                typename Compare,
                typename Projection
            >
            constexpr static auto do_it(RandomAccessIterator first,
                                        const cxx14::array<index_pair<IndexType>, CurrentPairIndex + 1>& index_pairs,
                                        Compare compare, Projection projection)
                -> void
            {
                cppsort::detail::iter_swap_if(first + index_pairs[CurrentPairIndex].first,
                                              first + index_pairs[CurrentPairIndex].second,
                                              static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }
        };
    }

    template<
        typename RandomAccessIterator,
        typename IndexType,
        std::size_t N,
        typename Compare = cxx14::less<>,
        typename Projection = utility::identity
    >
    auto swap_index_pairs_force_unroll(RandomAccessIterator first,
                                       const cxx14::array<index_pair<IndexType>, N>& index_pairs,
                                       Compare compare={}, Projection projection={})
        -> void
    {
        detail::index_pair_swapper_force_unroll<0>::do_it(first, index_pairs, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }

    template<typename RandomAccessIterator, typename IndexType, typename Compare, typename Projection>
    auto swap_index_pairs_force_unroll(RandomAccessIterator, const cxx14::array<index_pair<IndexType>, 0>&,
                                       Compare, Projection)
        -> void
    {}
}}

#endif
