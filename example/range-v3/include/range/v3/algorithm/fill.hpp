#ifndef RANGES_V3_ALGORITHM_FILL_HPP
#define RANGES_V3_ALGORITHM_FILL_HPP

#include <range/v3/range_fwd.hpp>

#include <range/v3/iterator/concepts.hpp>
#include <range/v3/range/access.hpp>
#include <range/v3/range/concepts.hpp>
#include <range/v3/range/dangling.hpp>
#include <range/v3/range/traits.hpp>
#include <range/v3/utility/static_const.hpp>

#include <range/v3/detail/prologue.hpp>

namespace ranges
{
    RANGES_FUNC_BEGIN(fill)

        template(typename O, typename S, typename V)(
            requires output_iterator<O, V const &> AND sentinel_for<S, O>)
        constexpr O RANGES_FUNC(fill)(O first, S last, V const & val)
        {
            for(; first != last; ++first)
                *first = val;
            return first;
        }

        template(typename Rng, typename V)(
            requires output_range<Rng, V const &>)
        constexpr borrowed_iterator_t<Rng> RANGES_FUNC(fill)(Rng && rng, V const & val)
        {
            return (*this)(begin(rng), end(rng), val);
        }

    RANGES_FUNC_END(fill)

    namespace cpp20
    {
        using ranges::fill;
    }
}

#include <range/v3/detail/epilogue.hpp>

#endif
