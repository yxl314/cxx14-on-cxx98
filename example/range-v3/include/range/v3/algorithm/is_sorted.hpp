#ifndef RANGES_V3_ALGORITHM_IS_SORTED_HPP
#define RANGES_V3_ALGORITHM_IS_SORTED_HPP

#include <utility>

#include <range/v3/range_fwd.hpp>

#include <range/v3/algorithm/is_sorted_until.hpp>
#include <range/v3/functional/comparisons.hpp>
#include <range/v3/functional/identity.hpp>
#include <range/v3/iterator/concepts.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    RANGES_FUNC_BEGIN(is_sorted)
        template(typename I, typename S, typename R = less, typename P = identity)(
            requires forward_iterator<I> AND sentinel_for<S, I> AND
            indirect_strict_weak_order<R, projected<I, P>>)
        constexpr bool RANGES_FUNC(is_sorted)(I first, S last, R rel = R{}, P proj = P{})
        {
            return is_sorted_until(
                       std::move(first), last, std::move(rel), std::move(proj)) == last;
        }

        template(typename Rng, typename R = less, typename P = identity)(
            requires forward_range<Rng> AND
            indirect_strict_weak_order<R, projected<iterator_t<Rng>, P>>)
        constexpr bool RANGES_FUNC(is_sorted)(Rng && rng, R rel = R{}, P proj = P{})
        {
            return (*this)(begin(rng), end(rng), std::move(rel), std::move(proj));
        }

    RANGES_FUNC_END(is_sorted)

    namespace cpp20
    {
        using ranges::is_sorted;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
